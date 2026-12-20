/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef SK_PLATFORM_H
#define SK_PLATFORM_H
#include "core.h"
#define SK_DIR "/data/shadowkraken"
#define SK_PORT 8099
typedef struct {uint32_t app_id;char title[16];char name[256];} sk_game;
int sk_current_game(sk_game *);
int sk_close_game(void *,uint32_t,const char *);
void sk_locale_refresh(void);
uint64_t sk_clock(void);
sk_observation sk_observe(void);
int sk_prepare(void *, int target);
int sk_stop(void *, int target);
int sk_stop_other(void *, int target);
int sk_launch(void *, int target);
void sk_notify(void *, const char *text);
void sk_home(void);
int sk_tile(void);
int sk_select(int target);
#endif
