/* SPDX-License-Identifier: GPL-3.0-or-later. Small bounded JSON reader. */
#ifndef SK_JSON_H
#define SK_JSON_H
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
typedef struct { int start, end, parent; char type; } jt;
static int json_parse(const char *s, jt *t, int cap) {
    int n = 0, parent = -1;
    for (int i = 0; s[i];) {
        unsigned char c = (unsigned char)s[i];
        if (isspace(c) || c == ':' || c == ',') { ++i; continue; }
        if (c == '}' || c == ']') {
            if (parent < 0 || t[parent].type != (c == '}' ? '{' : '[')) return -1;
            t[parent].end = ++i; parent = t[parent].parent; continue;
        }
        if (n >= cap) return -1;
        int k = n++; t[k] = (jt){i, 0, parent, (char)c};
        if (c == '{' || c == '[') { parent = k; ++i; continue; }
        if (c == '"') {
            ++i;
            while (s[i] && s[i] != '"') {
                if ((unsigned char)s[i] < 32) return -1;
                if (s[i] == '\\') { if (!s[++i]) return -1; }
                ++i;
            }
            if (!s[i]) return -1;
            t[k].end = ++i;
        } else {
            while (s[i] && !strchr(" \t\r\n,:]}", s[i])) ++i;
            if (i == t[k].start) return -1;
            t[k].end = i;
        }
    }
    return parent == -1 && n ? n : -1;
}
static int jeq(const char *s, const jt *t, const char *value) {
    int a = t->start + (t->type == '"'), b = t->end - (t->type == '"');
    return b-a == (int)strlen(value) && !memcmp(s+a, value, (size_t)(b-a));
}
static int jfield(const char *s, const jt *t, int n, int object, const char *key) {
    if (object < 0 || t[object].type != '{') return -1;
    for (int i = object+1; i+1<n && t[i].start<t[object].end; ++i)
        if (t[i].parent == object && t[i].type == '"' && jeq(s, t+i, key)) {
            int p=t[i].end;while(s[p]&&isspace((unsigned char)s[p]))++p;
            if(s[p]==':'&&t[i+1].parent==object)return i+1;
        }
    return -1;
}
static int jstr(const char *s, const jt *t, int i, char *out, size_t cap) {
    if (i < 0 || t[i].type != '"') return -1;
    size_t len = (size_t)(t[i].end-t[i].start-2);
    if (len >= cap || memchr(s+t[i].start+1, '\\', len)) return -1;
    memcpy(out, s+t[i].start+1, len); out[len] = 0; return 0;
}
static int jtruth(const char *s, const jt *t, int i) { return i >= 0 && jeq(s,t+i,"true"); }
static int jzero(const char *s, const jt *t, int i) { return i >= 0 && jeq(s,t+i,"0"); }
#endif
