#include <cstddef>
#include <iostream>
#include <stdexcept>

#include "mystring.h"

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

// Строку можно передавать в функции и возвращать из них.
String shout(String s)
{
    s += "!";
    return s;
}

String makeGreeting(const String& name)
{
    return String("Hello, ") + name + "!";
}

void demoConstructors()
{
    std::cout << "== Конструкторы ==\n";
    String empty;
    String lit("hello");
    String part(lit, 1, 3);

    std::cout << "  пустая: \"" << empty << "\", литерал: \"" << lit << "\", часть: \"" << part << "\"\n";
    CHECK(empty.empty() && empty.length() == 0);
    CHECK(lit.length() == 5 && !lit.empty());
    CHECK(part == "ell");
    CHECK(String(lit, 0, 0).empty());
    CHECK(String(lit, 5, 0).empty());
    CHECK_THROWS(String(lit, 6, 0), std::out_of_range);
    CHECK_THROWS(String(lit, 2, 4), std::out_of_range);
    CHECK_THROWS(String(static_cast<const char*>(nullptr)), std::invalid_argument);
}

void demoConcatenation()
{
    std::cout << "== Сложение ==\n";
    String a("one"), b("two"), c("three");

    String chain = a + b + c;
    std::cout << "  a + b + c = \"" << chain << "\"\n";
    CHECK(chain == "onetwothree");
    CHECK(a == "one" && b == "two" && c == "three");

    String four = a + String(", ") + b + String(", ") + c;
    CHECK(four == "one, two, three");

    String x("x");
    String& ref = (x += "y");
    CHECK(&ref == &x);
    CHECK(x == "xy");
    (x += "1") += "2";
    CHECK(x == "xy12");

    String lhsLiteral = "<" + a;
    CHECK(lhsLiteral == "<one");

    String e;
    CHECK(e + e == "");
    CHECK((e + a) == "one" && (a + e) == "one");

    String s("ab");
    s += s;
    CHECK(s == "abab");
    for (int i = 0; i < 6; ++i) {
        s += s;
    }
    CHECK(s.length() == 4u << 6);
    bool pattern = true;
    for (std::size_t i = 0; i < s.length(); ++i) {
        if (s[i] != (i % 2 == 0 ? 'a' : 'b')) {
            pattern = false;
        }
    }
    CHECK(pattern);
    CHECK(s.c_str()[s.length()] == '\0');

    String self("q");
    CHECK(self + self == "qq");
    String empty;
    empty += empty;
    CHECK(empty.empty());
}

void demoCopyIndependence()
{
    std::cout << "== Независимость копии ==\n";
    String original("original");
    String copy(original);
    String assigned;
    assigned = original;

    copy[0] = 'O';
    assigned += "!!!";
    std::cout << "  original=\"" << original << "\" copy=\"" << copy << "\" assigned=\"" << assigned << "\"\n";
    CHECK(original == "original");
    CHECK(copy == "Original");
    CHECK(assigned == "original!!!");
    CHECK(original.c_str() != copy.c_str());

    assigned = assigned;
    CHECK(assigned == "original!!!");

    String chainA, chainB;
    chainA = chainB = original;
    CHECK(chainA == "original" && chainB == "original");

    String greeting = makeGreeting("world");
    CHECK(greeting == "Hello, world!");
    String loud = shout(original);
    CHECK(loud == "original!" && original == "original");
}

void demoIndexing()
{
    std::cout << "== Индексирование ==\n";
    String s("cat");
    s[0] = 'b';
    CHECK(s == "bat");

    const String cs("dog");
    CHECK(cs[1] == 'o');

    CHECK_THROWS(s[3], std::out_of_range);
    CHECK_THROWS(cs[100], std::out_of_range);
    String e;
    CHECK_THROWS(e[0], std::out_of_range);
}

void demoSubstrAndFind()
{
    std::cout << "== Подстрока и поиск ==\n";
    String s("abracadabra");

    CHECK(s.substr(4, 3) == "cad");
    CHECK(s.substr(0, 0).empty());
    CHECK(s.substr(11, 0).empty());
    CHECK(s.substr(0, 11) == s);
    CHECK_THROWS(s.substr(12, 0), std::out_of_range);
    CHECK_THROWS(s.substr(5, 7), std::out_of_range);

    CHECK(s.find("abra") == 0);
    CHECK(s.find("abra", 1) == 7);
    CHECK(s.find("cad") == 4);
    CHECK(s.find("xyz") == String::npos);
    CHECK(s.find("abracadabrax") == String::npos);
    CHECK(s.find("") == 0);
    CHECK(s.find("a", 100) == String::npos);

    String e;
    CHECK(e.find("a") == String::npos);
    CHECK(e.find("") == 0);
}

void demoComparison()
{
    std::cout << "== Сравнение ==\n";
    String a("apple"), b("banana"), a2("apple"), pre("app"), e;

    CHECK(a == a2 && !(a != a2));
    CHECK(a != b);
    CHECK(a < b && !(b < a));
    CHECK(b > a);
    CHECK(a <= a2 && a >= a2);
    CHECK(pre < a);
    CHECK(e < a);
    CHECK(!(e < e) && e == e);

    const String samples[] = {String(), String("a"), String("ab"), String("b"), String("apple"), String("app")};
    bool consistent = true;
    for (const String& x : samples) {
        for (const String& y : samples) {
            const int ways = (x < y) + (x == y) + (x > y);
            if (ways != 1) consistent = false;
            if ((x <= y) != (x < y || x == y)) consistent = false;
            if ((x >= y) != (x > y || x == y)) consistent = false;
            if ((x != y) != !(x == y)) consistent = false;
            if ((x < y) != (y > x)) consistent = false;
        }
    }
    CHECK(consistent);
}

} // namespace

int main()
{
    demoConstructors();
    demoConcatenation();
    demoCopyIndependence();
    demoIndexing();
    demoSubstrAndFind();
    demoComparison();

    if (g_failures == 0) {
        std::cout << "\nВсе проверки пройдены.\n";
        return 0;
    }
    std::cout << "\nПровалено проверок: " << g_failures << "\n";
    return 1;
}
