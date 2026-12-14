#include "mutable_string.h"

#include <algorithm>
#include <limits>
#include <ostream>
#include <stdexcept>

namespace {

constexpr std::size_t kMaxLength = std::numeric_limits<std::size_t>::max() - 2;

std::size_t rawLength(const char* p)
{
    std::size_t n = 0;
    while (p[n] != '\0') {
        ++n;
    }
    return n;
}

} // namespace

String::String()
    : data_(new char[1]), length_(0), capacity_(0)
{
    data_[0] = '\0';
}

String::String(const char* literal)
    : data_(nullptr), length_(0), capacity_(0)
{
    if (literal == nullptr) {
        throw std::invalid_argument("String: нулевой указатель вместо литерала");
    }
    const std::size_t len = rawLength(literal);
    data_ = new char[len + 1];
    std::copy(literal, literal + len, data_);
    data_[len] = '\0';
    length_ = len;
    capacity_ = len;
}

String::String(const String& other, std::size_t pos, std::size_t len)
    : data_(nullptr), length_(0), capacity_(0)
{
    if (pos > other.length_ || len > other.length_ - pos) {
        throw std::out_of_range("String: часть строки выходит за границу");
    }
    data_ = new char[len + 1];
    std::copy(other.data_ + pos, other.data_ + pos + len, data_);
    data_[len] = '\0';
    length_ = len;
    capacity_ = len;
}

String::~String()
{
    delete[] data_;
}

String::String(const String& other)
    : data_(new char[other.length_ + 1]), length_(other.length_), capacity_(other.length_)
{
    std::copy(other.data_, other.data_ + other.length_ + 1, data_); // вместе с '\0'
}

String& String::operator=(const String& other)
{
    // copy-and-swap: безопасно при самоприсваивании и при исключении (старое значение цело)
    if (this != &other) {
        String copy(other);
        swap(copy);
    }
    return *this;
}

void String::swap(String& other)
{
    std::swap(data_, other.data_);
    std::swap(length_, other.length_);
    std::swap(capacity_, other.capacity_);
}

void String::ensureCapacity(std::size_t minCapacity)
{
    if (minCapacity <= capacity_) {
        return;
    }
    if (minCapacity > kMaxLength) {
        throw std::length_error("String: слишком длинная строка");
    }
    std::size_t newCapacity = capacity_ > 15 ? capacity_ : 15;
    while (newCapacity < minCapacity) {
        if (newCapacity > kMaxLength / 2) {
            newCapacity = minCapacity;
            break;
        }
        newCapacity *= 2;
    }
    char* newData = new char[newCapacity + 1];
    std::copy(data_, data_ + length_ + 1, newData);
    delete[] data_;
    data_ = newData;
    capacity_ = newCapacity;
}

char& String::operator[](std::size_t index)
{
    if (index >= length_) {
        throw std::out_of_range("String: индекс за границей");
    }
    return data_[index];
}

const char& String::operator[](std::size_t index) const
{
    if (index >= length_) {
        throw std::out_of_range("String: индекс за границей");
    }
    return data_[index];
}

String& String::operator+=(const String& rhs)
{
    // Длина правого операнда запоминается до роста буфера. При s += s после
    // перевыделения rhs.data_ - это уже новый буфер этого же объекта, так что
    // читаем его только после ensureCapacity.
    const std::size_t addLen = rhs.length_;
    if (addLen == 0) {
        return *this;
    }
    if (addLen > kMaxLength - length_) {
        throw std::length_error("String: слишком длинная строка");
    }
    ensureCapacity(length_ + addLen);
    std::copy(rhs.data_, rhs.data_ + addLen, data_ + length_);
    length_ += addLen;
    data_[length_] = '\0';
    return *this;
}

String String::substr(std::size_t pos, std::size_t len) const
{
    return String(*this, pos, len);
}

std::size_t String::find(const String& pattern, std::size_t from) const
{
    const std::size_t plen = pattern.length_;
    if (from > length_) {
        return npos;
    }
    if (plen == 0) {
        return from;
    }
    if (plen > length_ - from) {
        return npos;
    }
    for (std::size_t i = from; i + plen <= length_; ++i) {
        std::size_t j = 0;
        while (j < plen && data_[i + j] == pattern.data_[j]) {
            ++j;
        }
        if (j == plen) {
            return i;
        }
    }
    return npos;
}

int String::compare(const String& other) const
{
    const std::size_t n = std::min(length_, other.length_);
    for (std::size_t i = 0; i < n; ++i) {
        const unsigned char a = static_cast<unsigned char>(data_[i]);
        const unsigned char b = static_cast<unsigned char>(other.data_[i]);
        if (a != b) {
            return a < b ? -1 : 1;
        }
    }
    if (length_ == other.length_) {
        return 0;
    }
    return length_ < other.length_ ? -1 : 1;
}

String operator+(const String& lhs, const String& rhs)
{
    String result(lhs); // копия левого операнда: сам lhs не меняется
    result += rhs;      // логика сложения написана один раз - в operator+=
    return result;
}

bool operator==(const String& a, const String& b) { return a.compare(b) == 0; }
bool operator!=(const String& a, const String& b) { return a.compare(b) != 0; }
bool operator<(const String& a, const String& b) { return a.compare(b) < 0; }
bool operator>(const String& a, const String& b) { return a.compare(b) > 0; }
bool operator<=(const String& a, const String& b) { return a.compare(b) <= 0; }
bool operator>=(const String& a, const String& b) { return a.compare(b) >= 0; }

std::ostream& operator<<(std::ostream& os, const String& s)
{
    return os.write(s.c_str(), static_cast<std::streamsize>(s.length()));
}
