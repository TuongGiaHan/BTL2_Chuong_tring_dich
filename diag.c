#define _POSIX_C_SOURCE 200809L
#include "diag.h"
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>

typedef struct { char code[4]; int line; char *message; } DiagEntry;
static DiagEntry *entries;
static int entry_count, entry_cap;
static int lex_cascade_pending;

void diag_reset(void) {
    for (int i = 0; i < entry_count; ++i) free(entries[i].message);
    free(entries);
    entries = NULL; entry_count = entry_cap = 0; lex_cascade_pending = 0;
}

void diag_add(const char *code, int line, const char *fmt, ...) {
    char buf[1024];
    va_list args;
    va_start(args, fmt);
    vsnprintf(buf, sizeof(buf), fmt, args);
    va_end(args);
    if (entry_count == entry_cap) {
        int cap = entry_cap ? entry_cap * 2 : 16;
        DiagEntry *grown = (DiagEntry *)realloc(entries, (size_t)cap * sizeof(*grown));
        if (!grown) return;
        entries = grown; entry_cap = cap;
    }
    DiagEntry *e = &entries[entry_count];
    strncpy(e->code, code ? code : "OTH", 3); e->code[3] = '\0';
    e->line = line > 0 ? line : 0;
    e->message = strdup(buf);
    if (!e->message) return;
    ++entry_count;
    if (strcmp(e->code, "LEX") == 0) lex_cascade_pending = 1;
}

int diag_count(void) { return entry_count; }

int diag_take_lex_cascade(void) {
    int pending = lex_cascade_pending;
    lex_cascade_pending = 0;
    return pending;
}

static int utf8_len(const unsigned char *p) {
    unsigned char c = p[0];
    int n;
    if (c >= 0xC2 && c <= 0xDF) n = 2;
    else if (c >= 0xE0 && c <= 0xEF) n = 3;
    else if (c >= 0xF0 && c <= 0xF4) n = 4;
    else return 0;
    for (int i = 1; i < n; ++i) if ((p[i] & 0xC0) != 0x80) return 0;
    if (c == 0xE0 && p[1] < 0xA0) return 0;
    if (c == 0xED && p[1] > 0x9F) return 0;
    if (c == 0xF0 && p[1] < 0x90) return 0;
    if (c == 0xF4 && p[1] > 0x8F) return 0;
    return n;
}

void json_write_string(FILE *f, const char *s) {
    const unsigned char *p = (const unsigned char *)(s ? s : "");
    fputc('"', f);
    while (*p) {
        unsigned char c = *p;
        if (c == '"') fputs("\\\"", f);
        else if (c == '\\') fputs("\\\\", f);
        else if (c == '\n') fputs("\\n", f);
        else if (c == '\r') fputs("\\r", f);
        else if (c == '\t') fputs("\\t", f);
        else if (c < 0x20) fprintf(f, "\\u%04x", c);
        else if (c < 0x80) fputc(c, f);
        else {
            int n = utf8_len(p);
            if (n) { fwrite(p, 1, (size_t)n, f); p += n; continue; }
            fprintf(f, "\\u%04x", c);   /* invalid byte: keep the JSON valid */
        }
        ++p;
    }
    fputc('"', f);
}

int diag_write_log(const char *path, const char *source,
                   const char *symbols_json, const char *tac_json) {
    FILE *f = fopen(path, "w");
    if (!f) { perror("Cannot create log file"); return 0; }
    fputs("{\n  \"source\": ", f); json_write_string(f, source);
    fprintf(f, ",\n  \"status\": \"%s\",\n  \"errors\": [", entry_count == 0 ? "success" : "failed");
    for (int i = 0; i < entry_count; ++i) {
        fputs(i ? ",\n    {" : "\n    {", f);
        fputs("\"code\": ", f); json_write_string(f, entries[i].code);
        if (entries[i].line > 0) fprintf(f, ", \"line\": %d", entries[i].line);
        else fputs(", \"line\": null", f);
        fputs(", \"message\": ", f); json_write_string(f, entries[i].message);
        fputc('}', f);
    }
    fputs(entry_count ? "\n  ],\n" : "],\n", f);
    fprintf(f, "  \"symbols\": %s,\n", symbols_json ? symbols_json : "null");
    fprintf(f, "  \"tac\": %s\n}\n", tac_json ? tac_json : "null");
    return fclose(f) == 0;
}
