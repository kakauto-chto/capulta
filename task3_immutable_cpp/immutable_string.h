#ifndef IMMUTABLE_STRING_H
#define IMMUTABLE_STRING_H

#include <cstddef>
#include <iosfwd>
#include <optional>

/*
 * Задача 3. Неизменяемая строка на C++17.
 *
 * Строка - тройка (буфер, смещение, длина):
 *   - буфер общий и подсчитывает ссылки вручную (std::shared_ptr не используется);
 *   - копирование строки увеличивает счётчик и не копирует символы;
 *   - подстрока ссылается на тот же буфер с другим смещением и длиной;
 *   - завершающего '\0' нет: длина хранится явно.
 *
 * Изменить строку нельзя: все публичные методы константны, наружу не отдаётся
 * ничего, через что можно записать в буфер (только const char*).
 *
 * Счётчик ссылок обычный (не атомарный): класс рассчитан на один поток.
 */

namespace detail {
struct Buffer; // общий буфер: символы + счётчик ссылок (определён в .cpp)
}

class StringList;

class ImmutableString {
public:
    ImmutableString();                          // пустая строка (буфера нет)
    explicit ImmutableString(const char* literal); // содержимое копируется в новый буфер

    ImmutableString(const ImmutableString& other);            // счётчик +1, символы не копируются
    ImmutableString(ImmutableString&& other) noexcept;        // отбирает ссылку, источник становится пустым
    ImmutableString& operator=(const ImmutableString& other);
    ImmutableString& operator=(ImmutableString&& other) noexcept;
    ~ImmutableString();                         // счётчик -1, при нуле буфер освобождается

    // --- Операции, возвращающие новые строки ---
    ImmutableString concat(const ImmutableString& other) const;        // новая строка
    ImmutableString substr(std::size_t pos, std::size_t len) const;    // без копирования; std::out_of_range
    StringList split(char delimiter) const;                            // куски делят один буфер

    // --- Запросы ---
    std::optional<std::size_t> find(const ImmutableString& pattern) const; // позиция или nullopt
    std::optional<std::size_t> find(const char* pattern) const;
    std::optional<char> charAt(std::size_t index) const;                   // символ или nullopt
    std::size_t length() const { return length_; }
    bool empty() const { return length_ == 0; }
    bool equals(const ImmutableString& other) const;

    // --- Доступ к содержимому ---
    const char* data() const;                           // НЕ оканчивается нулём, длина - length()
    std::size_t copyTo(char* out, std::size_t outSize) const; // копия в виде C-строки с '\0'
    ImmutableString detach() const;                     // копия в собственный буфер (отпускает общий)

    // --- Диагностика (для демо и замеров) ---
    std::size_t useCount() const;        // число строк, ссылающихся на этот буфер (0 у пустой)
    std::size_t bufferSize() const;      // размер удерживаемого буфера (0 у пустой)
    bool sharesBufferWith(const ImmutableString& other) const;
    static std::size_t allocationCount(); // сколько буферов с символами создано за всё время
    static std::size_t liveBuffers();     // сколько из них ещё не освобождено

private:
    detail::Buffer* buf_;
    std::size_t offset_;
    std::size_t length_;

    ImmutableString(detail::Buffer* buf, std::size_t offset, std::size_t length); // берёт новую ссылку
    void acquire() const;
    void release();
};

bool operator==(const ImmutableString& a, const ImmutableString& b);
bool operator!=(const ImmutableString& a, const ImmutableString& b);
std::ostream& operator<<(std::ostream& os, const ImmutableString& s);

/*
 * Результат разбиения: собственный неизменяемый список строк на сырой памяти
 * (стандартные контейнеры внутри реализации запрещены условием).
 */
class StringList {
public:
    StringList();
    StringList(const StringList& other);
    StringList(StringList&& other) noexcept;
    StringList& operator=(const StringList& other);
    StringList& operator=(StringList&& other) noexcept;
    ~StringList();

    std::size_t size() const { return size_; }
    const ImmutableString& operator[](std::size_t index) const; // std::out_of_range
    const ImmutableString* begin() const { return items_; }
    const ImmutableString* end() const { return items_ + size_; }

private:
    friend class ImmutableString;
    ImmutableString* items_;
    std::size_t size_;

    explicit StringList(std::size_t capacity); // сырая память под capacity строк; заполняет ImmutableString::split
    void destroyAll();
};

#endif // IMMUTABLE_STRING_H
