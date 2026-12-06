/* SPDX-License-Identifier: GPL-3.0-or-later. Display metadata only. */
#include "game_name.h"
#include "i18n.h"
#include "json.h"
#include <stdio.h>
static int title_valid(const char *s){
    if(strlen(s)!=9||(strncmp(s,"PPSA",4)&&strncmp(s,"CUSA",4)))return 0;
    for(int i=4;i<9;++i)if(s[i]<'0'||s[i]>'9')return 0;
    return 1;
}
static int hex4(const char *s,unsigned *out){
    unsigned value=0;for(int k=0;k<4;++k){unsigned c=(unsigned char)s[k];int h=c>='0'&&c<='9'?(int)c-'0':c>='a'&&c<='f'?(int)c-'a'+10:c>='A'&&c<='F'?(int)c-'A'+10:-1;if(h<0)return -1;value=(value<<4)|(unsigned)h;}*out=value;return 0;
}
static int text(const char *s,const jt *t,int i,char *out,size_t cap){
    if(!cap)return -1;
    out[0]=0;if(i<0||t[i].type!='"')return -1;
    int p=t[i].start+1,end=t[i].end-1;size_t n=0;
    while(p<end){unsigned c=(unsigned char)s[p++];char bytes[4];size_t count=1;
        if(c=='\\'){
            if(p>=end)goto bad;
            c=(unsigned char)s[p++];
            if(c=='u'){
                if(end-p<4||hex4(s+p,&c))goto bad;
                p+=4;
                if(c>=0xd800&&c<=0xdbff){unsigned low;if(end-p<6||s[p]!='\\'||s[p+1]!='u'||hex4(s+p+2,&low)||low<0xdc00||low>0xdfff)goto bad;p+=6;c=0x10000+((c-0xd800)<<10)+(low-0xdc00);}
                else if(c>=0xdc00&&c<=0xdfff)goto bad;
                if(c<32)c=' ';
                if(c<0x80)bytes[0]=(char)c;
                else if(c<0x800){bytes[0]=(char)(0xc0|(c>>6));bytes[1]=(char)(0x80|(c&63));count=2;}
                else if(c<0x10000){bytes[0]=(char)(0xe0|(c>>12));bytes[1]=(char)(0x80|((c>>6)&63));bytes[2]=(char)(0x80|(c&63));count=3;}
                else{bytes[0]=(char)(0xf0|(c>>18));bytes[1]=(char)(0x80|((c>>12)&63));bytes[2]=(char)(0x80|((c>>6)&63));bytes[3]=(char)(0x80|(c&63));count=4;}
            }else if(c=='"'||c=='\\'||c=='/')bytes[0]=(char)c;
            else if(c=='b'||c=='f'||c=='n'||c=='r'||c=='t')bytes[0]=' ';
            else goto bad;
        }else{if(c<32)goto bad;bytes[0]=(char)c;}
        if(n+count>=cap)goto bad;
        memcpy(out+n,bytes,count);n+=count;
    }
    while(n&&isspace((unsigned char)out[n-1]))--n;
    size_t first=0;while(first<n&&isspace((unsigned char)out[first]))++first;
    if(first){n-=first;memmove(out,out+first,n);}out[n]=0;return n?0:-1;
bad:out[0]=0;return -1;
}
static int localized(const char *s,jt *t,int n,int lp,const char *lang,char *out,size_t cap){
    int obj=jfield(s,t,n,lp,lang);if(obj<0)return -1;
    return text(s,t,jfield(s,t,n,obj,"titleName"),out,cap);
}
int sk_game_name_json(const char *s,const char *title,char *out,size_t cap){
    if(!cap)return -1;
    out[0]=0;if(!title_valid(title))return -1;
    jt *t=malloc(2048*sizeof(*t));if(!t)return -1;int rc=-1,n=json_parse(s,t,2048);
    if(n<=0||t[0].type!='{')goto end;
    int id=jfield(s,t,n,0,"titleId"),lp=jfield(s,t,n,0,"localizedParameters");
    if(id<0||t[id].type!='"'||!jeq(s,t+id,title)||lp<0||t[lp].type!='{')goto end;
    if(!localized(s,t,n,lp,sk_title_tag(),out,cap)){rc=0;goto end;}
    if(strcmp(sk_title_tag(),sk_title_fallback_tag())&&!localized(s,t,n,lp,sk_title_fallback_tag(),out,cap)){rc=0;goto end;}
    char lang[32];if(!jstr(s,t,jfield(s,t,n,lp,"defaultLanguage"),lang,sizeof(lang))&&!localized(s,t,n,lp,lang,out,cap)){rc=0;goto end;}
    if(!localized(s,t,n,lp,"en-US",out,cap)){rc=0;goto end;}
    for(int i=lp+1;i<n&&t[i].start<t[lp].end;++i)if(t[i].parent==lp&&t[i].type=='{'&&!text(s,t,jfield(s,t,n,i,"titleName"),out,cap)){rc=0;break;}
end:free(t);return rc;
}
int sk_game_name_lookup(const char *root,const char *title,char *out,size_t cap){
    if(!cap)return -1;
    out[0]=0;if(!title_valid(title))return -1;
    char path[1024],*buf=malloc(65537);if(!buf)return -1;int rc=-1;
    /* Installed PS5 titles have central appmeta even without a mounted app.
     * The mounted metadata remains the fallback for folder/image sources. */
    const char *patterns[]={"%s/user/appmeta/%s/param.json","%s/system_ex/app/%s/sce_sys/param.json"};
    for(size_t i=0;i<sizeof(patterns)/sizeof(patterns[0]);++i){
        int size=snprintf(path,sizeof(path),patterns[i],root,title);if(size<0||(size_t)size>=sizeof(path))continue;
        FILE *f=fopen(path,"rb");if(!f)continue;size_t length=fread(buf,1,65536,f);int bad=ferror(f);fclose(f);
        if(bad||length>=65536)continue;
        buf[length]=0;
        if(!sk_game_name_json(buf,title,out,cap)){rc=0;break;}
    }
    free(buf);return rc;
}
