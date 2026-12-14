#include <algorithm>
#include <chrono>
#include <cstddef>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

#include "immutable_string.h"
#include "mutable_string.h" // изменяемая строка из задачи 2 - только для замера

namespace {

int g_failures = 0;

#define CHECK(cond)                                                              \
    do {                                                                         \
        if (cond) {                                                              \
            std::cout << "  [ok]   " #cond "\n";                                 \
        } else {                                                                 \
            std::cout << "  [FAIL] " #cond " (строка " << __LINE__ << ")\n";     \
            ++g_failures;                                                        \
        }                                                                        \
    } while (false)

#define CHECK_THROWS(expr, ExceptionType)                                        \
    do {                                                                         \
        bool thrown = false;                                                     \
        try {                                                                    \
            expr;                                                                \
        } catch (const ExceptionType&) {                                         \
            thrown = true;                                                       \
        }                                                                        \
        if (thrown) {                                                            \
            std::cout << "  [ok]   " #expr " -> " #ExceptionType "\n";           \
        } else {                                                                 \
            std::cout << "  [FAIL] " #expr " не бросил " #ExceptionType "\n";    \
            ++g_failures;                                                        \
        }                                                                        \
    } while (false)

// Через публичный интерфейс записать в строку нельзя: наружу выдаётся только const char*.
static_assert(std::is_same_v<decltype(std::declval<const ImmutableString&>().data()), const char*>,
              "data() обязан возвращать указатель на константные данные");

// Сравнение с литералом без создания ImmutableString (не трогает счётчик выделений).
bool isText(const ImmutableString& s, const char* text)
{
    return std::string(s.data(), s.length()) == text;
}

// Детерминированный текст из слов длиной 1..9 букв, разделённых пробелом.
std::string makeText(std::size_t bytes)
{
    std::string text;
    text.reserve(bytes + 16);
    unsigned long long state = 12345;
    while (text.size() < bytes) {
        state = state * 6364136223846793005ULL + 1442695040888963407ULL;
        const std::size_t wordLen = 1 + static_cast<std::size_t>((state >> 33) % 9);
        for (std::size_t i = 0; i < wordLen; ++i) {
            state = state * 6364136223846793005ULL + 1442695040888963407ULL;
            text.push_back(static_cast<char>('a' + (state >> 33) % 26));
        }
        text.push_back(' ');
    }
    text.resize(bytes);
    return text;
}

// База для сравнения: разбиение изменяемой строкой из задачи 2 (каждый кусок - своя копия).
std::vector<String> splitMutable(const String& text, char delimiter)
{
    const char pattern[2] = {delimiter, '\0'};
    const String delim(pattern);

    std::size_t pieces = 1;
    for (const char* p = text.c_str(); *p != '\0'; ++p) {
        if (*p == delimiter) {
            ++pieces;
        }
    }
    std::vector<String> parts;
    parts.reserve(pieces); // без перевыделений вектора: меряем именно копирование кусков

    std::size_t start = 0;
    for (;;) {
        const std::size_t p = text.find(delim, start);
        const std::size_t end = (p == String::npos) ? text.length() : p;
        parts.emplace_back(text, start, end - start);
        if (p == String::npos) {
            break;
        }
        start = p + 1;
    }
    return parts;
}

void demoCreateAndCopy()
{
    std::cout << "== Создание и копирование ==\n";
    const std::size_t allocsBefore = ImmutableString::allocationCount();

    ImmutableString a("hello world");
    CHECK(a.length() == 11);
    CHECK(ImmutableString::allocationCount() == allocsBefore + 1);
    CHECK(a.useCount() == 1);

    ImmutableString b = a;           // копирование: счётчик +1, символов не копируем
    ImmutableString c(b);
    CHECK(ImmutableString::allocationCount() == allocsBefore + 1);
    CHECK(a.useCount() == 3);
    CHECK(a.sharesBufferWith(b) && b.sharesBufferWith(c));
    CHECK(a.data() == b.data());     // один и тот же адрес данных

    {
        ImmutableString d = a;
        CHECK(a.useCount() == 4);
    }                                 // d умер -> счётчик вернулся
    CHECK(a.useCount() == 3);

    ImmutableString moved = std::move(c); // перемещение не меняет счётчик
    CHECK(a.useCount() == 3);
    CHECK(c.empty() && c.useCount() == 0);

    b = ImmutableString("other");    // b отпустила общий буфер
    CHECK(a.useCount() == 2);
    CHECK(isText(b, "other"));

    const ImmutableString& selfRef = a;
    a = selfRef;                     // самоприсваивание безопасно
    CHECK(a.length() == 11 && a.useCount() == 2);

    ImmutableString e;               // пустая строка не держит буфер
    ImmutableString e2("");
    CHECK(e.empty() && e2.empty() && e.useCount() == 0);
    CHECK_THROWS(ImmutableString(static_cast<const char*>(nullptr)), std::invalid_argument);
}

void demoSubstr()
{
    std::cout << "== Подстрока без копирования ==\n";
    ImmutableString s("Hello, immutable world");
    const std::size_t allocs = ImmutableString::allocationCount();

    ImmutableString sub = s.substr(7, 9);
    CHECK(ImmutableString::allocationCount() == allocs); // новых буферов нет
    CHECK(isText(sub, "immutable"));
    CHECK(sub.sharesBufferWith(s));
    CHECK(sub.data() == s.data() + 7);                    // указывает внутрь общего буфера
    CHECK(s.useCount() == 2);

    ImmutableString subOfSub = sub.substr(2, 4);          // подстрока подстроки
    CHECK(isText(subOfSub, "muta"));
    CHECK(subOfSub.sharesBufferWith(s) && s.useCount() == 3);
    CHECK(ImmutableString::allocationCount() == allocs);

    ImmutableString whole = s.substr(0, s.length());
    CHECK(whole.equals(s));

    ImmutableString zero = s.substr(3, 0);                // нулевая длина: ничего не удерживает
    CHECK(zero.empty() && zero.useCount() == 0);
    CHECK(s.substr(s.length(), 0).empty());

    CHECK_THROWS(s.substr(s.length() + 1, 0), std::out_of_range);
    CHECK_THROWS(s.substr(5, s.length()), std::out_of_range);
    CHECK_THROWS(s.substr(1, static_cast<std::size_t>(-1)), std::out_of_range);

    ImmutableString e;
    CHECK(e.substr(0, 0).empty());
    CHECK_THROWS(e.substr(0, 1), std::out_of_range);

    CHECK(isText(s, "Hello, immutable world")); // исходная строка не изменилась
}

void demoConcat()
{
    std::cout << "== Конкатенация ==\n";
    ImmutableString a("foo"), b("bar"), e;

    ImmutableString ab = a.concat(b);
    CHECK(isText(ab, "foobar"));
    CHECK(isText(a, "foo") && isText(b, "bar")); // операнды целы
    CHECK(!ab.sharesBufferWith(a));

    ImmutableString aa = a.concat(a);                      // «с самой собой» безопасна по построению
    CHECK(isText(aa, "foofoo"));

    const std::size_t allocs = ImmutableString::allocationCount();
    ImmutableString same = a.concat(e);                    // пустая сторона: копировать нечего
    ImmutableString same2 = e.concat(a);
    CHECK(ImmutableString::allocationCount() == allocs);
    CHECK(same.sharesBufferWith(a) && same2.sharesBufferWith(a));
    CHECK(e.concat(e).empty());

    ImmutableString piece = ab.substr(2, 3);               // «oba» - срез общего буфера
    ImmutableString joined = piece.concat(piece);          // конкатенация срезов
    CHECK(isText(joined, "obaoba"));
}

void demoFindAndCharAt()
{
    std::cout << "== Поиск и символ по индексу ==\n";
    ImmutableString s("abracadabra");

    CHECK(s.find("abra") == std::optional<std::size_t>(0));
    CHECK(s.find("cad") == std::optional<std::size_t>(4));
    CHECK(s.find(ImmutableString("dabra")) == std::optional<std::size_t>(6)); // вхождение в конце
    CHECK(!s.find("xyz").has_value());
    CHECK(!s.find("abracadabrax").has_value());     // образец длиннее строки
    CHECK(s.find("") == std::optional<std::size_t>(0)); // пустой образец
    CHECK_THROWS(s.find(static_cast<const char*>(nullptr)), std::invalid_argument);

    // поиск внутри подстроки не выходит за её границы
    ImmutableString sub = s.substr(0, 4); // "abra"
    CHECK(sub.find("cad") == std::nullopt);
    CHECK(sub.find("ra") == std::optional<std::size_t>(2));
    CHECK(s.substr(4, 7).find("abra") == std::optional<std::size_t>(3)); // "cadabra"

    ImmutableString e;
    CHECK(!e.find("a").has_value());
    CHECK(e.find("") == std::optional<std::size_t>(0));

    CHECK(s.charAt(0) == std::optional<char>('a'));
    CHECK(s.charAt(10) == std::optional<char>('a'));
    CHECK(!s.charAt(11).has_value());
    CHECK(!e.charAt(0).has_value());
    CHECK(sub.charAt(3) == std::optional<char>('a') && !sub.charAt(4).has_value()); // граница среза, а не буфера
}

void demoSplit()
{
    std::cout << "== Разбиение ==\n";
    ImmutableString csv("one,two,,four");
    const std::size_t allocs = ImmutableString::allocationCount();

    StringList parts = csv.split(',');
    CHECK(ImmutableString::allocationCount() == allocs); // ни одного нового буфера
    CHECK(parts.size() == 4);
    CHECK(isText(parts[0], "one"));
    CHECK(isText(parts[1], "two"));
    CHECK(parts[2].empty());
    CHECK(isText(parts[3], "four"));
    CHECK(parts[0].sharesBufferWith(csv) && parts[3].sharesBufferWith(csv));
    CHECK(csv.useCount() == 4); // сама строка + три непустых куска
    CHECK_THROWS(parts[4], std::out_of_range);

    CHECK(ImmutableString("").split(',').size() == 1);         // "" -> {""}
    CHECK(ImmutableString("abc").split(',').size() == 1);      // разделителя нет
    CHECK(ImmutableString(",").split(',').size() == 2);        // {"", ""}
    CHECK(ImmutableString("a,").split(',').size() == 2);       // {"a", ""}
    CHECK(ImmutableString(",a").split(',')[1] == ImmutableString("a"));

    // копия списка не копирует символы
    const std::size_t allocsBeforeCopy = ImmutableString::allocationCount();
    StringList copy = parts;
    CHECK(copy.size() == 4 && copy[0].sharesBufferWith(parts[0]));
    CHECK(ImmutableString::allocationCount() == allocsBeforeCopy);

    // тысяча слов - ноль копий символов
    std::string words;
    for (int i = 0; i < 1000; ++i) {
        words += "word" + std::to_string(i) + ' ';
    }
    ImmutableString text(words.c_str());
    const std::size_t before = ImmutableString::allocationCount();
    StringList list = text.split(' ');
    CHECK(list.size() == 1001);                     // 1000 слов + пустой хвост после последнего пробела
    CHECK(ImmutableString::allocationCount() == before);
    CHECK(isText(list[999], "word999"));
    std::size_t sharing = 0;
    for (const ImmutableString& w : list) {
        if (w.sharesBufferWith(text)) ++sharing;
    }
    CHECK(sharing == 1000);                         // все непустые куски делят буфер исходного текста
}

void demoLifetime()
{
    std::cout << "== Освобождение буфера ==\n";
    const std::size_t live = ImmutableString::liveBuffers();
    {
        ImmutableString text("aaa bbb ccc");
        StringList parts = text.split(' ');
        ImmutableString keep = parts[1];
        CHECK(ImmutableString::liveBuffers() == live + 1);
        text = ImmutableString();      // исходная строка отпущена, но куски держат буфер
        CHECK(ImmutableString::liveBuffers() == live + 1);
        CHECK(isText(keep, "bbb"));
        parts = StringList();          // список отпущен, остался только keep
        CHECK(ImmutableString::liveBuffers() == live + 1);
        CHECK(keep.useCount() == 1);
        CHECK(isText(keep, "bbb"));
    }                                  // keep умер -> буфер освобождён
    CHECK(ImmutableString::liveBuffers() == live);
}

void demoRetention()
{
    std::cout << "== Недостаток: короткая подстрока удерживает весь буфер ==\n";
    const std::size_t live = ImmutableString::liveBuffers();
    const std::string raw = makeText(1024 * 1024);
    ImmutableString keep;
    {
        ImmutableString text(raw.c_str());
        StringList words = text.split(' ');
        keep = words[100];
    } // text и список умерли, остался один короткий кусок
    std::cout << "  слово: \"" << keep << "\", длина " << keep.length()
              << " байт, удерживает буфер " << keep.bufferSize() << " байт\n";
    CHECK(keep.length() < 16);
    CHECK(keep.bufferSize() == 1024 * 1024);
    CHECK(ImmutableString::liveBuffers() == live + 1);

    keep = keep.detach();              // явная копия слова в собственный буфер
    std::cout << "  после detach(): буфер " << keep.bufferSize() << " байт\n";
    CHECK(keep.bufferSize() == keep.length());
    CHECK(ImmutableString::liveBuffers() == live + 1); // старый мегабайт освобождён
}

void demoCopyTo()
{
    std::cout << "== Доступ как к C-строке (с копированием) ==\n";
    ImmutableString s("Hello, world");
    ImmutableString sub = s.substr(0, 5);

    char buf[16];
    CHECK(sub.copyTo(buf, sizeof buf) == 5);
    CHECK(std::string(buf) == "Hello");                 // нуль поставлен в копии, а не в общем буфере
    CHECK(isText(s, "Hello, world"));   // исходная строка не испорчена

    char small[4];
    CHECK(s.copyTo(small, sizeof small) == 3);          // обрезается по размеру приёмника
    CHECK(std::string(small) == "Hel");
    CHECK(s.copyTo(nullptr, 10) == 0);
    CHECK(s.copyTo(buf, 0) == 0);
}

void benchmark()
{
    std::cout << "== Замер: разбиение 1 МБ текста на слова ==\n";
    using Clock = std::chrono::steady_clock;
    constexpr int kRuns = 7;

    const std::string raw = makeText(1024 * 1024);
    const ImmutableString immutableText(raw.c_str());
    const String mutableText(raw.c_str());

    double bestImmutable = 1e18, bestMutable = 1e18;
    std::size_t immutablePieces = 0, mutablePieces = 0;
    std::size_t immutableAllocs = 0;

    for (int run = 0; run < kRuns; ++run) {
        const std::size_t allocsBefore = ImmutableString::allocationCount();
        auto t0 = Clock::now();
        StringList words = immutableText.split(' ');
        auto t1 = Clock::now();
        immutableAllocs = ImmutableString::allocationCount() - allocsBefore;
        immutablePieces = words.size();
        bestImmutable = std::min(bestImmutable, std::chrono::duration<double, std::milli>(t1 - t0).count());
    }
    for (int run = 0; run < kRuns; ++run) {
        auto t0 = Clock::now();
        std::vector<String> words = splitMutable(mutableText, ' ');
        auto t1 = Clock::now();
        mutablePieces = words.size();
        bestMutable = std::min(bestMutable, std::chrono::duration<double, std::milli>(t1 - t0).count());
    }

    std::cout << std::fixed << std::setprecision(3);
    std::cout << "  неизменяемая (задача 3): " << bestImmutable << " мс, кусков " << immutablePieces
              << ", новых буферов с символами " << immutableAllocs << "\n";
    std::cout << "  изменяемая (задача 2):   " << bestMutable << " мс, кусков " << mutablePieces
              << ", выделений памяти (по одному на кусок) " << mutablePieces << "\n";
    if (bestImmutable > 0.0) {
        std::cout << "  выигрыш: в " << std::setprecision(1) << bestMutable / bestImmutable << " раз\n";
    }
    CHECK(immutablePieces == mutablePieces);
    CHECK(immutableAllocs == 0);
    CHECK(bestImmutable < bestMutable);
}

} // namespace

int main()
{
    demoCreateAndCopy();
    demoSubstr();
    demoConcat();
    demoFindAndCharAt();
    demoSplit();
    demoLifetime();
    demoRetention();
    demoCopyTo();
    benchmark();

    std::cout << "== Итог ==\n";
    CHECK(ImmutableString::liveBuffers() == 0); // все буферы освобождены

    if (g_failures == 0) {
        std::cout << "Все проверки пройдены.\n";
        return 0;
    }
    std::cout << "Провалено проверок: " << g_failures << "\n";
    return 1;
}
