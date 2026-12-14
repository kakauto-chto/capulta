#ifndef MYSTRING_H
#define MYSTRING_H

#include <stddef.h>


typedef struct {
    char  *data;
    size_t length;
    size_t capacity;
} String;

typedef enum {
    STR_OK = 0,        /* успех */
    STR_ERR_NULL,      /* передан нулевой указатель */
    STR_ERR_ALLOC,     /* не хватило памяти (или переполнение размера) */
    STR_ERR_RANGE,     /* позиция/длина выходят за границу строки */
    STR_NOT_FOUND      /* подстрока не найдена */
} StrError;

/* Создание из литерала (содержимое копируется). */
StrError str_create(String *s, const char *literal);

/* Уничтожение */
void str_destroy(String *s);

/* Число символов (без завершающего нуля). */
size_t str_length(const String *s);

/* Дописывает src в конец dst. Допустим вызов str_concat(&a, &a). */
StrError str_concat(String *dst, const String *src);

/*
 * Копирует len символов, начиная с pos, в новую строку dst.
 * pos + len > длины строки -> STR_ERR_RANGE. Нулевая длина допустима
 * (pos <= длины). dst == src допустим: тогда строка заменяется своей частью.
 */
StrError str_substr(const String *src, size_t pos, size_t len, String *dst);

/*
 * Прямой поиск первого вхождения literal. При успехе записывает позицию в *pos.
 * Пустой образец найден в позиции 0. Не найдено -> STR_NOT_FOUND (*pos не меняется).
 */
StrError str_find(const String *s, const char *literal, size_t *pos);

/* Отрицательное / 0 / положительное; сравнение побайтовое (как unsigned char). */
int str_compare(const String *a, const String *b);

/* Указатель на константное содержимое, всегда оканчивается '\0' (для нулевой строки - ""). */
const char *str_cstr(const String *s);

#endif /* MYSTRING_H */
