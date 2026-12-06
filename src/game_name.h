/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef SK_GAME_NAME_H
#define SK_GAME_NAME_H
#include <stddef.h>
int sk_game_name_json(const char *json,const char *title,char *out,size_t cap);
int sk_game_name_lookup(const char *root,const char *title,char *out,size_t cap);
#endif
