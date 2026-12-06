/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "closeflow.h"
#include <string.h>
#include <stdio.h>
static int manager(const sk_observation *o){return o->shadow?SK_SHADOW:o->kraken?SK_KRAKEN:SK_NONE;}
int sk_close_authorized(const char *given,const char *expected,uint64_t expires,uint64_t now,int target,int planned,int confirmed){
 if(!confirmed||now>=expires||!expected[0]||strlen(given)!=32||strlen(expected)!=32||target!=planned)return 0;
 unsigned char diff=0;for(int i=0;i<32;++i)diff|=(unsigned char)(given[i]^expected[i]);return !diff;
}
int sk_close_begin(sk_close_flow *f,const sk_core *s,const sk_observation *o,int target,uint32_t id,const char *title){
 if(f->active||sk_busy(s)||!o->known||!o->game_busy||o->operation_busy||o->shadow+o->kraken!=1)return 409;
 if((target!=SK_SHADOW&&target!=SK_KRAKEN)||target==manager(o)||id==UINT32_MAX||strlen(title)!=9)return 409;
 if((o->shadow&&!o->shadow_ready)||(o->kraken&&!o->kraken_ready))return 409;
 memset(f,0,sizeof(*f));f->active=1;f->target=target;f->previous=manager(o);f->app_id=id;snprintf(f->title,sizeof(f->title),"%s",title);return 202;
}
static void failure(sk_close_flow *f,sk_core *s,const sk_actions *a,const char *message){f->active=0;s->phase=SK_ERROR;snprintf(s->message,sizeof(s->message),"%s",message);if(a->notify)a->notify(a->context,message);}
void sk_close_tick(sk_close_flow *f,sk_core *s,const sk_observation *o,uint64_t now,const sk_actions *a,sk_game_closer close_game){
 if(!f->active)return;
 if(!o->known||o->shadow+o->kraken!=1||manager(o)!=f->previous){failure(f,s,a,"Etat modifie : fermeture/basculement annule. Gestionnaire conserve.");return;}
 if(o->operation_busy){if(!f->attempted||now>=f->deadline)failure(f,s,a,"Le gestionnaire reste occupe : aucun payload arrete.");return;}
 if(!f->attempted){
  if(a->prepare(a->context,f->target)){failure(f,s,a,"Payload cible indisponible : jeu et gestionnaire conserves.");return;}
  if(close_game(a->context,f->app_id,f->title)){failure(f,s,a,"Fermeture refusee ou jeu modifie. Aucun payload arrete.");return;}
  f->attempted=1;f->deadline=now+20000;snprintf(s->message,sizeof(s->message),"Fermeture du jeu %s...",f->title);if(a->notify)a->notify(a->context,s->message);return;
 }
 if(o->game_busy){f->stable=0;if(now>=f->deadline)failure(f,s,a,"Le jeu reste actif. Aucun payload arrete ; fermeture manuelle necessaire.");return;}
 if(++f->stable<2)return;
 f->active=0;
 if(sk_request(s,o,f->target)!=202)failure(f,s,a,"Fermeture observee mais etat incompatible. Aucun payload arrete.");
}
