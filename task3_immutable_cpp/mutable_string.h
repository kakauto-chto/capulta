#ifndef MUTABLE_STRING_H
#define MUTABLE_STRING_H

#include <cstddef>
#include <iosfwd>

/*
 * Изменяемая строка из задачи 2 - база для сравнения в замере задачи 3.
 *
 * Класс владеет буфером (data_), хранит длину и ёмкость. Буфер всегда имеет
 * размер capacity_ + 1 и оканчивается '\0'. Стандартные контейнеры и умные
 * указатели не используются.
 *
 * Правило трёх: деструктор, копирующий конструктор, копирующее присваивание.
 */
class String {
public:
    static constexpr std::size_t npos = static_cast<std::size_t>(-1);

    // --- Конструкторы ---
    String();                                              // пустая строка
    String(const char* literal);                           // из литерала (неявный: "abc" + s)
    String(const String& other, std::size_t pos, std::size_t len); // из части другой строки

    // --- Правило трёх ---
    ~String();
    String(const String& other);
    String& operator=(const String& other);

    // --- Наблюдатели ---
    std::size_t length() const { return length_; }
    bool empty() const { return length_ == 0; }
    const char* c_str() const { return data_; }

    // --- Доступ к символу (с проверкой границ, std::out_of_range) ---
    char& operator[](std::size_t index);
    const char& operator[](std::size_t index) const;

    // --- Сложение ---
    String& operator+=(const String& rhs); // изменяет объект, возвращает ссылку на себя

    // --- Подстрока и поиск ---
    String substr(std::size_t pos, std::size_t len) const;      // новая строка, std::out_of_range
    std::size_t find(const String& pattern, std::size_t from = 0) const; // позиция или npos

    // --- Единая функция сравнения: <0, 0, >0 ---
    int compare(const String& other) const;

private:
    char* data_;
    std::size_t length_;
    std::size_t capacity_;

    void ensureCapacity(std::size_t minCapacity); // растит буфер, содержимое сохраняется
    void swap(String& other);
};

// Сложение возвращает новый объект; левый операнд не меняется.
String operator+(const String& lhs, const String& rhs);

// Все операторы сравнения выражены через String::compare - одно место, где живёт порядок.
bool operator==(const String& a, const String& b);
bool operator!=(const String& a, const String& b);
bool operator<(const String& a, const String& b);
bool operator>(const String& a, const String& b);
bool operator<=(const String& a, const String& b);
bool operator>=(const String& a, const String& b);

std::ostream& operator<<(std::ostream& os, const String& s);

#endif // MUTABLE_STRING_H
