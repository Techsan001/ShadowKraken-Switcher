/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "i18n.h"
#include "locales.h"
#include <stdatomic.h>
#include <string.h>
static _Atomic int console_language=1;
void sk_set_console_language(int code){atomic_store(&console_language,code>=0&&code<31?code:1);}
int sk_console_language(void){return atomic_load(&console_language);}
const char *sk_locale_tag(void){return sk_locale_names[sk_code_locales[sk_console_language()]];}
const char *sk_title_tag(void){return sk_title_tags[sk_console_language()];}
const char *sk_title_fallback_tag(void){return sk_fallback_title_tags[sk_code_locales[sk_console_language()]];}
const char *sk_text(const char *key){
    int locale=sk_code_locales[sk_console_language()];
    for(int i=0;i<SK_TEXT_COUNT;++i)if(!strcmp(key,sk_text_keys[i]))return sk_text_values[locale][i];
    return key; /* Only a developer error: CI checks literal keys against catalogues. */
}
