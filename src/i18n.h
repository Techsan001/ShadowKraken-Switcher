/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef SK_I18N_H
#define SK_I18N_H
void sk_set_console_language(int code);
int sk_console_language(void);
const char *sk_locale_tag(void);
const char *sk_title_tag(void);
const char *sk_title_fallback_tag(void);
const char *sk_text(const char *key);
#endif
