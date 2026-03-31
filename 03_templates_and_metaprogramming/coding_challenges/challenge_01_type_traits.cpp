// Challenge 01: Type Traits and SFINAE
//
// Implement custom type traits from scratch and apply them in practice:
//   Part A — Fundamental traits: is_same, is_integral, is_pointer, is_reference,
//             remove_const, remove_reference, decay, is_callable
//   Part B — Detection idiom: has_size_member, has_push_back, has_begin_end
//   Part C — SFINAE-based overloads: serialise, safe_cast, print
//   Part D — C++20 concepts built on the custom traits
//
// Compile: g++ -std=c++20 -Wall -Wextra -o challenge_01 challenge_01_type_traits.cpp
// Run:     ./challenge_01

#include <iostream>
#include <cassert>
#include <string>
#include <vector>
#include <list>
#include <array>
#include <type_traits>
#include <concepts>

// ============================================================
// Part A: Fundamental type traits
// ============================================================

// ---- is_same ----
template<typename T, typename U>
struct my_is_same : std::false_type {};

template<typename T>
struct my_is_same<T, T> : std::true_type {};

template<typename T, typename U>
inline constexpr bool my_is_same_v = my_is_same<T, U>::value;

// ---- is_integral ----
// Specialize for each integral type
template<typename T> struct my_is_integral : std::false_type {};
template<> struct my_is_integral<bool>               : std::true_type {};
template<> struct my_is_integral<char>               : std::true_type {};
template<> struct my_is_integral<signed char>        : std::true_type {};
template<> struct my_is_integral<unsigned char>      : std::true_type {};
template<> struct my_is_integral<short>              : std::true_type {};
template<> struct my_is_integral<unsigned short>     : std::true_type {};
template<> struct my_is_integral<int>                : std::true_type {};
template<> struct my_is_integral<unsigned int>       : std::true_type {};
template<> struct my_is_integral<long>               : std::true_type {};
template<> struct my_is_integral<unsigned long>      : std::true_type {};
template<> struct my_is_integral<long long>          : std::true_type {};
template<> struct my_is_integral<unsigned long long> : std::true_type {};
// const/volatile variants via remove_cv
template<typename T>
struct my_is_integral<const T>    : my_is_integral<T> {};
template<typename T>
struct my_is_integral<volatile T> : my_is_integral<T> {};

template<typename T>
inline constexpr bool my_is_integral_v = my_is_integral<T>::value;

// ---- is_pointer ----
template<typename T> struct my_is_pointer : std::false_type {};
template<typename T> struct my_is_pointer<T*>                : std::true_type {};
template<typename T> struct my_is_pointer<T* const>          : std::true_type {};
template<typename T> struct my_is_pointer<T* volatile>       : std::true_type {};
template<typename T> struct my_is_pointer<T* const volatile> : std::true_type {};

template<typename T>
inline constexpr bool my_is_pointer_v = my_is_pointer<T>::value;

// ---- is_reference ----
template<typename T> struct my_is_reference        : std::false_type {};
template<typename T> struct my_is_reference<T&>    : std::true_type {};
template<typename T> struct my_is_reference<T&&>   : std::true_type {};

template<typename T>
inline constexpr bool my_is_reference_v = my_is_reference<T>::value;

// ---- is_lvalue_reference / is_rvalue_reference ----
template<typename T> struct my_is_lvalue_reference    : std::false_type {};
template<typename T> struct my_is_lvalue_reference<T&>: std::true_type {};

template<typename T> struct my_is_rvalue_reference     : std::false_type {};
template<typename T> struct my_is_rvalue_reference<T&&>: std::true_type {};

// ---- remove_const / remove_volatile / remove_cv ----
template<typename T> struct my_remove_const          { using type = T; };
template<typename T> struct my_remove_const<const T> { using type = T; };

template<typename T> struct my_remove_volatile             { using type = T; };
template<typename T> struct my_remove_volatile<volatile T> { using type = T; };

template<typename T>
struct my_remove_cv {
    using type = typename my_remove_const<typename my_remove_volatile<T>::type>::type;
};

template<typename T>
using my_remove_cv_t = typename my_remove_cv<T>::type;

// ---- remove_reference ----
template<typename T> struct my_remove_reference      { using type = T; };
template<typename T> struct my_remove_reference<T&>  { using type = T; };
template<typename T> struct my_remove_reference<T&&> { using type = T; };

template<typename T>
using my_remove_reference_t = typename my_remove_reference<T>::type;

// ---- decay ----
// Strips ref, cv, and decays arrays/functions to pointers
template<typename T>
struct my_decay {
private:
    using U = my_remove_reference_t<T>;
public:
    using type = std::conditional_t<
        std::is_array_v<U>,
        std::remove_extent_t<U>*,
        std::conditional_t<
            std::is_function_v<U>,
            std::add_pointer_t<U>,
            my_remove_cv_t<U>
        >
    >;
};

template<typename T>
using my_decay_t = typename my_decay<T>::type;

// ---- conditional ----
template<bool B, typename T, typename F>
struct my_conditional { using type = T; };
template<typename T, typename F>
struct my_conditional<false, T, F> { using type = F; };

template<bool B, typename T, typename F>
using my_conditional_t = typename my_conditional<B, T, F>::type;

// ---- enable_if ----
template<bool B, typename T = void>
struct my_enable_if {};

template<typename T>
struct my_enable_if<true, T> { using type = T; };

template<bool B, typename T = void>
using my_enable_if_t = typename my_enable_if<B, T>::type;

// ---- is_callable ----
template<typename F, typename... Args>
struct my_is_callable {
private:
    template<typename G, typename... As>
    static auto test(int) -> decltype(std::declval<G>()(std::declval<As>()...), std::true_type{});
    template<typename, typename...>
    static std::false_type test(...);
public:
    static constexpr bool value = decltype(test<F, Args...>(0))::value;
};

template<typename F, typename... Args>
inline constexpr bool my_is_callable_v = my_is_callable<F, Args...>::value;

// ============================================================
// Part B: Detection idiom — has_X member traits
// ============================================================

// void_t implementation
template<typename...>
using void_t = void;

// has_size_member: T has .size() returning something
template<typename T, typename = void>
struct has_size_member : std::false_type {};

template<typename T>
struct has_size_member<T, void_t<decltype(std::declval<T>().size())>>
    : std::true_type {};

// has_push_back: T has .push_back(typename T::value_type)
template<typename T, typename = void>
struct has_push_back : std::false_type {};

template<typename T>
struct has_push_back<T,
    void_t<decltype(std::declval<T>().push_back(std::declval<typename T::value_type>()))>>
    : std::true_type {};

// has_begin_end: T is iterable
template<typename T, typename = void>
struct has_begin_end : std::false_type {};

template<typename T>
struct has_begin_end<T,
    void_t<decltype(std::declval<T>().begin(), std::declval<T>().end())>>
    : std::true_type {};

// has_to_string: T has a to_string() member returning std::string
template<typename T, typename = void>
struct has_to_string : std::false_type {};

template<typename T>
struct has_to_string<T,
    void_t<decltype(std::declval<const T>().to_string())>>
    : std::true_type {};

// ============================================================
// Part C: SFINAE-based overloads
// ============================================================

// serialise: produces a string representation of any type
template<typename T>
my_enable_if_t<my_is_integral_v<T>, std::string> serialise(T v) {
    return "(int)" + std::to_string(v);
}

template<typename T>
my_enable_if_t<std::is_floating_point_v<T>, std::string> serialise(T v) {
    return "(float)" + std::to_string(v);
}

template<typename T>
my_enable_if_t<my_is_pointer_v<T>, std::string> serialise(T v) {
    return v ? "(ptr)" + serialise(*v) : "(ptr)null";
}

template<typename T>
my_enable_if_t<has_begin_end<T>::value && !my_is_same_v<T, std::string>, std::string>
serialise(const T& v) {
    std::string r = "[";
    bool first = true;
    for (const auto& x : v) {
        if (!first) r += ",";
        r += serialise(x);
        first = false;
    }
    return r + "]";
}

// std::string overload (non-template, so no enable_if needed)
std::string serialise(const std::string& s) { return "(str)" + s; }

// safe_cast: only compiles when the conversion is safe
template<typename To, typename From>
my_enable_if_t<std::is_arithmetic_v<To> && std::is_arithmetic_v<From>, To>
safe_cast(From v) {
    return static_cast<To>(v);
}

// print: prints to stdout differently based on whether T is iterable
template<typename T>
my_enable_if_t<!has_begin_end<T>::value> print(const T& v) {
    std::cout << v;
}

template<typename T>
my_enable_if_t<has_begin_end<T>::value> print(const T& v) {
    std::cout << "{ ";
    for (const auto& x : v) { std::cout << x << " "; }
    std::cout << "}";
}

// ============================================================
// Part D: C++20 concepts built on detection traits
// ============================================================

template<typename T>
concept Container = requires(T t) {
    { t.size()  } -> std::convertible_to<std::size_t>;
    { t.begin() } -> std::input_or_output_iterator;
    { t.end()   } -> std::input_or_output_iterator;
};

template<typename T>
concept PushBackContainer = Container<T> && requires(T t) {
    t.push_back(std::declval<typename T::value_type>());
};

template<Container T>
std::size_t element_count(const T& c) { return c.size(); }

template<PushBackContainer T>
void append_default(T& c, std::size_t n) {
    for (std::size_t i = 0; i < n; ++i)
        c.push_back(typename T::value_type{});
}

// ============================================================
// Tests
// ============================================================

static void test_fundamental_traits() {
    std::cout << "[Part A] Fundamental traits\n";

    // is_same
    static_assert( my_is_same_v<int, int>);
    static_assert(!my_is_same_v<int, double>);
    static_assert(!my_is_same_v<int, int&>);

    // is_integral
    static_assert( my_is_integral_v<int>);
    static_assert( my_is_integral_v<const long>);
    static_assert( my_is_integral_v<bool>);
    static_assert(!my_is_integral_v<double>);
    static_assert(!my_is_integral_v<int*>);

    // is_pointer
    static_assert( my_is_pointer_v<int*>);
    static_assert( my_is_pointer_v<const double*>);
    static_assert(!my_is_pointer_v<int>);
    static_assert(!my_is_pointer_v<int&>);

    // is_reference
    static_assert( my_is_reference_v<int&>);
    static_assert( my_is_reference_v<int&&>);
    static_assert(!my_is_reference_v<int>);

    // remove_reference
    static_assert(my_is_same_v<my_remove_reference_t<int&>,  int>);
    static_assert(my_is_same_v<my_remove_reference_t<int&&>, int>);
    static_assert(my_is_same_v<my_remove_reference_t<int>,   int>);

    // remove_cv
    static_assert(my_is_same_v<my_remove_cv_t<const int>, int>);
    static_assert(my_is_same_v<my_remove_cv_t<volatile double>, double>);

    // decay
    static_assert(my_is_same_v<my_decay_t<int[5]>,         int*>);
    static_assert(my_is_same_v<my_decay_t<const int&>,     int>);
    static_assert(my_is_same_v<my_decay_t<int(double)>,    int(*)(double)>);

    // is_callable
    static_assert( my_is_callable_v<decltype([](int){return 0;}), int>);
    static_assert(!my_is_callable_v<int, int>);  // int is not callable

    std::cout << "  PASS\n";
}

static void test_detection_traits() {
    std::cout << "[Part B] Detection traits\n";

    static_assert( has_size_member<std::vector<int>>::value);
    static_assert( has_size_member<std::string>::value);
    static_assert(!has_size_member<int>::value);

    static_assert( has_push_back<std::vector<int>>::value);
    static_assert(!has_push_back<std::array<int,3>>::value);

    static_assert( has_begin_end<std::vector<int>>::value);
    static_assert( has_begin_end<std::list<double>>::value);
    static_assert(!has_begin_end<int>::value);

    struct WithToString { std::string to_string() const { return "ok"; } };
    static_assert( has_to_string<WithToString>::value);
    static_assert(!has_to_string<int>::value);

    std::cout << "  PASS\n";
}

static void test_sfinae_overloads() {
    std::cout << "[Part C] SFINAE overloads\n";

    assert(serialise(42) == "(int)42");
    assert(serialise(3.14) == "(float)3.140000");

    int x = 7;
    assert(serialise(&x) == "(ptr)(int)7");

    int* null_p = nullptr;
    assert(serialise(null_p) == "(ptr)null");

    std::vector<int> v = {1, 2, 3};
    assert(serialise(v) == "[(int)1,(int)2,(int)3]");

    assert(serialise(std::string("hi")) == "(str)hi");

    auto cast_result = safe_cast<double>(42);
    static_assert(my_is_same_v<decltype(cast_result), double>);
    assert(cast_result == 42.0);

    std::cout << "  print int: "; print(99); std::cout << '\n';
    std::cout << "  print vec: "; print(v);  std::cout << '\n';
    std::cout << "  PASS\n";
}

static void test_concepts() {
    std::cout << "[Part D] C++20 concepts\n";

    std::vector<int> v = {1, 2, 3};
    std::list<double> l = {1.1, 2.2};
    std::array<int, 3> a = {1, 2, 3};

    assert(element_count(v) == 3);
    assert(element_count(l) == 2);
    assert(element_count(a) == 3);

    append_default(v, 2);  // push_back 2 default-constructed ints
    assert(v.size() == 5);

    // append_default(a, 1);  // would not compile: array is not PushBackContainer

    std::cout << "  PASS\n";
}

int main() {
    std::cout << "=== Type Traits and SFINAE ===\n\n";

    test_fundamental_traits();
    test_detection_traits();
    test_sfinae_overloads();
    test_concepts();

    std::cout << "\nAll tests passed.\n";
    return 0;
}
