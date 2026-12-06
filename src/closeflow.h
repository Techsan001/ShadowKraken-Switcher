/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef SK_CLOSEFLOW_H
#define SK_CLOSEFLOW_H
#include "core.h"
typedef struct {int active,target,previous,attempted,stable;uint32_t app_id;uint64_t deadline;char title[16];} sk_close_flow;
typedef int (*sk_game_closer)(void *,uint32_t,const char *);
int sk_close_begin(sk_close_flow *,const sk_core *,const sk_observation *,int,uint32_t,const char *);
void sk_close_tick(sk_close_flow *,sk_core *,const sk_observation *,uint64_t,const sk_actions *,sk_game_closer);
int sk_close_authorized(const char *,const char *,uint64_t,uint64_t,int,int,int);
#endif
