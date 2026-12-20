/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "manager_status.h"
#include "json.h"
static int boolean(const char *s,const jt *t,int i) {
    return i>=0&&((t[i].type=='t'&&jeq(s,t+i,"true"))||(t[i].type=='f'&&jeq(s,t+i,"false")));
}
int sk_shadow_endpoint(const char *s) {
    jt t[256];
    int n=json_parse(s,t,256);
    if(n<=0||t[0].type!='{'||!jzero(s,t,jfield(s,t,n,0,"status")))
        return SK_ENDPOINT_UNKNOWN;
    int shadow=jfield(s,t,n,0,"shadowmount_version");
    int kraken=jfield(s,t,n,0,"kraken_mount_version");
    if((shadow>=0)==(kraken>=0))return SK_ENDPOINT_UNKNOWN;
    char version[96];
    if(jstr(s,t,shadow>=0?shadow:kraken,version,sizeof(version))||
       version[0]<'0'||version[0]>'9')return SK_ENDPOINT_UNKNOWN;
    return shadow>=0?SK_ENDPOINT_SHADOW:SK_ENDPOINT_KRAKEN;
}
int sk_kraken_status(const char *s,int *ready,int *game_busy,int allow_shadow_wait) {
    *ready=0;*game_busy=0;
    jt *t=malloc(16384*sizeof(*t));if(!t)return 1;
    int busy=1,n=json_parse(s,t,16384);
    if(n<=0||t[0].type!='{')goto end;
    int ver=jfield(s,t,n,0,"version"),running=jfield(s,t,n,0,"running"),ins=jfield(s,t,n,0,"install");
    int wait=jfield(s,t,n,0,"waiting"),paused=jfield(s,t,n,0,"paused"),work=jfield(s,t,n,0,"busy");
    if(ver<0||t[ver].type!='"'||t[ver].end-t[ver].start<3||running<0||t[running].type!='['||ins<0||t[ins].type!='{')goto end;
    if(wait<0||!boolean(s,t,paused)||!boolean(s,t,work))goto end;
    int waiting_for_shadow=t[wait].type=='"'&&jeq(s,t+wait,"shadowmount");
    int actively_serving=t[wait].type=='n'&&jeq(s,t+wait,"null");
    if(!actively_serving&&!(allow_shadow_wait&&waiting_for_shadow))goto end;
    int install=jfield(s,t,n,ins,"running");if(!boolean(s,t,install))goto end;
    for(int i=running+1;i<n&&t[i].start<t[running].end;++i) {
        if(t[i].parent!=running)continue;
        char title[16];if(jstr(s,t,i,title,sizeof(title))||strlen(title)!=9)goto end;
        if(strncmp(title,"PPSA",4)&&strncmp(title,"CUSA",4))goto end;
        for(int k=4;k<9;++k)if(title[k]<'0'||title[k]>'9')goto end;
        *game_busy=1;
    }
    /* Kraken 0.4.4 web.rs: paused = !running.is_empty(). This is the
     * scan pause caused by a game, not a copy/install/scan operation.
     * Keep games in game_busy so a plain switch remains prohibited. */
    if(jtruth(s,t,paused)!=*game_busy)goto end;
    if(waiting_for_shadow&&(*game_busy||jtruth(s,t,install)||jtruth(s,t,work)))goto end;
    busy=jtruth(s,t,install)||jtruth(s,t,work);
    *ready=1;
end:free(t);return busy;
}
