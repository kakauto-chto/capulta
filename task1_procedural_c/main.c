#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#include "mystring.h"

static int g_failures = 0;

#define CHECK(cond)                                                          \
    do {                                                                     \
        if (cond) {                                                          \
            printf("  [ok]   %s\n", #cond);                                  \
        } else {                                                             \
            printf("  [FAIL] %s (строка %d)\n", #cond, __LINE__);            \
            ++g_failures;                                                    \
        }                                                                    \
    } while (0)

static void show(const char *label, const String *s)
{
    printf("  %s = \"%s\" (длина %zu, ёмкость %zu)\n", label, str_cstr(s),
           str_length(s), s->capacity);
}

static int same(const char *a, const char *b)
{
    while (*a != '\0' && *a == *b) {
        ++a;
        ++b;
    }
    return *a == *b;
}

static void demo_create_and_empty(void)
{
    String s, e;
    printf("== Создание, пустая строка ==\n");

    CHECK(str_create(&s, "Hello") == STR_OK);
    show("s", &s);
    CHECK(str_length(&s) == 5);
    CHECK(str_cstr(&s)[5] == '\0');

    CHECK(str_create(&e, "") == STR_OK);
    show("e", &e);
    CHECK(str_length(&e) == 0);
    CHECK(str_cstr(&e)[0] == '\0');

    str_destroy(&s); /* str_create не освобождает прежнее содержимое */
    CHECK(str_create(NULL, "x") == STR_ERR_NULL);
    CHECK(str_create(&s, NULL) == STR_ERR_NULL); /* s переходит в нулевое состояние */
    CHECK(str_length(&s) == 0);
    CHECK(same(str_cstr(&s), ""));

    /* конкатенация с пустой строкой в обе стороны */
    {
        String a, b;
        str_create(&a, "abc");
        str_create(&b, "");
        CHECK(str_concat(&a, &b) == STR_OK);
        CHECK(same(str_cstr(&a), "abc"));
        CHECK(str_concat(&b, &a) == STR_OK);
        CHECK(same(str_cstr(&b), "abc"));
        str_destroy(&a);
        str_destroy(&b);
    }

    str_destroy(&s);
    str_destroy(&e);
    str_destroy(&e); /* повторное уничтожение безопасно */
    CHECK(e.data == NULL);
}

static void demo_concat(void)
{
    String a, b;
    int i;
    printf("== Конкатенация, в том числе с самой собой ==\n");

    str_create(&a, "Hello, ");
    str_create(&b, "world!");
    CHECK(str_concat(&a, &b) == STR_OK);
    show("a", &a);
    CHECK(same(str_cstr(&a), "Hello, world!"));
    CHECK(str_cstr(&a)[str_length(&a)] == '\0');

    str_destroy(&a);
    str_destroy(&b);

    /* Самоконкатенация: ёмкость маленькая, значит растёт буфер (главная ловушка) */
    str_create(&a, "ab");
    CHECK(str_concat(&a, &a) == STR_OK);
    show("a", &a);
    CHECK(same(str_cstr(&a), "abab"));

    for (i = 0; i < 6; ++i) {
        CHECK(str_concat(&a, &a) == STR_OK); /* 4 -> 8 -> ... -> 256, несколько перевыделений */
    }
    CHECK(str_length(&a) == 4u << 6);
    {
        size_t k;
        int ok = 1;
        for (k = 0; k < str_length(&a); ++k) {
            if (str_cstr(&a)[k] != (k % 2 == 0 ? 'a' : 'b')) {
                ok = 0;
            }
        }
        CHECK(ok);
    }
    CHECK(str_cstr(&a)[str_length(&a)] == '\0');
    str_destroy(&a);

    /* самоконкатенация пустой строки */
    str_create(&a, "");
    CHECK(str_concat(&a, &a) == STR_OK);
    CHECK(str_length(&a) == 0);
    str_destroy(&a);

    /* ошибки */
    str_create(&a, "x");
    CHECK(str_concat(&a, NULL) == STR_ERR_NULL);
    CHECK(str_concat(NULL, &a) == STR_ERR_NULL);
    CHECK(same(str_cstr(&a), "x"));
    str_destroy(&a);
}

static void demo_substr(void)
{
    String s, sub;
    printf("== Подстрока ==\n");
    str_create(&s, "Hello, world");

    CHECK(str_substr(&s, 7, 5, &sub) == STR_OK);
    show("sub", &sub);
    CHECK(same(str_cstr(&sub), "world"));
    CHECK(str_cstr(&sub)[5] == '\0');
    str_destroy(&sub);

    CHECK(str_substr(&s, 3, 0, &sub) == STR_OK); /* нулевая длина */
    CHECK(str_length(&sub) == 0);
    CHECK(same(str_cstr(&sub), ""));
    str_destroy(&sub);

    CHECK(str_substr(&s, str_length(&s), 0, &sub) == STR_OK); /* позиция == длина, длина 0 */
    CHECK(str_length(&sub) == 0);
    str_destroy(&sub);

    CHECK(str_substr(&s, 0, str_length(&s), &sub) == STR_OK); /* вся строка */
    CHECK(str_compare(&s, &sub) == 0);
    str_destroy(&sub);

    CHECK(str_substr(&s, 13, 0, &sub) == STR_ERR_RANGE);  /* позиция за границей */
    CHECK(str_substr(&s, 7, 6, &sub) == STR_ERR_RANGE);   /* хвост выходит за границу */
    CHECK(str_substr(&s, 1, (size_t)-1, &sub) == STR_ERR_RANGE); /* переполнение pos+len */
    CHECK(str_substr(NULL, 0, 0, &sub) == STR_ERR_NULL);
    CHECK(str_substr(&s, 0, 0, NULL) == STR_ERR_NULL);

    /* подстрока самой в себя */
    CHECK(str_substr(&s, 0, 5, &s) == STR_OK);
    CHECK(same(str_cstr(&s), "Hello"));
    str_destroy(&s);

    /* подстрока пустой строки */
    str_create(&s, "");
    CHECK(str_substr(&s, 0, 0, &sub) == STR_OK);
    CHECK(str_length(&sub) == 0);
    CHECK(str_substr(&s, 0, 1, &sub) == STR_ERR_RANGE);
    str_destroy(&sub);
    str_destroy(&s);
}

static void demo_find(void)
{
    String s, e;
    size_t pos = 12345;
    printf("== Поиск подстроки ==\n");

    str_create(&s, "abracadabra");

    CHECK(str_find(&s, "abra", &pos) == STR_OK && pos == 0);
    CHECK(str_find(&s, "cad", &pos) == STR_OK && pos == 4);
    CHECK(str_find(&s, "a", &pos) == STR_OK && pos == 0);
    CHECK(str_find(&s, "bra", &pos) == STR_OK && pos == 1); /* первое вхождение */

    CHECK(str_find(&s, "dabra", &pos) == STR_OK && pos == 6);   /* вхождение в самом конце */
    CHECK(str_find(&s, "abracadabra", &pos) == STR_OK && pos == 0); /* весь текст */
    CHECK(str_find(&s, "a", &pos) == STR_OK && pos == 0);

    pos = 12345;
    CHECK(str_find(&s, "xyz", &pos) == STR_NOT_FOUND);           /* отсутствует */
    CHECK(pos == 12345);                                          /* *pos не тронут */
    CHECK(str_find(&s, "abracadabrax", &pos) == STR_NOT_FOUND);  /* образец длиннее строки */
    CHECK(str_find(&s, "abrb", &pos) == STR_NOT_FOUND);          /* частичное совпадение */

    CHECK(str_find(&s, "", &pos) == STR_OK && pos == 0);         /* пустой образец */

    str_create(&e, "");
    pos = 777;
    CHECK(str_find(&e, "a", &pos) == STR_NOT_FOUND);             /* поиск в пустой строке */
    CHECK(str_find(&e, "", &pos) == STR_OK && pos == 0);

    CHECK(str_find(NULL, "a", &pos) == STR_ERR_NULL);
    CHECK(str_find(&s, NULL, &pos) == STR_ERR_NULL);
    CHECK(str_find(&s, "a", NULL) == STR_ERR_NULL);

    str_destroy(&e);
    str_destroy(&s);
}

static void demo_compare(void)
{
    String a, b, c, e;
    printf("== Сравнение ==\n");
    str_create(&a, "apple");
    str_create(&b, "banana");
    str_create(&c, "apple");
    str_create(&e, "");

    CHECK(str_compare(&a, &b) < 0);
    CHECK(str_compare(&b, &a) > 0);
    CHECK(str_compare(&a, &c) == 0);
    CHECK(str_compare(&a, &a) == 0);
    CHECK(str_compare(&e, &a) < 0);   /* пустая меньше непустой */
    CHECK(str_compare(&a, &e) > 0);
    CHECK(str_compare(&e, &e) == 0);

    str_destroy(&c);
    str_create(&c, "app"); /* префикс меньше */
    CHECK(str_compare(&c, &a) < 0);
    CHECK(str_compare(&a, &c) > 0);

    str_destroy(&c);
    str_create(&c, "\xFF"); /* байты больше 127 сравниваются как unsigned */
    str_destroy(&b);
    str_create(&b, "a");
    CHECK(str_compare(&c, &b) > 0);

    str_destroy(&a);
    str_destroy(&b);
    str_destroy(&c);
    str_destroy(&e);
}

/* Замер: хранение длины против прохода по строке при каждом обращении. */
static void demo_length_benchmark(void)
{
    enum { MB = 1024 * 1024, REPEATS = 300 };
    String big, chunk;
    size_t i;
    volatile size_t sink = 0;
    clock_t t0, t1, t2;
    double stored_ms, scanned_ms;

    printf("== Замер: хранимая длина против прохода до '\\0' (строка 1 МБ, %d обращений) ==\n",
           REPEATS);

    str_create(&big, "x");
    while (str_length(&big) < (size_t)MB) {
        str_concat(&big, &big);
    }
    str_substr(&big, 0, (size_t)MB, &chunk);

    t0 = clock();
    for (i = 0; i < REPEATS; ++i) {
        sink += str_length(&chunk);
    }
    t1 = clock();
    for (i = 0; i < REPEATS; ++i) {
        const char *p = str_cstr(&chunk);
        size_t n = 0;
        while (p[n] != '\0') {
            ++n;
        }
        sink += n;
    }
    t2 = clock();

    stored_ms = 1000.0 * (double)(t1 - t0) / CLOCKS_PER_SEC;
    scanned_ms = 1000.0 * (double)(t2 - t1) / CLOCKS_PER_SEC;
    printf("  хранимая длина:  %.3f мс\n", stored_ms);
    printf("  проход до нуля:  %.3f мс\n", scanned_ms);
    (void)sink;

    str_destroy(&chunk);
    str_destroy(&big);
}

int main(void)
{
    demo_create_and_empty();
    demo_concat();
    demo_substr();
    demo_find();
    demo_compare();
    demo_length_benchmark();

    if (g_failures == 0) {
        printf("\nВсе проверки пройдены.\n");
        return EXIT_SUCCESS;
    }
    printf("\nПровалено проверок: %d\n", g_failures);
    return EXIT_FAILURE;
}
