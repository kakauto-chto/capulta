#ifndef MYSTRING_H
#define MYSTRING_H

#include <cstddef>
#include <iosfwd>


class String {
public:
    static constexpr std::size_t npos = static_cast<std::size_t>(-1);

    String();                                              // пустая строка
    String(const char* literal);                           // из литерала (неявный: "abc" + s)
    String(const String& other, std::size_t pos, std::size_t len); // из части другой строки

    ~String();
    String(const String& other);
    String& operator=(const String& other);

    std::size_t length() const { return length_; }
    bool empty() const { return length_ == 0; }
    const char* c_str() const { return data_; }

    char& operator[](std::size_t index);
    const char& operator[](std::size_t index) const;

    String& operator+=(const String& rhs); // изменяет объект, возвращает ссылку на себя

    String substr(std::size_t pos, std::size_t len) const;      // новая строка, std::out_of_range
    std::size_t find(const String& pattern, std::size_t from = 0) const; // позиция или npos

    int compare(const String& other) const;

private:
    char* data_;
    std::size_t length_;
    std::size_t capacity_;

    void ensureCapacity(std::size_t minCapacity); // растит буфер, содержимое сохраняется
    void swap(String& other);
};

String operator+(const String& lhs, const String& rhs);

bool operator==(const String& a, const String& b);
bool operator!=(const String& a, const String& b);
bool operator<(const String& a, const String& b);
bool operator>(const String& a, const String& b);
bool operator<=(const String& a, const String& b);
bool operator>=(const String& a, const String& b);

std::ostream& operator<<(std::ostream& os, const String& s);

#endif // MYSTRING_H
