/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef SK_MANAGER_STATUS_H
#define SK_MANAGER_STATUS_H
enum { SK_ENDPOINT_UNKNOWN, SK_ENDPOINT_SHADOW, SK_ENDPOINT_KRAKEN };
int sk_shadow_endpoint(const char *json);
/* Returns operation-busy. Only a verified pair may allow a wait for ShadowMount. */
int sk_kraken_status(const char *json, int *ready, int *game_busy, int allow_shadow_wait);
#endif
