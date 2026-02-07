#ifndef STR_H
# define STR_H

# include <stdlib.h>
# include <string.h>

typedef struct {
    char *chars;
    size_t capacity;
    size_t length;
} String_Builder;

void sb_putc(String_Builder *sb, char c)
{
    if (sb->length + 1 >= sb->capacity) {
        if (sb->capacity == 0) {
            sb->capacity = 1;
            sb->chars = (char*)malloc(sb->capacity * sizeof(char));
        } else {
            sb->capacity *= 2;
            sb->chars = (char*)realloc(sb->chars, sb->capacity * sizeof(char));
        }
    }

    sb->chars[sb->length] = c;
    sb->length += 1;
}

void sb_puts(String_Builder *sb, const char *s)
{
    int length = strlen(s);
    for (size_t i = 0; i < length; ++i) {
        sb_putc(sb, s[i]);
    }
    sb->chars[sb->length] = 0;
}

void sb_puts_sized(String_Builder *sb, const char *s, size_t n)
{
    for (size_t i = 0; i < n; ++i) {
        sb_putc(sb, s[i]);
    }
    sb->chars[sb->length] = 0;
}

#endif // STR_H
