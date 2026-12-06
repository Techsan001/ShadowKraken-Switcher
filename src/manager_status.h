/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef SK_MANAGER_STATUS_H
#define SK_MANAGER_STATUS_H
/* Returns operation-busy. Invalid/unknown responses fail closed (ready=0). */
int sk_kraken_status(const char *json, int *ready, int *game_busy);
#endif
