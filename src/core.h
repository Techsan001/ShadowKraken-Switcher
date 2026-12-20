/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef SK_CORE_H
#define SK_CORE_H
#include <stdint.h>
enum { SK_NONE, SK_SHADOW, SK_KRAKEN };
enum { SK_IDLE, SK_QUEUED, SK_STOPPING, SK_DELAY, SK_STARTING, SK_DONE, SK_ERROR,
       SK_KEEP_QUEUED, SK_KEEP_STOPPING };
typedef struct {
    int known, shadow, kraken, game_busy, operation_busy, mounts;
    int shadow_ready, kraken_ready;
} sk_observation;
typedef struct {
    void *context;
    int (*prepare)(void *, int);
    int (*stop)(void *, int);
    int (*launch)(void *, int);
    void (*notify)(void *, const char *);
    int (*stop_other)(void *, int);
} sk_actions;
typedef struct {
    int phase, target, previous, delay, stable, active;
    uint64_t deadline;
    char message[256];
} sk_core;
void sk_init(sk_core *s, int delay);
int sk_request(sk_core *s, const sk_observation *o, int target);
int sk_can_keep(const sk_observation *o);
int sk_request_keep(sk_core *s, const sk_observation *o, int target);
void sk_tick(sk_core *s, const sk_observation *o, uint64_t now, const sk_actions *a);
int sk_busy(const sk_core *s);
const char *sk_name(int manager);
int sk_process_kind(int pid,int self,int previous_shadow,int previous_kraken,const char *name,int ports);
#endif
