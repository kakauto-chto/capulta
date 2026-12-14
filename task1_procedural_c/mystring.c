#include "mystring.h"

#include <stdint.h>
#include <stdlib.h>


static size_t raw_length(const char *p)
{
    size_t n = 0;
    while (p[n] != '\0') {
        ++n;
    }
    return n;
}

static void zero_state(String *s)
{
    s->data = NULL;
    s->length = 0;
    s->capacity = 0;
}

static StrError ensure_capacity(String *s, size_t min_capacity)
{
    size_t new_capacity;
    char *new_data;
    size_t i;

    if (min_capacity <= s->capacity && s->data != NULL) {
        return STR_OK;
    }
    if (min_capacity >= SIZE_MAX - 1) {
        return STR_ERR_ALLOC;
    }

    new_capacity = s->capacity > 0 ? s->capacity : 15;
    while (new_capacity < min_capacity) {
        if (new_capacity > (SIZE_MAX - 1) / 2) {
            new_capacity = min_capacity; /* удвоение переполнилось - берём ровно нужное */
            break;
        }
        new_capacity *= 2;
    }

    new_data = (char *)malloc(new_capacity + 1);
    if (new_data == NULL) {
        return STR_ERR_ALLOC;
    }
    for (i = 0; i < s->length; ++i) {
        new_data[i] = s->data[i];
    }
    new_data[s->length] = '\0';

    free(s->data);
    s->data = new_data;
    s->capacity = new_capacity;
    return STR_OK;
}

StrError str_create(String *s, const char *literal)
{
    size_t len, i;
    char *buf;

    if (s == NULL) {
        return STR_ERR_NULL;
    }
    zero_state(s);
    if (literal == NULL) {
        return STR_ERR_NULL;
    }

    len = raw_length(literal);
    if (len >= SIZE_MAX - 1) {
        return STR_ERR_ALLOC;
    }
    buf = (char *)malloc(len + 1);
    if (buf == NULL) {
        return STR_ERR_ALLOC;
    }
    for (i = 0; i < len; ++i) {
        buf[i] = literal[i];
    }
    buf[len] = '\0';

    s->data = buf;
    s->length = len;
    s->capacity = len;
    return STR_OK;
}

void str_destroy(String *s)
{
    if (s == NULL) {
        return;
    }
    free(s->data);
    zero_state(s);
}

size_t str_length(const String *s)
{
    return s == NULL ? 0 : s->length;
}

StrError str_concat(String *dst, const String *src)
{
    size_t add_len, old_len, i;
    StrError err;

    if (dst == NULL || src == NULL) {
        return STR_ERR_NULL;
    }


    add_len = src->length;
    old_len = dst->length;

    if (add_len > SIZE_MAX - 2 - old_len) {
        return STR_ERR_ALLOC;
    }
    err = ensure_capacity(dst, old_len + add_len);
    if (err != STR_OK) {
        return err;
    }

    for (i = 0; i < add_len; ++i) {
        dst->data[old_len + i] = src->data[i];
    }
    dst->length = old_len + add_len;
    dst->data[dst->length] = '\0';
    return STR_OK;
}

StrError str_substr(const String *src, size_t pos, size_t len, String *dst)
{
    String tmp;
    size_t i;
    const char *from;

    if (src == NULL || dst == NULL) {
        return STR_ERR_NULL;
    }
    if (pos > src->length || len > src->length - pos) {
        return STR_ERR_RANGE;
    }

    from = (src->data != NULL) ? src->data + pos : "";
    tmp.data = (char *)malloc(len + 1);
    if (tmp.data == NULL) {
        return STR_ERR_ALLOC;
    }
    for (i = 0; i < len; ++i) {
        tmp.data[i] = from[i];
    }
    tmp.data[len] = '\0';
    tmp.length = len;
    tmp.capacity = len;

    if (dst == src) {
        free(dst->data);
    }
    *dst = tmp;
    return STR_OK;
}

StrError str_find(const String *s, const char *literal, size_t *pos)
{
    size_t plen, i, j;
    const char *hay;

    if (s == NULL || literal == NULL || pos == NULL) {
        return STR_ERR_NULL;
    }
    plen = raw_length(literal);
    if (plen == 0) {
        *pos = 0;
        return STR_OK;
    }
    if (plen > s->length) {
        return STR_NOT_FOUND;
    }

    hay = s->data;
    for (i = 0; i + plen <= s->length; ++i) {
        for (j = 0; j < plen; ++j) {
            if (hay[i + j] != literal[j]) {
                break;
            }
        }
        if (j == plen) {
            *pos = i;
            return STR_OK;
        }
    }
    return STR_NOT_FOUND;
}

int str_compare(const String *a, const String *b)
{
    size_t i, n;
    const unsigned char *pa, *pb;
    size_t la = str_length(a);
    size_t lb = str_length(b);

    pa = (const unsigned char *)str_cstr(a);
    pb = (const unsigned char *)str_cstr(b);
    n = la < lb ? la : lb;

    for (i = 0; i < n; ++i) {
        if (pa[i] != pb[i]) {
            return (int)pa[i] - (int)pb[i];
        }
    }
    if (la == lb) {
        return 0;
    }
    return la < lb ? -1 : 1;
}

const char *str_cstr(const String *s)
{
    if (s == NULL || s->data == NULL) {
        return "";
    }
    return s->data;
}
