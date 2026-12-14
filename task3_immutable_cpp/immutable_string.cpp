#include "immutable_string.h"

#include <algorithm>
#include <limits>
#include <new>
#include <ostream>
#include <stdexcept>
#include <utility>

namespace detail {

// Общий буфер с ручным подсчётом ссылок.
struct Buffer {
    char* data;
    std::size_t size;
    std::size_t refs;
};

} // namespace detail

namespace {

std::size_t g_allocations = 0; // сколько буферов с символами создано
std::size_t g_live = 0;        // сколько из них ещё живы

std::size_t rawLength(const char* p)
{
    std::size_t n = 0;
    while (p[n] != '\0') {
        ++n;
    }
    return n;
}

// Создаёт буфер из size символов (содержимое заполняет вызывающий), счётчик = 1.
detail::Buffer* makeBuffer(std::size_t size)
{
    char* chars = new char[size];
    detail::Buffer* buf = nullptr;
    try {
        buf = new detail::Buffer{chars, size, 1};
    } catch (...) {
        delete[] chars;
        throw;
    }
    ++g_allocations;
    ++g_live;
    return buf;
}

// Прямой поиск; вхождение в самом конце учтено условием i + plen <= hn.
std::optional<std::size_t> findIn(const char* hay, std::size_t hn, const char* pat, std::size_t pn)
{
    if (pn == 0) {
        return std::size_t{0};
    }
    if (pn > hn) {
        return std::nullopt;
    }
    for (std::size_t i = 0; i + pn <= hn; ++i) {
        std::size_t j = 0;
        while (j < pn && hay[i + j] == pat[j]) {
            ++j;
        }
        if (j == pn) {
            return i;
        }
    }
    return std::nullopt;
}

} // namespace

// ---------------------------------------------------------------- ImmutableString

ImmutableString::ImmutableString()
    : buf_(nullptr), offset_(0), length_(0)
{
}

ImmutableString::ImmutableString(const char* literal)
    : buf_(nullptr), offset_(0), length_(0)
{
    if (literal == nullptr) {
        throw std::invalid_argument("ImmutableString: нулевой указатель вместо литерала");
    }
    const std::size_t len = rawLength(literal);
    if (len == 0) {
        return; // пустая строка не держит буфер
    }
    buf_ = makeBuffer(len);
    std::copy(literal, literal + len, buf_->data);
    length_ = len;
}

ImmutableString::ImmutableString(detail::Buffer* buf, std::size_t offset, std::size_t length)
    : buf_(buf), offset_(offset), length_(length)
{
    acquire();
}

ImmutableString::ImmutableString(const ImmutableString& other)
    : buf_(other.buf_), offset_(other.offset_), length_(other.length_)
{
    acquire(); // копия объекта строки тоже ссылка на буфер: счётчик +1
}

ImmutableString::ImmutableString(ImmutableString&& other) noexcept
    : buf_(other.buf_), offset_(other.offset_), length_(other.length_)
{
    other.buf_ = nullptr;
    other.offset_ = 0;
    other.length_ = 0;
}

ImmutableString& ImmutableString::operator=(const ImmutableString& other)
{
    if (this != &other) {
        // Сначала берём ссылку на новый буфер, потом отпускаем старый:
        // так присваивание строки, делящей буфер с other, не освободит его раньше времени.
        ImmutableString copy(other);
        *this = std::move(copy);
    }
    return *this;
}

ImmutableString& ImmutableString::operator=(ImmutableString&& other) noexcept
{
    if (this != &other) {
        release();
        buf_ = other.buf_;
        offset_ = other.offset_;
        length_ = other.length_;
        other.buf_ = nullptr;
        other.offset_ = 0;
        other.length_ = 0;
    }
    return *this;
}

ImmutableString::~ImmutableString()
{
    release();
}

void ImmutableString::acquire() const
{
    if (buf_ != nullptr) {
        ++buf_->refs;
    }
}

void ImmutableString::release()
{
    if (buf_ != nullptr) {
        if (--buf_->refs == 0) {
            delete[] buf_->data;
            delete buf_;
            --g_live;
        }
        buf_ = nullptr;
        offset_ = 0;
        length_ = 0;
    }
}

ImmutableString ImmutableString::concat(const ImmutableString& other) const
{
    // Неизменяемость позволяет не копировать, если одна из сторон пуста.
    if (other.length_ == 0) {
        return *this;
    }
    if (length_ == 0) {
        return other;
    }
    if (other.length_ > std::numeric_limits<std::size_t>::max() - length_) {
        throw std::length_error("ImmutableString: слишком длинная строка");
    }
    const std::size_t total = length_ + other.length_;
    detail::Buffer* fresh = makeBuffer(total);
    std::copy(buf_->data + offset_, buf_->data + offset_ + length_, fresh->data);
    std::copy(other.buf_->data + other.offset_, other.buf_->data + other.offset_ + other.length_,
              fresh->data + length_);
    ImmutableString result(fresh, 0, total); // конструктор берёт свою ссылку
    --fresh->refs;                           // снимаем начальную ссылку makeBuffer
    return result;
}

ImmutableString ImmutableString::substr(std::size_t pos, std::size_t len) const
{
    if (pos > length_ || len > length_ - pos) {
        throw std::out_of_range("ImmutableString: подстрока выходит за границу");
    }
    if (len == 0) {
        return ImmutableString(); // пустая подстрока не удерживает общий буфер
    }
    return ImmutableString(buf_, offset_ + pos, len); // без копирования символов
}

StringList ImmutableString::split(char delimiter) const
{
    // Правило: между соседними разделителями получается кусок, в том числе пустой;
    // "a,,b" -> {"a", "", "b"}, "" -> {""}, "a," -> {"a", ""}.
    const char* chars = data();
    std::size_t pieces = 1;
    for (std::size_t i = 0; i < length_; ++i) {
        if (chars[i] == delimiter) {
            ++pieces;
        }
    }

    StringList list(pieces); // сырая память под pieces строк, элементов пока нет
    std::size_t start = 0;
    for (std::size_t i = 0; i <= length_; ++i) {
        if (i == length_ || chars[i] == delimiter) {
            ImmutableString* slot = list.items_ + list.size_;
            if (i == start) {
                new (slot) ImmutableString();                                   // пустой кусок
            } else {
                new (slot) ImmutableString(buf_, offset_ + start, i - start);   // кусок - ссылка на общий буфер
            }
            ++list.size_;
            start = i + 1;
        }
    }
    return list;
}

std::optional<std::size_t> ImmutableString::find(const ImmutableString& pattern) const
{
    return findIn(data(), length_, pattern.data(), pattern.length_);
}

std::optional<std::size_t> ImmutableString::find(const char* pattern) const
{
    if (pattern == nullptr) {
        throw std::invalid_argument("ImmutableString: нулевой образец");
    }
    return findIn(data(), length_, pattern, rawLength(pattern));
}

std::optional<char> ImmutableString::charAt(std::size_t index) const
{
    if (index >= length_) {
        return std::nullopt;
    }
    return data()[index];
}

bool ImmutableString::equals(const ImmutableString& other) const
{
    if (length_ != other.length_) {
        return false;
    }
    const char* a = data();
    const char* b = other.data();
    for (std::size_t i = 0; i < length_; ++i) {
        if (a[i] != b[i]) {
            return false;
        }
    }
    return true;
}

const char* ImmutableString::data() const
{
    return buf_ == nullptr ? "" : buf_->data + offset_;
}

std::size_t ImmutableString::copyTo(char* out, std::size_t outSize) const
{
    if (out == nullptr || outSize == 0) {
        return 0;
    }
    const std::size_t n = std::min(length_, outSize - 1);
    std::copy(data(), data() + n, out);
    out[n] = '\0';
    return n;
}

ImmutableString ImmutableString::detach() const
{
    if (length_ == 0) {
        return ImmutableString();
    }
    detail::Buffer* fresh = makeBuffer(length_);
    std::copy(data(), data() + length_, fresh->data);
    ImmutableString result(fresh, 0, length_);
    --fresh->refs;
    return result;
}

std::size_t ImmutableString::useCount() const
{
    return buf_ == nullptr ? 0 : buf_->refs;
}

std::size_t ImmutableString::bufferSize() const
{
    return buf_ == nullptr ? 0 : buf_->size;
}

bool ImmutableString::sharesBufferWith(const ImmutableString& other) const
{
    return buf_ != nullptr && buf_ == other.buf_;
}

std::size_t ImmutableString::allocationCount()
{
    return g_allocations;
}

std::size_t ImmutableString::liveBuffers()
{
    return g_live;
}

bool operator==(const ImmutableString& a, const ImmutableString& b) { return a.equals(b); }
bool operator!=(const ImmutableString& a, const ImmutableString& b) { return !a.equals(b); }

std::ostream& operator<<(std::ostream& os, const ImmutableString& s)
{
    return os.write(s.data(), static_cast<std::streamsize>(s.length()));
}

// ---------------------------------------------------------------- StringList

StringList::StringList()
    : items_(nullptr), size_(0)
{
}

// Выделяет сырую память под capacity строк; сами строки создаются позже (placement new).
StringList::StringList(std::size_t capacity)
    : items_(capacity == 0 ? nullptr
                           : static_cast<ImmutableString*>(::operator new(capacity * sizeof(ImmutableString)))),
      size_(0)
{
}

StringList::StringList(const StringList& other)
    : items_(other.size_ == 0 ? nullptr
                              : static_cast<ImmutableString*>(::operator new(other.size_ * sizeof(ImmutableString)))),
      size_(0)
{
    // элементы - ссылки на те же буферы: символы не копируются
    for (; size_ < other.size_; ++size_) {
        new (items_ + size_) ImmutableString(other.items_[size_]);
    }
}

StringList::StringList(StringList&& other) noexcept
    : items_(other.items_), size_(other.size_)
{
    other.items_ = nullptr;
    other.size_ = 0;
}

StringList& StringList::operator=(const StringList& other)
{
    if (this != &other) {
        StringList copy(other);
        *this = std::move(copy);
    }
    return *this;
}

StringList& StringList::operator=(StringList&& other) noexcept
{
    if (this != &other) {
        destroyAll();
        items_ = other.items_;
        size_ = other.size_;
        other.items_ = nullptr;
        other.size_ = 0;
    }
    return *this;
}

StringList::~StringList()
{
    destroyAll();
}

void StringList::destroyAll()
{
    for (std::size_t i = 0; i < size_; ++i) {
        items_[i].~ImmutableString();
    }
    ::operator delete(items_);
    items_ = nullptr;
    size_ = 0;
}

const ImmutableString& StringList::operator[](std::size_t index) const
{
    if (index >= size_) {
        throw std::out_of_range("StringList: индекс за границей");
    }
    return items_[index];
}
