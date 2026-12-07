// A very small test framework, taken from mysql-cpp-wrapper (tests/Test.hpp)
// with the names moved into the bank namespace. No third party dependency.
//
//   BANK_TEST(Suite, name) { ... }        registers a test
//   BANK_CHECK(expression)                records a failure, keeps going
//   BANK_REQUIRE(expression)              records a failure, ends the test
//   BANK_CHECK_EQUAL(a, b)                compares and prints both sides
//   BANK_CHECK_THROWS_AS(expr, Type)      expects that exact exception type
//   BANK_CHECK_THROWS(expr)               expects any exception
//   BANK_CHECK_NOTHROW(expr)              expects no exception
//   BANK_SKIP("reason")                   ends the test, reports it skipped
#ifndef BANK_TESTS_TEST_HPP
#define BANK_TESTS_TEST_HPP

#include <exception>
#include <iostream>
#include <sstream>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

namespace bank {
namespace test {

/// Thrown by BANK_REQUIRE to end the current test immediately.
struct AbortTest {};

/// Thrown by BANK_SKIP.
struct SkipTest {
    std::string reason;
    explicit SkipTest(std::string text) : reason(std::move(text)) {}
};

typedef void (*TestFunction)();

struct TestCase {
    std::string suite;
    std::string name;
    TestFunction function;
};

/// All registered tests, in registration order.
std::vector<TestCase>& registry();

struct Registrar {
    Registrar(const char* suite, const char* name, TestFunction function);
};

/// Records a failure against the test that is currently running.
void reportFailure(const char* file, int line, const std::string& text);

// --- Printing ---------------------------------------------------------------

template <typename T>
struct IsStreamable {
    template <typename U>
    static auto probe(int)
        -> decltype(std::declval<std::ostream&>() << std::declval<const U&>(), std::true_type());
    template <typename U>
    static std::false_type probe(...);
    static const bool value = decltype(probe<T>(0))::value;
};

template <typename T>
typename std::enable_if<IsStreamable<T>::value, std::string>::type describe(const T& value) {
    std::ostringstream out;
    out << value;
    return out.str();
}

template <typename T>
typename std::enable_if<!IsStreamable<T>::value, std::string>::type describe(const T&) {
    return "<value of a type that cannot be printed>";
}

inline std::string describe(bool value) { return value ? "true" : "false"; }

inline std::string describe(const std::string& value) { return "\"" + value + "\""; }

inline std::string describe(const char* value) {
    return value == NULL ? std::string("(null)") : "\"" + std::string(value) + "\"";
}

} // namespace test
} // namespace bank

#define BANK_TEST_CONCATENATE_INNER(a, b) a##b
#define BANK_TEST_CONCATENATE(a, b) BANK_TEST_CONCATENATE_INNER(a, b)

#define BANK_TEST(suite, name)                                                       \
    static void BANK_TEST_CONCATENATE(bank_test_, BANK_TEST_CONCATENATE(suite, BANK_TEST_CONCATENATE(_, name)))(); \
    static ::bank::test::Registrar                                                   \
        BANK_TEST_CONCATENATE(bank_registrar_, BANK_TEST_CONCATENATE(suite, BANK_TEST_CONCATENATE(_, name)))(     \
            #suite, #name,                                                             \
            &BANK_TEST_CONCATENATE(bank_test_, BANK_TEST_CONCATENATE(suite, BANK_TEST_CONCATENATE(_, name))));    \
    static void BANK_TEST_CONCATENATE(bank_test_, BANK_TEST_CONCATENATE(suite, BANK_TEST_CONCATENATE(_, name)))()

#define BANK_CHECK(expression)                                                       \
    do {                                                                               \
        if (!(expression)) {                                                           \
            ::bank::test::reportFailure(__FILE__, __LINE__,                          \
                                          "CHECK failed: " #expression);               \
        }                                                                              \
    } while (false)

#define BANK_REQUIRE(expression)                                                     \
    do {                                                                               \
        if (!(expression)) {                                                           \
            ::bank::test::reportFailure(__FILE__, __LINE__,                          \
                                          "REQUIRE failed: " #expression);             \
            throw ::bank::test::AbortTest();                                         \
        }                                                                              \
    } while (false)

#define BANK_CHECK_EQUAL(left, right)                                                \
    do {                                                                               \
        const auto bankLeft = (left);                                                \
        const auto bankRight = (right);                                              \
        if (!(bankLeft == bankRight)) {                                            \
            ::bank::test::reportFailure(                                             \
                __FILE__, __LINE__,                                                    \
                std::string("CHECK_EQUAL failed: " #left " == " #right "\n      left:  ") + \
                    ::bank::test::describe(bankLeft) + "\n      right: " +         \
                    ::bank::test::describe(bankRight));                            \
        }                                                                              \
    } while (false)

#define BANK_REQUIRE_EQUAL(left, right)                                              \
    do {                                                                               \
        const auto bankLeft = (left);                                                \
        const auto bankRight = (right);                                              \
        if (!(bankLeft == bankRight)) {                                            \
            ::bank::test::reportFailure(                                             \
                __FILE__, __LINE__,                                                    \
                std::string("REQUIRE_EQUAL failed: " #left " == " #right "\n      left:  ") + \
                    ::bank::test::describe(bankLeft) + "\n      right: " +         \
                    ::bank::test::describe(bankRight));                            \
            throw ::bank::test::AbortTest();                                         \
        }                                                                              \
    } while (false)

#define BANK_CHECK_THROWS_AS(expression, ExceptionType)                              \
    do {                                                                               \
        bool bankThrewExpected = false;                                              \
        std::string bankOther;                                                       \
        try {                                                                          \
            (void)(expression);                                                        \
        } catch (const ExceptionType&) {                                               \
            bankThrewExpected = true;                                                \
        } catch (const ::bank::test::AbortTest&) {                                   \
            throw;                                                                     \
        } catch (const std::exception& bankCaught) {                                 \
            bankOther = std::string("a different exception: ") + bankCaught.what(); \
        } catch (...) {                                                                \
            bankOther = "a non-standard exception";                                  \
        }                                                                              \
        if (!bankThrewExpected) {                                                    \
            ::bank::test::reportFailure(                                             \
                __FILE__, __LINE__,                                                    \
                std::string("expected " #expression " to throw " #ExceptionType        \
                            " but got ") +                                             \
                    (bankOther.empty() ? std::string("no exception") : bankOther)); \
        }                                                                              \
    } while (false)

#define BANK_CHECK_THROWS(expression)                                                \
    do {                                                                               \
        bool bankThrew = false;                                                      \
        try {                                                                          \
            (void)(expression);                                                        \
        } catch (const ::bank::test::AbortTest&) {                                   \
            throw;                                                                     \
        } catch (...) {                                                                \
            bankThrew = true;                                                        \
        }                                                                              \
        if (!bankThrew) {                                                            \
            ::bank::test::reportFailure(__FILE__, __LINE__,                           \
                                          "expected " #expression " to throw");        \
        }                                                                              \
    } while (false)

#define BANK_CHECK_NOTHROW(expression)                                               \
    do {                                                                               \
        try {                                                                          \
            (void)(expression);                                                        \
        } catch (const ::bank::test::AbortTest&) {                                   \
            throw;                                                                     \
        } catch (const std::exception& bankCaught) {                                 \
            ::bank::test::reportFailure(                                             \
                __FILE__, __LINE__,                                                    \
                std::string("expected " #expression " not to throw, but it threw: ") + \
                    bankCaught.what());                                              \
        } catch (...) {                                                                \
            ::bank::test::reportFailure(__FILE__, __LINE__,                          \
                                          "expected " #expression                      \
                                          " not to throw, but it threw");              \
        }                                                                              \
    } while (false)

#define BANK_SKIP(reason) throw ::bank::test::SkipTest(reason)

#endif // BANK_TESTS_TEST_HPP
