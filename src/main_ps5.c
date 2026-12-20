/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "platform.h"
#include "i18n.h"
#include "json.h"
#include "assets.h"
#include "version.h"
#include "closeflow.h"
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <pthread.h>
#include <signal.h>
#include <unistd.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>
#include <stdlib.h>
extern int sceUserServiceInitialize(void *);
extern int sceSystemServiceLaunchWebBrowser(const char *,void *);
static pthread_mutex_t lock=PTHREAD_MUTEX_INITIALIZER;
static sk_core core;
static sk_observation observation;
static int home_pending;
static uint64_t observed_at;
static sk_close_flow close_flow;
static sk_game planned_game;
static char close_cookie[33];
static uint64_t close_expires;
static int close_target;
static sk_actions actions={NULL,sk_prepare,sk_stop,sk_launch,sk_notify,sk_stop_other};
static void escaped(char *out,size_t cap,const char *in){size_t n=0;for(;*in&&n+7<cap;++in){unsigned char c=(unsigned char)*in;if(c=='"'||c=='\\'){out[n++]='\\';out[n++]=(char)c;}else if(c<32){snprintf(out+n,cap-n,"\\u%04x",c);n+=6;}else out[n++]=(char)c;}out[n]=0;}
static void state_json(char *out,size_t cap){
    char msg[1536];escaped(msg,sizeof(msg),core.message);
    const char *active=observation.shadow&&observation.kraken?"both":observation.shadow?"shadow":observation.kraken?"kraken":"none";
    int ready=(!observation.shadow||observation.shadow_ready)&&(!observation.kraken||observation.kraken_ready);
    int blocked=observation.game_busy||observation.operation_busy||!ready||observation.shadow>1||observation.kraken>1||(observation.shadow&&observation.kraken)||(!observation.shadow&&!observation.kraken&&observation.mounts);
    int can_keep=sk_can_keep(&observation);
    const char *error=core.phase==SK_ERROR?core.message:observation.game_busy?sk_text("game_blocked"):observation.operation_busy?sk_text("operation"):!ready?sk_text("unknown"):blocked&&!can_keep?sk_text("inconsistent"):"";
    char err[1536];
    sk_game game={0};sk_close_flow check={0};int can_close=0;char game_name[800]={0};
    if(observation.game_busy&&sk_current_game(&game)){int target=observation.shadow?SK_KRAKEN:SK_SHADOW;can_close=!close_flow.active&&sk_close_begin(&check,&core,&observation,target,game.app_id,game.title)==202;escaped(game_name,sizeof(game_name),game.name);}
    if(can_close)error=sk_text("confirm_hint");
    escaped(err,sizeof(err),error);
    snprintf(out,cap,"{\"version\":\"" SK_VERSION "\",\"language\":\"%s\",\"pid\":%d,\"observed_at\":%llu,\"clock\":%llu,\"simulation\":false,\"known\":%s,\"active\":\"%s\",\"busy\":%s,\"blocked\":%s,\"delay\":%d,\"phase\":%d,\"mounts\":%d,\"message\":\"%s\",\"error\":\"%s\",\"game_busy\":%s,\"can_close_game\":%s,\"can_keep\":%s,\"game_name\":\"%s\"}",sk_locale_tag(),(int)getpid(),(unsigned long long)observed_at,(unsigned long long)sk_clock(),observation.known?"true":"false",active,(sk_busy(&core)||close_flow.active)?"true":"false",blocked?"true":"false",core.delay,core.phase,observation.mounts,msg,err,observation.game_busy?"true":"false",can_close?"true":"false",can_keep?"true":"false",game_name);
}
static void *worker(void *arg){(void)arg;
    for(;;){sk_locale_refresh();sk_observation o=sk_observe();pthread_mutex_lock(&lock);observation=o;observed_at=sk_clock();
        if(home_pending){home_pending=0;sk_home();}
        sk_close_tick(&close_flow,&core,&observation,sk_clock(),&actions,sk_close_game);
        sk_tick(&core,&observation,sk_clock(),&actions);
        pthread_mutex_unlock(&lock);usleep(350000);
    }return NULL;
}
static int send_all(int fd,const void *bytes,size_t n){const char *p=bytes;while(n){ssize_t k=send(fd,p,n,0);if(k<=0)return -1;p+=k;n-=(size_t)k;}return 0;}
static void reply(int fd,int status,const char *type,const void *body,size_t len,int cache){char h[1024];
    int n=snprintf(h,sizeof(h),"HTTP/1.1 %d %s\r\nContent-Type: %s\r\nContent-Length: %zu\r\nConnection: close\r\nCache-Control: %s\r\nX-Content-Type-Options: nosniff\r\n\r\n",status,status==200?"OK":status==202?"Accepted":"Error",type,len,cache?"no-cache":"no-store");
    if(n>0&&!send_all(fd,h,(size_t)n))send_all(fd,body,len);
}
static void fail(int fd,int status,const char *msg){char body[2048],safe[1536];escaped(safe,sizeof(safe),msg);snprintf(body,sizeof(body),"{\"error\":\"%s\"}",safe);reply(fd,status,"application/json; charset=utf-8",body,strlen(body),0);}
static const char *header(const char *request,const char *name,char *value,size_t cap){
    const char *p=strstr(request,"\r\n");size_t keylen=strlen(name);if(!p)return NULL;p+=2;
    while(*p&&strncmp(p,"\r\n",2)){const char *end=strstr(p,"\r\n");if(!end)return NULL;
        if((size_t)(end-p)>keylen&&!strncasecmp(p,name,keylen)&&p[keylen]==':'){
            const char *v=p+keylen+1;while(v<end&&(*v==' '||*v=='\t'))++v;size_t n=(size_t)(end-v);if(n>=cap)return NULL;memcpy(value,v,n);value[n]=0;return value;
        }p=end+2;
    }return NULL;
}
static void handle(int fd,int local){
    char request[12288]={0};size_t used=0;char *sep=NULL;
    while(used+1<sizeof(request)){ssize_t n=recv(fd,request+used,sizeof(request)-used-1,0);if(n<=0)return;used+=(size_t)n;request[used]=0;if((sep=strstr(request,"\r\n\r\n")))break;}
    if(!sep){fail(fd,413,sk_text("invalid_request"));return;}
    char method[8],path[256],version[16];if(sscanf(request,"%7s %255s %15s",method,path,version)!=3){fail(fd,400,sk_text("invalid_request"));return;}
    if(strcmp(method,"GET")&&strcmp(method,"POST")){fail(fd,405,sk_text("invalid_request"));return;}
    if(!strcmp(method,"GET")){
        if(!strcmp(path,"/")){reply(fd,200,"text/html; charset=utf-8",sk_html,sk_html_len,1);return;}
        if(!strcmp(path,"/app.js")){reply(fd,200,"application/javascript; charset=utf-8",sk_js,sk_js_len,1);return;}
        if(!strcmp(path,"/locales.js")){reply(fd,200,"application/javascript; charset=utf-8",sk_locales,sk_locales_len,1);return;}
        if(!strcmp(path,"/shadow.png")){reply(fd,200,"image/png",sk_shadow,sk_shadow_len,1);return;}
        if(!strcmp(path,"/kraken.png")){reply(fd,200,"image/png",sk_kraken,sk_kraken_len,1);return;}
        if(!strcmp(path,"/icon.png")){reply(fd,200,"image/png",sk_icon,sk_icon_len,1);return;}
        if(!strcmp(path,"/shadowkraken.appcache")){static const char manifest[]="CACHE MANIFEST\n# ShadowKraken " SK_VERSION "\nCACHE:\n/\n/app.js\n/locales.js\n/shadow.png\n/kraken.png\nNETWORK:\n*\n";reply(fd,200,"text/cache-manifest",manifest,sizeof(manifest)-1,1);return;}
        if(!strcmp(path,"/api/state")){char json[4096];pthread_mutex_lock(&lock);state_json(json,sizeof(json));pthread_mutex_unlock(&lock);reply(fd,200,"application/json; charset=utf-8",json,strlen(json),0);return;}
        fail(fd,404,sk_text("invalid_request"));return;
    }
    /* Only the on-console selector can mutate state. No CORS, no remote POST. */
    char hv[256];if(!local||!header(request,"X-ShadowKraken",hv,sizeof(hv))||strcmp(hv,"1")){fail(fd,403,sk_text("local_only"));return;}
    if(header(request,"Origin",hv,sizeof(hv))&&strcmp(hv,"http://127.0.0.1:8099")&&strcmp(hv,"http://localhost:8099")){fail(fd,403,sk_text("local_only"));return;}
    int length=-1;if(header(request,"Content-Length",hv,sizeof(hv))){char *end=NULL;long n=strtol(hv,&end,10);if(n>=0&&n<=1024&&end&&!*end)length=(int)n;}
    if(header(request,"Transfer-Encoding",hv,sizeof(hv))){fail(fd,400,sk_text("invalid_request"));return;}
    if(length<0){fail(fd,400,sk_text("invalid_request"));return;}
    size_t bodyoff=(size_t)(sep+4-request);while(used<bodyoff+(size_t)length){ssize_t n=recv(fd,request+used,sizeof(request)-used-1,0);if(n<=0)return;used+=(size_t)n;}
    request[bodyoff+(size_t)length]=0;char *body=request+bodyoff;jt t[32];int n=json_parse(body,t,32);
    if(n<0||t[0].type!='{'){fail(fd,400,sk_text("invalid_request"));return;}
    if(!strcmp(path,"/api/delay")){
        int i=jfield(body,t,n,0,"delay");char *end=NULL;long d=i>=0?strtol(body+t[i].start,&end,10):-1;
        if(i<0||t[i].type=='"'||end!=body+t[i].end||d<0||d>15){fail(fd,400,sk_text("delay_invalid"));return;}
        pthread_mutex_lock(&lock);if(sk_busy(&core)||close_flow.active){pthread_mutex_unlock(&lock);fail(fd,409,sk_text("switching"));return;}
        char tmp[64];snprintf(tmp,sizeof(tmp),SK_DIR "/delay.tmp");FILE *f=fopen(tmp,"w");int ok=0;
        if(f){ok=fprintf(f,"%ld\n",d)>0&&!fflush(f);if(fclose(f))ok=0;if(ok&&rename(tmp,SK_DIR "/delay.txt"))ok=0;}
        if(ok)core.delay=(int)d;char json[4096];state_json(json,sizeof(json));pthread_mutex_unlock(&lock);
        if(!ok){fail(fd,500,sk_text("save_failed"));return;}reply(fd,200,"application/json",json,strlen(json),0);return;
    }
    if(!strcmp(path,"/api/close-plan")||!strcmp(path,"/api/close-and-switch")){
        int i=jfield(body,t,n,0,"target"),target=i>=0&&jeq(body,t+i,"shadow")?SK_SHADOW:i>=0&&jeq(body,t+i,"kraken")?SK_KRAKEN:SK_NONE;
        sk_observation fresh=sk_observe();sk_game game={0};int found=sk_current_game(&game);
        pthread_mutex_lock(&lock);observation=fresh;
        if(!strcmp(path,"/api/close-plan")){
            sk_close_flow check={0};if(!found||close_flow.active||sk_close_begin(&check,&core,&fresh,target,game.app_id,game.title)!=202){pthread_mutex_unlock(&lock);fail(fd,409,sk_text("close_unavailable"));return;}
            unsigned char random[16];arc4random_buf(random,sizeof(random));for(int k=0;k<16;++k)snprintf(close_cookie+2*k,3,"%02x",random[k]);
            planned_game=game;close_target=target;close_expires=sk_clock()+30000;char name[800],json[1200];escaped(name,sizeof(name),game.name);
            snprintf(json,sizeof(json),"{\"token\":\"%s\",\"game_name\":\"%s\",\"title_id\":\"%s\",\"expires_in\":30}",close_cookie,name,game.title);pthread_mutex_unlock(&lock);reply(fd,200,"application/json",json,strlen(json),0);return;
        }
        char given[80]={0};int token=jfield(body,t,n,0,"token"),confirmed=jfield(body,t,n,0,"confirmed");
        int ok=token>=0&&!jstr(body,t,token,given,sizeof(given))&&confirmed>=0&&sk_close_authorized(given,close_cookie,close_expires,sk_clock(),target,close_target,t[confirmed].type=='t'&&jeq(body,t+confirmed,"true"));
        if(!ok||!found||game.app_id!=planned_game.app_id||strcmp(game.title,planned_game.title)){pthread_mutex_unlock(&lock);fail(fd,409,sk_text("expired"));return;}
        close_cookie[0]=0;int status=sk_close_begin(&close_flow,&core,&fresh,target,game.app_id,game.title);char json[4096];state_json(json,sizeof(json));
        if(status!=202){pthread_mutex_unlock(&lock);fail(fd,409,sk_text("changed_retained"));return;}
        reply(fd,202,"application/json",json,strlen(json),0);home_pending=1;pthread_mutex_unlock(&lock);return;
    }
    if(!strcmp(path,"/api/keep")){
        int i=jfield(body,t,n,0,"target"),target=i>=0&&jeq(body,t+i,"shadow")?SK_SHADOW:i>=0&&jeq(body,t+i,"kraken")?SK_KRAKEN:SK_NONE;
        pthread_mutex_lock(&lock);
        observation=sk_observe();
        int status=close_flow.active?409:sk_request_keep(&core,&observation,target);
        char json[4096];state_json(json,sizeof(json));pthread_mutex_unlock(&lock);
        if(status!=202){fail(fd,status,sk_text("refused"));return;}
        reply(fd,202,"application/json",json,strlen(json),0);return;
    }
    if(!strcmp(path,"/api/switch")){
        int i=jfield(body,t,n,0,"target"),target=i>=0&&jeq(body,t+i,"shadow")?SK_SHADOW:i>=0&&jeq(body,t+i,"kraken")?SK_KRAKEN:SK_NONE;
        sk_observation fresh=sk_observe();pthread_mutex_lock(&lock);observation=fresh;
        int status=close_flow.active?409:sk_request(&core,&fresh,target);char json[4096];state_json(json,sizeof(json));
        if(status!=202){pthread_mutex_unlock(&lock);fail(fd,status,sk_text("refused"));return;}
        /* Commit the HTTP response before the worker returns the console to Home. */
        reply(fd,202,"application/json",json,strlen(json),0);home_pending=1;pthread_mutex_unlock(&lock);return;
    }
    fail(fd,404,sk_text("invalid_request"));
}
static int listener(void){
    int fd=socket(AF_INET,SOCK_STREAM,0);if(fd<0)return -1;int yes=1;setsockopt(fd,SOL_SOCKET,SO_REUSEADDR,&yes,sizeof(yes));
    struct sockaddr_in a;memset(&a,0,sizeof(a));a.sin_len=sizeof(a);a.sin_family=AF_INET;a.sin_port=htons(SK_PORT);a.sin_addr.s_addr=htonl(INADDR_ANY);
    if(bind(fd,(struct sockaddr *)&a,sizeof(a))||listen(fd,8)){close(fd);return -1;}return fd;
}
int main(int argc,char **argv){
    signal(SIGPIPE,SIG_IGN);
#ifdef SK_COMMAND
    (void)argc;(void)argv;return sk_select(SK_COMMAND);
#endif
    /* Local command entry for controlled integration tests; same checks as the UI. */
    if(argc==2&&!strcmp(argv[1],"select-shadow"))return sk_select(SK_SHADOW);
    if(argc==2&&!strcmp(argv[1],"select-kraken"))return sk_select(SK_KRAKEN);
    struct stat st;if(lstat(SK_DIR,&st)==0&&!S_ISDIR(st.st_mode))return 1;
    if(mkdir(SK_DIR,0755)&&errno!=EEXIST)return 1;
    int server=listener();if(server<0)return 1;
    sceUserServiceInitialize(NULL);
    sk_locale_refresh();
    int delay=3;FILE *f=fopen(SK_DIR "/delay.txt","r");if(f){int d;if(fscanf(f,"%d",&d)==1&&d>=0&&d<=15)delay=d;fclose(f);}sk_init(&core,delay);
    observation=sk_observe();
    if(observation.known&&!observation.game_busy&&!observation.operation_busy){if(sk_tile())sk_notify(NULL,sk_text("tile_failed"));}
    else sk_notify(NULL,sk_text("tile_deferred"));
    pthread_t thread;if(pthread_create(&thread,NULL,worker,NULL)){close(server);return 1;}pthread_detach(thread);
    char welcome[256];snprintf(welcome,sizeof(welcome),sk_text("started"),SK_VERSION);sk_notify(NULL,welcome);
    if(argc<2||strcmp(argv[1],"serve"))sceSystemServiceLaunchWebBrowser("http://127.0.0.1:8099/",NULL);
    for(;;){struct sockaddr_in client;socklen_t len=sizeof(client);int fd=accept(server,(struct sockaddr *)&client,&len);
        if(fd<0){if(errno==EINTR)continue;close(server);do{usleep(300000);server=listener();}while(server<0);continue;}
        struct timeval tv={3,0};setsockopt(fd,SOL_SOCKET,SO_RCVTIMEO,&tv,sizeof(tv));setsockopt(fd,SOL_SOCKET,SO_SNDTIMEO,&tv,sizeof(tv));handle(fd,client.sin_addr.s_addr==htonl(INADDR_LOOPBACK));close(fd);}return 0;
}
