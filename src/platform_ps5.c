/* SPDX-License-Identifier: GPL-3.0-or-later
 * PS5 ABI references: Kraken Mount v0.4.4 (quer3q), ShadowMountPlus 1.7beta12
 * (drakmor), Payload Manager 0.6.6 (itsPLK), free ps5-payload-dev SDK.
 */
#include "platform.h"
#include "i18n.h"
#include "version.h"
#include "json.h"
#include "manager_status.h"
#include "game_name.h"
#include <ps5/kernel.h>
#include <arpa/inet.h>
#include <ifaddrs.h>
#include <net/if.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/sysctl.h>
#include <sys/user.h>
#include <sys/mount.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <unistd.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <stdint.h>
#include <stddef.h>
#include <fcntl.h>
#include <poll.h>
#include <pthread.h>
static char selected_slot[256];
extern int sceKernelGetAppInfo(int, void *);
extern int sceKernelLoadStartModule(const char *, size_t, const void *, uint32_t, const void *, int *);
extern int sceUserServiceGetForegroundUser(int *);
extern int sceUserServiceGetInitialUser(int *);
extern int sceAppInstUtilInitialize(void);
extern int sceAppInstUtilAppInstallAll(void *);
extern int sceAppInstUtilTerminate(void);
extern int sceLncUtilGetAppIdOfRunningBigApp(void);
extern int sceLncUtilGetAppTitleId(uint32_t,char *);
extern int sceLncUtilKillApp(uint32_t);
extern int sceLncUtilInitialize(void);
extern int sceSystemServiceParamGetInt(int,int *);
void sk_locale_refresh(void){int code=1;if(sceSystemServiceParamGetInt(1,&code))code=1;sk_set_console_language(code);}
static pthread_once_t lnc_once=PTHREAD_ONCE_INIT;
static int lnc_result=-1;
static void init_lnc(void){lnc_result=sceLncUtilInitialize();}
int sk_current_game(sk_game *game){
    memset(game,0,sizeof(*game));game->app_id=(uint32_t)sceLncUtilGetAppIdOfRunningBigApp();
    if(game->app_id==UINT32_MAX||sceLncUtilGetAppTitleId(game->app_id,game->title)||strlen(game->title)!=9)return 0;
    if(strncmp(game->title,"PPSA",4)&&strncmp(game->title,"CUSA",4))return 0;
    for(int i=4;i<9;++i)if(game->title[i]<'0'||game->title[i]>'9')return 0;
    snprintf(game->name,sizeof(game->name),"%s",game->title);
    char display[sizeof(game->name)];
    if(!sk_game_name_lookup("",game->title,display,sizeof(display)))snprintf(game->name,sizeof(game->name),"%s",display);
    return 1;
}
int sk_close_game(void *unused,uint32_t app_id,const char *title){
    (void)unused;sk_game current;
    pthread_once(&lnc_once,init_lnc);
    if(lnc_result<0)return -1;
    if(!sk_current_game(&current)||current.app_id!=app_id||strcmp(current.title,title))return -1;
    /* Console application-close API only. No process signal, no save edits. */
    return sceLncUtilKillApp(app_id);
}
typedef struct { char reserved[45]; char message[3075]; } notification;
extern int sceKernelSendNotificationRequest(int, notification *, size_t, int);
void sk_notify(void *unused, const char *text) {
    (void)unused; notification n; memset(&n,0,sizeof(n));
    snprintf(n.message,sizeof(n.message),"ShadowKraken : %s",text);
    sceKernelSendNotificationRequest(0,&n,sizeof(n),0);
    FILE *f=fopen(SK_DIR "/events.log","a");
    if(f){fprintf(f,"%llu %s\n",(unsigned long long)sk_clock(),text);fclose(f);}
}
uint64_t sk_clock(void) { struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return (uint64_t)t.tv_sec*1000+(uint64_t)t.tv_nsec/1000000; }
static int send_all(int fd,const char *p,size_t n){while(n){ssize_t k=send(fd,p,n,0);if(k<=0)return -1;p+=k;n-=(size_t)k;}return 0;}
/* Call only loopback or an address of this console. No redirects. */
static int http_at(struct in_addr address,int port,const char *method,const char *path,const char *body,char *out,size_t cap) {
    char host[INET_ADDRSTRLEN];
    if(!inet_ntop(AF_INET,&address,host,sizeof(host)))return -1;
    int fd=socket(AF_INET,SOCK_STREAM,0);if(fd<0)return -1;
    struct timeval tv={2,0};setsockopt(fd,SOL_SOCKET,SO_RCVTIMEO,&tv,sizeof(tv));setsockopt(fd,SOL_SOCKET,SO_SNDTIMEO,&tv,sizeof(tv));
    struct sockaddr_in a;memset(&a,0,sizeof(a));a.sin_len=sizeof(a);a.sin_family=AF_INET;a.sin_port=htons((uint16_t)port);a.sin_addr=address;
    int flags=fcntl(fd,F_GETFL,0);if(flags<0||fcntl(fd,F_SETFL,flags|O_NONBLOCK)){close(fd);return -1;}
    int connected=connect(fd,(struct sockaddr *)&a,sizeof(a));
    if(connected){if(errno!=EINPROGRESS){close(fd);return -1;}struct pollfd wait={fd,POLLOUT,0};
        int err=0;socklen_t sz=sizeof(err);if(poll(&wait,1,700)<=0||getsockopt(fd,SOL_SOCKET,SO_ERROR,&err,&sz)||err){close(fd);return -1;}}
    if(fcntl(fd,F_SETFL,flags)){close(fd);return -1;}
    size_t bl=body?strlen(body):0;char head[2048];
    int hn=snprintf(head,sizeof(head),"%s %s HTTP/1.1\r\nHost: %s:%d\r\nConnection: close\r\nContent-Type: application/json\r\nX-PLDMGR-Request: 1\r\nX-ShadowKraken: 1\r\nContent-Length: %zu\r\n\r\n",method,path,host,port,bl);
    if(hn<0||(size_t)hn>=sizeof(head)||send_all(fd,head,(size_t)hn)||(bl&&send_all(fd,body,bl))){close(fd);return -1;}
    size_t used=0;ssize_t n;
    while(used+1<cap&&(n=recv(fd,out+used,cap-used-1,0))>0)used+=(size_t)n;
    close(fd);out[used]=0;
    if(used+1==cap)return -1;
    int status=0;char *p=strstr(out,"\r\n\r\n");
    if(!p||sscanf(out,"HTTP/%*s %d",&status)!=1)return -1;
    p+=4;memmove(out,p,used-(size_t)(p-out)+1);return status;
}
static int http(int port,const char *method,const char *path,const char *body,char *out,size_t cap) {
    struct in_addr loopback={.s_addr=htonl(INADDR_LOOPBACK)};
    return http_at(loopback,port,method,path,body,out,cap);
}
static int object(const char *s,jt *t,int cap){int n=json_parse(s,t,cap);return n>0&&t[0].type=='{'?n:-1;}
static int shadow_endpoint_at(struct in_addr address,char *buf,size_t cap) {
    if(http_at(address,10101,"POST","/api/v1/version","{}",buf,cap)!=200)
        return SK_ENDPOINT_UNKNOWN;
    return sk_shadow_endpoint(buf);
}
static int shadow_busy(int *ready,int paired,char *buf,size_t cap) {
    struct in_addr address={.s_addr=htonl(INADDR_LOOPBACK)};
    int endpoint=shadow_endpoint_at(address,buf,cap);
    if(endpoint==SK_ENDPOINT_KRAKEN&&paired){
        /* Kraken serves compatibility on loopback. ShadowMount may still
         * serve on this console's own interface through its wildcard bind. */
        struct ifaddrs *interfaces=NULL;
        if(getifaddrs(&interfaces)!=0)return 0;
        for(const struct ifaddrs *p=interfaces;p;p=p->ifa_next){
            if(!p->ifa_addr||p->ifa_addr->sa_family!=AF_INET||
               !(p->ifa_flags&IFF_UP)||(p->ifa_flags&IFF_LOOPBACK))continue;
            struct in_addr candidate=((const struct sockaddr_in *)p->ifa_addr)->sin_addr;
            if(shadow_endpoint_at(candidate,buf,cap)==SK_ENDPOINT_SHADOW){
                address=candidate;
                endpoint=SK_ENDPOINT_SHADOW;
                break;
            }
        }
        freeifaddrs(interfaces);
    }
    if(endpoint!=SK_ENDPOINT_SHADOW||
       http_at(address,10101,"POST","/api/v1/games/storage/status","{}",buf,cap)!=200)return 0;
    const int max_fields=16384;
    jt *fields=malloc((size_t)max_fields*sizeof(*fields));
    if(!fields)return 1;
    int busy=0,count=object(buf,fields,max_fields);
    if(count>=0&&jzero(buf,fields,jfield(buf,fields,count,0,"status"))){
        int active=jfield(buf,fields,count,0,"active"),queue=jfield(buf,fields,count,0,"queue_count");
        if(active>=0){
            *ready=1;
            busy=jtruth(buf,fields,active)||jtruth(buf,fields,jfield(buf,fields,count,0,"queue_running"))||
                 (queue>=0&&!jzero(buf,fields,queue));
        }
    }
    free(fields);
    return busy;
}
static int busy_api(int target,int *ready,int *game_busy,int paired) {
    const size_t cap=524288;
    char *buf=malloc(cap);
    *ready=0;
    if(!buf)return 1;
    int busy=0;
    if(target==SK_SHADOW)busy=shadow_busy(ready,paired,buf,cap);
    else if(http(8097,"GET","/api/state",NULL,buf,cap)==200){
        int running=0;
        busy=sk_kraken_status(buf,ready,&running,paired);
        *game_busy|=running;
    }
    free(buf);
    return busy;
}
static int prefix(const char *s,const char *p){return !strncmp(s,p,strlen(p));}
static int previous_shadow_pid,previous_kraken_pid;
/* elfldr can name every loaded ELF "payload.elf". Identify ownership from the
 * process's local listening sockets, then pin that PID through its shutdown.
 * Kraken's compatibility socket 10101 must not be mistaken for ShadowMount. */
static int process_ports(int pid){
    static int seen[16],seen_count;int debug=1;for(int j=0;j<seen_count;++j)if(seen[j]==pid)debug=0;if(debug&&seen_count<16)seen[seen_count++]=pid;else if(debug)debug=0;
    FILE *log=debug?fopen(SK_DIR "/probe.log","a"):NULL;
    int mib[4]={CTL_KERN,KERN_PROC,KERN_PROC_FILEDESC,pid};size_t len=0;
    int rc=sysctl(mib,4,NULL,&len,NULL,0);if(log){fprintf(log,"pid %d filedesc rc %d errno %d len %zu\n",pid,rc,errno,len);fflush(log);}
    if(rc||!len||len>4*1024*1024){if(log)fclose(log);return -1;}
    size_t cap=len+len/2;unsigned char *buf=malloc(cap);if(!buf)return -1;len=cap;
    if(sysctl(mib,4,buf,&len,NULL,0)){if(log){fprintf(log,"fetch errno %d\n",errno);fclose(log);}free(buf);return -1;}
    int mask=0;size_t off=0;
    while(off+sizeof(int)<=len){struct kinfo_file k;memset(&k,0,sizeof(k));int size;memcpy(&size,buf+off,sizeof(size));
        if(size<(int)(offsetof(struct kinfo_file,kf_sa_local)+sizeof(struct sockaddr_in))||(size_t)size>len-off){if(log){fprintf(log,"bad record size %d len %zu off %zu\n",size,len,off);fclose(log);}free(buf);return -1;}
        size_t n=(size_t)size<sizeof(k)?(size_t)size:sizeof(k);memcpy(&k,buf+off,n);
        if(log)fprintf(log,"fd %d type %d dom %d stype %d local %02x %02x %02x %02x\n",k.kf_fd,k.kf_type,k.kf_sock_domain,k.kf_sock_type,buf[off+48],buf[off+49],buf[off+50],buf[off+51]);
        if(k.kf_type==KF_TYPE_SOCKET&&k.kf_sock_domain==AF_INET&&k.kf_sock_type==SOCK_STREAM){
            struct sockaddr_in local,peer;memcpy(&local,&k.kf_sa_local,sizeof(local));memcpy(&peer,&k.kf_sa_peer,sizeof(peer));
            /* Only listeners (no connected peer), never this controller's client sockets. */
            if(peer.sin_port==0){int port=ntohs(local.sin_port);if(port==10101)mask|=1;if(port==8097)mask|=2;}
        }off+=(size_t)size;
    }if(log){fprintf(log,"mask %d\n",mask);fclose(log);}free(buf);return off==len?mask:-1;
}
static sk_observation observe_unlocked(void) {
    sk_observation o={0};int mib[4]={CTL_KERN,KERN_PROC,KERN_PROC_PROC,0};size_t len=0;
    if(sysctl(mib,4,NULL,&len,NULL,0)||!len||len>16*1024*1024)return o;
    size_t cap=len+len/2;unsigned char *p=malloc(cap);if(!p)return o;len=cap;
    if(sysctl(mib,4,p,&len,NULL,0)){free(p);return o;}
    size_t off=0;int found_shadow=0,found_kraken=0,generic[64],generic_count=0;
    while(off+4<=len){int size,pid;memcpy(&size,p+off,4);if(size<480||(size_t)size>len-off){free(p);return o;}
        memcpy(&pid,p+off+72,4);char name[21]={0};memcpy(name,p+off+447,20);
        if(pid!=getpid()&&!strcmp(name,"payload.elf")&&generic_count<64)generic[generic_count++]=pid;
        int ports=0;if(!strcmp(name,"payload.elf")||strstr(name,"kraken")||strstr(name,"shadow")||strstr(name,"Shadow"))ports=process_ports(pid);
        int kind=sk_process_kind(pid,(int)getpid(),previous_shadow_pid,previous_kraken_pid,name,ports);
        if(kind==SK_KRAKEN){++o.kraken;found_kraken=pid;}
        else if(kind==SK_SHADOW){++o.shadow;found_shadow=pid;}
        /* AppInfo layout from the same PS5 ABI as ShadowMountPlus. */
        struct {uint32_t app;uint64_t unknown;char title[14];unsigned char tail[60];} info;
        memset(&info,0,sizeof(info));if(!sceKernelGetAppInfo(pid,&info)){
            if(!memcmp(info.title,"PPSA",4)||!memcmp(info.title,"CUSA",4))o.game_busy=1;
        }
        off+=(size_t)size;
    }
    free(p);if(off!=len)return o;
    /* Some PS5 kernels do not expose FILEDESC. A valid manager-specific API
     * plus exactly one otherwise-unidentified generic ELF establishes its PID.
     * Ambiguous candidates stay blocked. The PID is retained until it exits,
     * even if the manager closes HTTP early during shutdown. */
    if(!o.shadow&&!o.kraken){int sr=0,kr=0;int kb=busy_api(SK_KRAKEN,&kr,&o.game_busy,0);int sb=0;if(!kr)sb=busy_api(SK_SHADOW,&sr,&o.game_busy,0);
        if(kr||sr){if(generic_count!=1){o.known=0;return o;}
            if(kr){o.kraken=1;found_kraken=generic[0];o.kraken_ready=kr;o.operation_busy=kb;}
            else{o.shadow=1;found_shadow=generic[0];o.shadow_ready=sr;o.operation_busy=sb;}
        }else if(generic_count){o.known=0;return o;}
    }
    previous_shadow_pid=found_shadow;previous_kraken_pid=found_kraken;
    int count=getfsstat(NULL,0,MNT_NOWAIT);if(count<=0||count>16384)return o;
    struct statfs *m=calloc((size_t)count+8,sizeof(*m));if(!m)return o;
    int got=getfsstat(m,(long)(((size_t)count+8)*sizeof(*m)),MNT_NOWAIT);if(got<=0||got>count+8){free(m);return o;}
    static int reported;FILE *ml=!reported?fopen(SK_DIR "/mounts.txt","w"):NULL;if(ml)reported=1;
    for(int i=0;i<got;++i){const char *from=m[i].f_mntfromname;const char *on=m[i].f_mntonname;if(prefix(from,"<above>:"))from+=8;
        int image=prefix(on,"/mnt/shadowmnt/")||prefix(on,"/mnt/krakenmount/");
        /* Pre-existing /data/homebrew app mounts can belong to kstuff itself.
         * They are not a manager's dynamic cache/image layer and must survive. */
        int title=prefix(on,"/system_ex/app/")&&(prefix(from,"/data/shadowmount/")||prefix(from,"/data/krakenmount/")||prefix(from,"/mnt/usb")||prefix(from,"/mnt/shadowmnt/")||prefix(from,"/mnt/krakenmount/"));
        if(image||title){++o.mounts;if(ml)fprintf(ml,"%s | %s | %s\n",m[i].f_fstypename,from,on);}
    }if(ml)fclose(ml);free(m);o.known=1;
    if(o.shadow)o.operation_busy|=busy_api(SK_SHADOW,&o.shadow_ready,&o.game_busy,o.shadow==1&&o.kraken==1);
    if(o.kraken){
        /* Kraken can be idle and waiting specifically for the active ShadowMount. */
        int idle_pair=o.shadow==1&&o.kraken==1&&o.shadow_ready&&!o.operation_busy&&!o.game_busy;
        o.operation_busy|=busy_api(SK_KRAKEN,&o.kraken_ready,&o.game_busy,idle_pair);
    }
    return o;
}
sk_observation sk_observe(void){static pthread_mutex_t probe_lock=PTHREAD_MUTEX_INITIALIZER;pthread_mutex_lock(&probe_lock);sk_observation value=observe_unlocked();pthread_mutex_unlock(&probe_lock);return value;}
/* Selection is resolved for every operation: never pin a PM slot across updates. */
static int prepare_target(int target,char *buf,jt *t) {
    char path[128];
    if(http(8084,"GET","/api/v1/info",NULL,buf,32768)!=200)return -1;
    int n=object(buf,t,1024);if(n<0||!jtruth(buf,t,jfield(buf,t,n,0,"ok"))||!jtruth(buf,t,jfield(buf,t,n,0,"enabled")))return -1;
    snprintf(path,sizeof(path),"/api/v1/status?id=%s",target==SK_SHADOW?"shadowmountplus":"kraken-mount");
    if(http(8084,"GET",path,NULL,buf,32768)!=200||(n=object(buf,t,1024))<0)return -1;
    int slots=jfield(buf,t,n,0,"slots"),chosen=-1,repo=0,total=0;
    if(!jtruth(buf,t,jfield(buf,t,n,0,"ok"))||slots<0||t[slots].type!='[')return -1;
    for(int i=slots+1;i<n&&t[i].start<t[slots].end;++i)if(t[i].parent==slots&&t[i].type=='{'){
        ++total;if(jfield(buf,t,n,i,"slot")<0)return -1;
        int k=jfield(buf,t,n,i,"kind");
        if(k>=0&&jeq(buf,t+k,"repo")){chosen=i;++repo;}else if(chosen<0)chosen=i;
    }
    if(chosen<0||repo>1||(!repo&&total!=1))return -1;
    return jstr(buf,t,jfield(buf,t,n,chosen,"slot"),selected_slot,sizeof(selected_slot));
}
int sk_prepare(void *unused,int target) {
    (void)unused;char *buf=malloc(32768);jt *t=malloc(1024*sizeof(*t));
    if(!buf||!t){free(buf);free(t);return -1;}
    int rc=prepare_target(target,buf,t);free(buf);free(t);return rc;
}
static int request_manager_stop(int target) {
    if(target==SK_SHADOW){struct stat st;if(lstat("/data/shadowmount/STOP",&st)==0)return -1;
        FILE *f=fopen("/data/shadowmount/STOP","wx");if(!f)return -1;return fclose(f);}
    char buf[8192];return http(8097,"POST","/api/quit","shutdown",buf,sizeof(buf))==204?0:-1;
}
int sk_stop(void *unused,int target) {
    (void)unused;sk_observation o=sk_observe();
    if(!o.known||o.game_busy||o.operation_busy||(target==SK_SHADOW?(!o.shadow_ready||o.kraken):(!o.kraken_ready||o.shadow)))return -1;
    return request_manager_stop(target);
}
int sk_stop_other(void *unused,int target) {
    (void)unused;
    if (target != SK_SHADOW && target != SK_KRAKEN) return -1;
    sk_observation fresh = sk_observe();
    if (!sk_can_keep(&fresh)) return -1;
    return request_manager_stop(target);
}
int sk_launch(void *unused,int target) {
    (void)unused;(void)target;sk_observation o=sk_observe();if(!o.known||o.shadow||o.kraken||o.mounts||o.game_busy)return -1;
    char encoded[768],path[850],buf[16384];size_t at=0;
    for(const unsigned char *p=(unsigned char *)selected_slot;*p;++p){if((*p>='a'&&*p<='z')||(*p>='A'&&*p<='Z')||(*p>='0'&&*p<='9')||strchr("-_.",*p))encoded[at++]=(char)*p;else{snprintf(encoded+at,sizeof(encoded)-at,"%%%02X",*p);at+=3;}if(at+4>=sizeof(encoded))return -1;}encoded[at]=0;
    snprintf(path,sizeof(path),"/api/v1/launch?slot=%s",encoded);
    if(http(8084,"POST",path,"",buf,sizeof(buf))!=200)return -1;
    jt t[64];int n=object(buf,t,64);return n>0&&jtruth(buf,t,jfield(buf,t,n,0,"ok"))?0:-1;
}
int sk_select(int target){char buf[8192];return http(SK_PORT,"POST","/api/switch",target==SK_SHADOW?"{\"target\":\"shadow\"}":"{\"target\":\"kraken\"}",buf,sizeof(buf))==202?0:1;}
/* Return-to-Home mechanism used by Payload Manager / unified-autoloader (etaHEN). */
void sk_home(void) {
    int h=sceKernelLoadStartModule("/system_ex/common_ex/lib/libSceShellUIUtil.sprx",0,NULL,0,NULL,NULL);if(h<0)return;
    int (*init)(void)=(void *)kernel_dynlib_dlsym(-1,(uint32_t)h,"sceShellUIUtilInitialize");
    int (*launch)(const char *,void *)=(void *)kernel_dynlib_dlsym(-1,(uint32_t)h,"sceShellUIUtilLaunchByUri");
    if(!init||!launch)return;struct{uint32_t size,user;}args={8,0};init();
    if(sceUserServiceGetForegroundUser((int *)&args.user)||!args.user||args.user==UINT32_MAX)sceUserServiceGetInitialUser((int *)&args.user);
    if(launch("pshomeui:navigateToHome?bootCondition=psButton",&args))sk_notify(NULL,sk_text("home_failed"));
}
static int put(const char *path,const void *bytes,size_t size){FILE *f=fopen(path,"wb");if(!f)return -1;int ok=fwrite(bytes,1,size,f)==size&&!fflush(f);if(fclose(f))ok=0;chmod(path,0666);return ok?0:-1;}
static int file_matches(const char *path,const unsigned char *expected,size_t size){
    struct stat st;if(lstat(path,&st)||!S_ISREG(st.st_mode)||(size_t)st.st_size!=size)return 0;
    FILE *f=fopen(path,"rb");if(!f)return 0;unsigned char buf[8192];size_t offset=0;int same=1;
    while(offset<size){size_t want=size-offset;if(want>sizeof(buf))want=sizeof(buf);if(fread(buf,1,want,f)!=want||memcmp(buf,expected+offset,want)){same=0;break;}offset+=want;}
    if(fclose(f))same=0;return same;
}
#include "assets.h"
int sk_tile(void) {
    const char *base="/user/app/SKRK00001";struct stat st;
    if(lstat(base,&st)==0){
        char text[1024]={0};FILE *f=fopen("/user/app/SKRK00001/sce_sys/param.json","rb");if(!f)return -1;size_t n=fread(text,1,sizeof(text)-1,f);fclose(f);
        if(!n||!strstr(text,"ShadowKraken"))return -1;
        if(access(SK_DIR "/tile.ok",F_OK)==0&&file_matches("/user/app/SKRK00001/sce_sys/icon0.png",sk_icon,sk_icon_len))return 0;
    }
    mkdir(base,0755);mkdir("/user/app/SKRK00001/sce_sys",0755);
    static const char param[]="{\"titleId\":\"SKRK00001\",\"applicationCategoryType\":65536,\"deeplinkUri\":\"http://127.0.0.1:8099/\",\"localizedParameters\":{\"defaultLanguage\":\"en-US\",\"en-US\":{\"titleName\":\"ShadowKraken\"},\"fr-FR\":{\"titleName\":\"ShadowKraken\"}}}";
    if(put("/user/app/SKRK00001/sce_sys/param.json",param,sizeof(param)-1)||put("/user/app/SKRK00001/sce_sys/icon0.png",sk_icon,sk_icon_len))return -1;
    if(sceAppInstUtilInitialize())return -1;
    uint32_t h=0;int (*title_dir)(const char *,const char *,void *)=NULL;
    if(!kernel_dynlib_handle(-1,"libSceAppInstUtil.sprx",&h))title_dir=(void *)kernel_dynlib_resolve(-1,h,"Wudg3Xe3heE");
    int rc=title_dir?title_dir("SKRK00001","/user/app/",NULL):sceAppInstUtilAppInstallAll(NULL);
    sceAppInstUtilTerminate();if(rc)return -1;
    return put(SK_DIR "/tile.ok",SK_VERSION "\n",sizeof(SK_VERSION "\n")-1);
}
