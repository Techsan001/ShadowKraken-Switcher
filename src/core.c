/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "core.h"
#include "i18n.h"
#include <stdio.h>
#include <string.h>
const char *sk_name(int m) { return m == SK_SHADOW ? "ShadowMount Plus" : m == SK_KRAKEN ? "Kraken Mount" : sk_text("none"); }
int sk_process_kind(int pid,int self,int shadow,int kraken,const char *name,int ports){
    if(pid<=0||pid==self)return SK_NONE;
    if((kraken>0&&pid==kraken)||!strcmp(name,"kraken-mount.elf")||(ports>=0&&(ports&2)))return SK_KRAKEN;
    if((shadow>0&&pid==shadow)||!strcmp(name,"shadowmountplus.elf")||(ports>=0&&(ports&1)))return SK_SHADOW;
    return SK_NONE;
}
int sk_busy(const sk_core *s) {
    return (s->phase >= SK_QUEUED && s->phase <= SK_STARTING) ||
           s->phase == SK_KEEP_QUEUED || s->phase == SK_KEEP_STOPPING;
}
void sk_init(sk_core *s, int delay) { memset(s, 0, sizeof(*s)); s->delay = delay; }
static int current(const sk_observation *o) { return o->shadow ? SK_SHADOW : o->kraken ? SK_KRAKEN : SK_NONE; }
static int safe(const sk_observation *o) {
    return o->known && o->shadow <= 1 && o->kraken <= 1 && !(o->shadow && o->kraken) && !o->game_busy && !o->operation_busy;
}
static void message(sk_core *s, const sk_actions *a, int phase, const char *text) {
    s->phase = phase;
    snprintf(s->message, sizeof(s->message), "%s", text);
    if (a->notify) a->notify(a->context, text);
}
static void fail(sk_core *s, const sk_actions *a, const char *text) { message(s, a, SK_ERROR, text); }
int sk_can_keep(const sk_observation *o) {
    return o->known && o->shadow == 1 && o->kraken == 1 &&
           o->shadow_ready && o->kraken_ready && !o->game_busy && !o->operation_busy;
}
int sk_request_keep(sk_core *s, const sk_observation *o, int target) {
    if (target != SK_SHADOW && target != SK_KRAKEN) return 400;
    if (sk_busy(s) || !sk_can_keep(o)) return 409;
    s->target = target;
    s->previous = target == SK_SHADOW ? SK_KRAKEN : SK_SHADOW;
    s->phase = SK_KEEP_QUEUED;
    s->stable = 0;
    snprintf(s->message, sizeof(s->message), "%s", sk_text("accepted"));
    return 202;
}
static void tick_keep(sk_core *s, const sk_observation *o, uint64_t now, const sk_actions *a) {
    char text[256];
    if (s->phase == SK_KEEP_QUEUED) {
        if (!sk_can_keep(o)) { fail(s, a, sk_text("changed_retained")); return; }
        snprintf(text, sizeof(text), sk_text("stopping"), sk_name(s->previous));
        message(s, a, SK_KEEP_STOPPING, text);
        if (a->stop_other(a->context, s->previous)) { fail(s, a, sk_text("stop_failed")); return; }
        s->deadline = now + 60000;
        return;
    }

    if (!o->known) {
        s->stable = 0;
        if (now >= s->deadline) fail(s, a, sk_text("unknown"));
        return;
    }
    int kept_count = s->target == SK_SHADOW ? o->shadow : o->kraken;
    int other_count = s->target == SK_SHADOW ? o->kraken : o->shadow;
    int kept_ready = s->target == SK_SHADOW ? o->shadow_ready : o->kraken_ready;
    if (kept_count != 1 || other_count > 1) { fail(s, a, sk_text("changed")); return; }
    if (other_count == 0 && kept_ready) {
        if (++s->stable >= 2) {
            snprintf(text, sizeof(text), sk_text("ready"), sk_name(s->target));
            message(s, a, SK_DONE, text);
            return;
        }
    } else s->stable = 0;
    if (now >= s->deadline) fail(s, a, sk_text("stop_failed"));
}
int sk_request(sk_core *s, const sk_observation *o, int target) {
    if (sk_busy(s)) return 409;
    if (target != SK_SHADOW && target != SK_KRAKEN) return 400;
    if (!safe(o)) return 409;
    if ((o->shadow && !o->shadow_ready) || (o->kraken && !o->kraken_ready)) return 409;
    if (current(o) == target) return 409;
    if (!current(o) && o->mounts) return 409;
    s->target = target; s->previous = current(o); s->active = s->previous;
    s->phase = SK_QUEUED; s->stable = 0;
    snprintf(s->message, sizeof(s->message), "%s", sk_text("accepted"));
    return 202;
}
void sk_tick(sk_core *s, const sk_observation *o, uint64_t now, const sk_actions *a) {
    char text[256];
    s->active = current(o);
    if (!sk_busy(s)) return;
    if (s->phase == SK_KEEP_QUEUED || s->phase == SK_KEEP_STOPPING) {
        tick_keep(s, o, now, a);
        return;
    }
    if (!o->known) {
        /* A new loader child can exist briefly before its service identifies
         * it. Never take another action in that interval; wait within the
         * existing stop/start deadline, rather than misreporting a failure. */
        if ((s->phase==SK_STOPPING||s->phase==SK_STARTING)&&now<s->deadline)return;
        fail(s, a, sk_text("unknown_cancelled")); return;
    }
    if (o->shadow > 1 || o->kraken > 1 || (o->shadow && o->kraken)) {
        fail(s, a, sk_text("multiple_cancelled")); return;
    }
    if (o->game_busy || (o->operation_busy && s->phase != SK_STARTING)) {
        fail(s, a, sk_text("operation_cancelled")); return;
    }
    if (s->phase == SK_QUEUED) {
        if (current(o) != s->previous) { fail(s, a, sk_text("changed_cancelled")); return; }
        /* Resolve and validate the target BEFORE requesting the old one's stop. */
        if (a->prepare(a->context, s->target)) { fail(s, a, sk_text("target_retained")); return; }
        if (s->previous) {
            snprintf(text, sizeof(text), sk_text("stopping"), sk_name(s->previous));
            message(s, a, SK_STOPPING, text);
            if (a->stop(a->context, s->previous)) { fail(s, a, sk_text("stop_no_launch")); return; }
            s->deadline = now + 60000;
        } else {
            s->phase = SK_STOPPING; s->deadline = now + 60000;
        }
    } else if (s->phase == SK_STOPPING) {
        if (current(o) && current(o) != s->previous) { fail(s, a, sk_text("changed_cancelled")); return; }
        if (!o->shadow && !o->kraken && !o->mounts) {
            if (++s->stable >= 2) {
                snprintf(text, sizeof(text), sk_text("waiting"), s->delay);
                message(s, a, SK_DELAY, text); s->deadline = now + (uint64_t)s->delay * 1000;
            }
        } else s->stable = 0;
        if (s->phase == SK_STOPPING && now >= s->deadline) fail(s, a, sk_text("cleanup_no_launch"));
    } else if (s->phase == SK_DELAY) {
        if (o->shadow || o->kraken || o->mounts) { fail(s, a, sk_text("reappeared_cancelled")); return; }
        if (now >= s->deadline) {
            snprintf(text, sizeof(text), sk_text("starting"), sk_name(s->target));
            message(s, a, SK_STARTING, text);
            if (a->launch(a->context, s->target)) { fail(s, a, sk_text("launch_failed")); return; }
            s->deadline = now + 90000;
        }
    } else if (s->phase == SK_STARTING) {
        int ready = s->target == SK_SHADOW ? o->shadow_ready : o->kraken_ready;
        if (current(o) && current(o) != s->target) { fail(s, a, sk_text("wrong_cancelled")); return; }
        if (current(o) == s->target && ready) {
            snprintf(text, sizeof(text), sk_text("ready"), sk_name(s->target));
            message(s, a, SK_DONE, text);
        } else if (now >= s->deadline) fail(s, a, sk_text("start_no_launch"));
    }
}
