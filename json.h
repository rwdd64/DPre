#ifndef JSON_H
# define JSON_H

# include <stdlib.h>
# include <string.h>
# include <stdint.h>
# include <stdio.h>

# include "str.h"

typedef struct {
    bool not_first_member;
    bool preceding_key;
    String_Builder sb;
} JSON_Builder;

void json_object_start(JSON_Builder *jb)
{
    if (jb->not_first_member && !jb->preceding_key) {
        sb_puts(&jb->sb, ",");
    }

    sb_puts(&jb->sb, "{");
    jb->not_first_member = false;
}

void json_object_end(JSON_Builder *jb)
{
    sb_puts(&jb->sb, "}");
}

void json_array_start(JSON_Builder *jb)
{
    if (jb->not_first_member && !jb->preceding_key) {
        sb_puts(&jb->sb, ",");
    }

    sb_puts(&jb->sb, "[");
    jb->not_first_member = false;
}

void json_array_end(JSON_Builder *jb)
{
    sb_puts(&jb->sb, "]");
}

void json_true(JSON_Builder *jb)
{
    if (jb->not_first_member && !jb->preceding_key) {
        sb_puts(&jb->sb, ",");
    }

    sb_puts(&jb->sb, "true");

    jb->not_first_member = true;
    jb->preceding_key = false;
}

void json_false(JSON_Builder *jb)
{
    if (jb->not_first_member && !jb->preceding_key) {
        sb_puts(&jb->sb, ",");
    }

    sb_puts(&jb->sb, "false");

    jb->not_first_member = true;
    jb->preceding_key = false;
}

void json_null(JSON_Builder *jb)
{
    if (jb->not_first_member && !jb->preceding_key) {
        sb_puts(&jb->sb, ",");
    }

    sb_puts(&jb->sb, "null");

    jb->not_first_member = true;
    jb->preceding_key = false;
}

void json_key(JSON_Builder *jb, const char *key)
{
    if (jb->not_first_member) {
        sb_puts(&jb->sb, ",");
    }

    sb_puts(&jb->sb, "\"");
    sb_puts(&jb->sb, key);
    sb_puts(&jb->sb, "\":");

    jb->not_first_member = true;
    jb->preceding_key = true;
}

void json_string(JSON_Builder *jb, const char *str)
{
    if (jb->not_first_member && !jb->preceding_key) {
        sb_puts(&jb->sb, ",");
    }

    if (str == NULL) {
        json_null(jb);
    } else {
        sb_puts(&jb->sb, "\"");
        sb_puts(&jb->sb, str);
        sb_puts(&jb->sb, "\"");
    }

    jb->not_first_member = true;
    jb->preceding_key = false;
}

void json_string_sized(JSON_Builder *jb, const char *str, size_t n)
{
    if (jb->not_first_member && !jb->preceding_key) {
        sb_puts(&jb->sb, ",");
    }

    if (str == NULL) {
        json_null(jb);
    } else {
        sb_puts(&jb->sb, "\"");
        sb_puts_sized(&jb->sb, str, n);
        sb_puts(&jb->sb, "\"");
    }

    jb->not_first_member = true;
    jb->preceding_key = false;
}

void json_int(JSON_Builder *jb, int n)
{
    if (jb->not_first_member && !jb->preceding_key) {
        sb_puts(&jb->sb, ",");
    }

    char buffer[64] = {0};
    snprintf(buffer, sizeof(buffer) - 1, "%d", n);

    sb_puts(&jb->sb, buffer);

    jb->not_first_member = true;
    jb->preceding_key = false;
}

void json_double(JSON_Builder *jb, double n)
{
    if (jb->not_first_member && !jb->preceding_key) {
        sb_puts(&jb->sb, ",");
    }

    char buffer[64] = {0};
    snprintf(buffer, sizeof(buffer) - 1, "%lf", n);

    sb_puts(&jb->sb, buffer);

    jb->not_first_member = true;
    jb->preceding_key = false;
}

void json_u64(JSON_Builder *jb, uint64_t n)
{
    if (jb->not_first_member && !jb->preceding_key) {
        sb_puts(&jb->sb, ",");
    }

    char buffer[64] = {0};
    snprintf(buffer, sizeof(buffer) - 1, "%lu", n);

    sb_puts(&jb->sb, buffer);

    jb->not_first_member = true;
    jb->preceding_key = false;
}

#endif // JSON_H
