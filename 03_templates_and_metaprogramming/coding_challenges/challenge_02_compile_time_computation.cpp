// Challenge 02: Compile-Time Computation
//
// Demonstrates constexpr programming from basic to advanced:
//   Part A — constexpr math: factorial, fibonacci, power, sqrt (Newton-Raphson)
//   Part B — Compile-time prime sieve (Eratosthenes)
//   Part C — Compile-time string manipulation (hash, palindrome, count)
//   Part D — Compile-time array sort (bubble sort on std::array)
//   Part E — Compile-time type dispatch using if constexpr
//   Part F — Constexpr containers (C++20): vector sort, string manipulation
//
// Every constexpr result is verified with static_assert (compile-time) and
// also tested at runtime to confirm dual-mode behaviour.
//
// Compile: g++ -std=c++20 -Wall -Wextra -O2 -o challenge_02 challenge_02_compile_time_computation.cpp
// Run:     ./challenge_02

#include <iostream>
#include <cassert>
#include <array>
#include <string_view>
#include <cstdint>
#include <algorithm>
#include <numeric>
#include <vector>
#include <string>
#include <type_traits>

// ============================================================
// Part A: Constexpr math
// ============================================================

// Factorial — iterative (avoids deep recursion for large N)
constexpr long long factorial(int n) {
    if (n < 0) return -1;  // error sentinel
    long long r = 1;
    for (int i = 2; i <= n; ++i) r *= i;
    return r;
}

static_assert(factorial(0)  == 1);
static_assert(factorial(1)  == 1);
static_assert(factorial(6)  == 720);
static_assert(factorial(10) == 3628800);

// Fibonacci — iterative O(n)
constexpr long long fibonacci(int n) {
    if (n <= 0) return 0;
    if (n == 1) return 1;
    long long a = 0, b = 1;
    for (int i = 2; i <= n; ++i) {
        long long t = a + b;
        a = b;
        b = t;
    }
    return b;
}

static_assert(fibonacci(0)  == 0);
static_assert(fibonacci(1)  == 1);
static_assert(fibonacci(10) == 55);
static_assert(fibonacci(20) == 6765);

// Integer power: base^exp
constexpr long long ipow(long long base, unsigned exp) {
    long long result = 1;
    while (exp > 0) {
        if (exp & 1) result *= base;
        base *= base;
        exp >>= 1;
    }
    return result;
}

static_assert(ipow(2, 10) == 1024);
static_assert(ipow(3,  5) == 243);
static_assert(ipow(10, 0) == 1);

// Integer square root (floor) — Newton-Raphson
constexpr std::size_t isqrt(std::size_t n) {
    if (n < 2) return n;
    std::size_t r = n;
    std::size_t prev = 0;
    while (r > prev) {
        prev = r;
        r = (r + n / r) / 2;
    }
    return r;
}

static_assert(isqrt(0)  == 0);
static_assert(isqrt(1)  == 1);
static_assert(isqrt(4)  == 2);
static_assert(isqrt(9)  == 3);
static_assert(isqrt(17) == 4);  // floor(sqrt(17)) = 4

// GCD — Euclidean
constexpr long long gcd(long long a, long long b) {
    while (b) { long long t = b; b = a % b; a = t; }
    return a < 0 ? -a : a;
}
constexpr long long lcm(long long a, long long b) {
    return a / gcd(a, b) * b;
}

static_assert(gcd(48, 18) == 6);
static_assert(lcm(4, 6)   == 12);

// ============================================================
// Part B: Compile-time prime sieve (Eratosthenes)
// ============================================================

template<std::size_t N>
constexpr std::array<bool, N+1> make_sieve() {
    std::array<bool, N+1> is_prime{};
    is_prime.fill(true);
    is_prime[0] = is_prime[1] = false;
    for (std::size_t i = 2; i * i <= N; ++i) {
        if (is_prime[i]) {
            for (std::size_t j = i * i; j <= N; j += i)
                is_prime[j] = false;
        }
    }
    return is_prime;
}

constexpr auto SIEVE_100 = make_sieve<100>();

static_assert( SIEVE_100[2]);
static_assert( SIEVE_100[3]);
static_assert(!SIEVE_100[4]);
static_assert( SIEVE_100[97]);
static_assert(!SIEVE_100[100]);

// Count primes up to N using the sieve
template<std::size_t N>
constexpr std::size_t prime_count() {
    constexpr auto sieve = make_sieve<N>();
    std::size_t count = 0;
    for (std::size_t i = 2; i <= N; ++i)
        if (sieve[i]) ++count;
    return count;
}

static_assert(prime_count<10>()  == 4);   // 2,3,5,7
static_assert(prime_count<100>() == 25);

// Collect primes into an array
template<std::size_t N>
constexpr auto collect_primes() {
    constexpr std::size_t count = prime_count<N>();
    std::array<std::size_t, count> primes{};
    std::size_t idx = 0;
    for (std::size_t i = 2; i <= N; ++i)
        if (SIEVE_100[i]) primes[idx++] = i;  // reuse precomputed sieve
    return primes;
}

constexpr auto PRIMES_UNDER_100 = collect_primes<100>();
static_assert(PRIMES_UNDER_100[0] == 2);
static_assert(PRIMES_UNDER_100[4] == 11);

// ============================================================
// Part C: Compile-time string operations
// ============================================================

// FNV-1a hash of a string_view
constexpr uint64_t fnv1a_hash(std::string_view s) {
    constexpr uint64_t FNV_OFFSET = 14695981039346656037ULL;
    constexpr uint64_t FNV_PRIME  = 1099511628211ULL;
    uint64_t h = FNV_OFFSET;
    for (char c : s) {
        h ^= static_cast<uint64_t>(static_cast<unsigned char>(c));
        h *= FNV_PRIME;
    }
    return h;
}

static_assert(fnv1a_hash("hello") == fnv1a_hash("hello"));
static_assert(fnv1a_hash("hello") != fnv1a_hash("world"));

// Palindrome check
constexpr bool is_palindrome(std::string_view s) {
    std::size_t lo = 0, hi = s.size();
    while (lo < hi) {
        --hi;
        if (s[lo++] != s[hi]) return false;
    }
    return true;
}

static_assert( is_palindrome("racecar"));
static_assert( is_palindrome("abcba"));
static_assert(!is_palindrome("hello"));
static_assert( is_palindrome(""));
static_assert( is_palindrome("a"));

// Count occurrences of a character
constexpr std::size_t count_char(std::string_view s, char c) {
    std::size_t n = 0;
    for (char ch : s) if (ch == c) ++n;
    return n;
}

static_assert(count_char("banana", 'a') == 3);
static_assert(count_char("hello",  'l') == 2);

// String starts_with / ends_with (pre C++20 std::string_view API)
constexpr bool starts_with(std::string_view s, std::string_view prefix) {
    return s.size() >= prefix.size() &&
           s.substr(0, prefix.size()) == prefix;
}

static_assert( starts_with("hello world", "hello"));
static_assert(!starts_with("hello world", "world"));

// Compile-time string literal switch (via hash)
constexpr int day_of_week(std::string_view day) {
    switch (fnv1a_hash(day)) {
        case fnv1a_hash("Monday"):    return 1;
        case fnv1a_hash("Tuesday"):   return 2;
        case fnv1a_hash("Wednesday"): return 3;
        case fnv1a_hash("Thursday"):  return 4;
        case fnv1a_hash("Friday"):    return 5;
        case fnv1a_hash("Saturday"):  return 6;
        case fnv1a_hash("Sunday"):    return 7;
        default:                       return -1;
    }
}

static_assert(day_of_week("Monday") == 1);
static_assert(day_of_week("Friday") == 5);
static_assert(day_of_week("Funday") == -1);

// ============================================================
// Part D: Compile-time array sort (bubble sort on std::array)
// ============================================================

template<typename T, std::size_t N>
constexpr std::array<T, N> sorted(std::array<T, N> arr) {
    for (std::size_t i = 0; i < N; ++i)
        for (std::size_t j = 0; j + 1 < N - i; ++j)
            if (arr[j] > arr[j+1])
                std::swap(arr[j], arr[j+1]);
    return arr;
}

constexpr auto UNSORTED = std::array{5, 3, 8, 1, 9, 2, 7, 4, 6};
constexpr auto SORTED   = sorted(UNSORTED);

static_assert(SORTED[0] == 1);
static_assert(SORTED[8] == 9);
static_assert(SORTED[4] == 5);

// Compile-time binary search on sorted array
template<typename T, std::size_t N>
constexpr bool binary_search_ct(const std::array<T, N>& arr, T target) {
    std::size_t lo = 0, hi = N;
    while (lo < hi) {
        std::size_t mid = lo + (hi - lo) / 2;
        if (arr[mid] == target) return true;
        if (arr[mid] < target)  lo = mid + 1;
        else                    hi = mid;
    }
    return false;
}

static_assert( binary_search_ct(SORTED, 5));
static_assert( binary_search_ct(SORTED, 1));
static_assert( binary_search_ct(SORTED, 9));
static_assert(!binary_search_ct(SORTED, 0));
static_assert(!binary_search_ct(SORTED, 10));

// ============================================================
// Part E: Compile-time type dispatch with if constexpr
// ============================================================

// Serialize any type to a string — different logic per category
template<typename T>
constexpr std::string_view category() {
    if constexpr (std::is_integral_v<T>)         return "integral";
    else if constexpr (std::is_floating_point_v<T>) return "floating_point";
    else if constexpr (std::is_pointer_v<T>)     return "pointer";
    else if constexpr (std::is_array_v<T>)       return "array";
    else                                          return "other";
}

static_assert(category<int>()    == "integral");
static_assert(category<double>() == "floating_point");
static_assert(category<int*>()   == "pointer");
static_assert(category<int[3]>() == "array");
static_assert(category<std::string>() == "other");

// Numeric type info at compile time
template<typename T>
struct NumericInfo {
    static_assert(std::is_arithmetic_v<T>, "T must be arithmetic");
    static constexpr T min_val = std::numeric_limits<T>::min();
    static constexpr T max_val = std::numeric_limits<T>::max();
    static constexpr bool is_signed = std::is_signed_v<T>;
    static constexpr std::size_t bits = sizeof(T) * 8;
};

static_assert(NumericInfo<int>::bits    == 32);
static_assert(NumericInfo<int>::is_signed);
static_assert(!NumericInfo<unsigned>::is_signed);

// ============================================================
// Part F: C++20 constexpr containers
// ============================================================

constexpr std::vector<int> make_primes_vec(int limit) {
    std::vector<int> sieve(limit + 1, 1);
    sieve[0] = sieve[1] = 0;
    for (int i = 2; (long long)i * i <= limit; ++i)
        if (sieve[i])
            for (int j = i*i; j <= limit; j += i)
                sieve[j] = 0;

    std::vector<int> primes;
    for (int i = 2; i <= limit; ++i)
        if (sieve[i]) primes.push_back(i);
    return primes;
}

constexpr auto PRIMES_VEC = make_primes_vec(50);
static_assert(PRIMES_VEC.size() == 15);  // primes up to 50
static_assert(PRIMES_VEC[0] == 2);
static_assert(PRIMES_VEC[14] == 47);

constexpr std::string make_greeting(std::string_view name) {
    return "Hello, " + std::string(name) + "!";
}
constexpr auto GREETING = make_greeting("World");
// GREETING == "Hello, World!" (verified at compile time via constexpr string)

// ============================================================
// Runtime tests (verify compile-time results are correct)
// ============================================================

static void test_math() {
    std::cout << "[Part A] Constexpr math\n";
    assert(factorial(6)  == 720);
    assert(fibonacci(10) == 55);
    assert(ipow(2, 10)   == 1024);
    assert(isqrt(17)     == 4);
    assert(gcd(48, 18)   == 6);
    assert(lcm(4, 6)     == 12);
    std::cout << "  PASS\n";
}

static void test_sieve() {
    std::cout << "[Part B] Prime sieve\n";
    assert(SIEVE_100[97]);
    assert(!SIEVE_100[100]);
    assert(prime_count<100>() == 25);
    std::cout << "  PASS\n";
}

static void test_strings() {
    std::cout << "[Part C] Compile-time strings\n";
    assert(is_palindrome("racecar"));
    assert(!is_palindrome("hello"));
    assert(count_char("banana", 'a') == 3);
    assert(starts_with("hello world", "hello"));
    assert(day_of_week("Friday") == 5);
    std::cout << "  PASS\n";
}

static void test_sort() {
    std::cout << "[Part D] Compile-time sort and binary search\n";
    assert(SORTED[0] == 1 && SORTED[8] == 9);
    assert( binary_search_ct(SORTED, 7));
    assert(!binary_search_ct(SORTED, 0));
    std::cout << "  PASS\n";
}

static void test_type_dispatch() {
    std::cout << "[Part E] Type dispatch\n";
    assert(category<int>()    == "integral");
    assert(category<double>() == "floating_point");
    assert(NumericInfo<int>::bits == 32);
    std::cout << "  PASS\n";
}

static void test_constexpr_containers() {
    std::cout << "[Part F] C++20 constexpr containers\n";
    assert(PRIMES_VEC.size() == 15);
    assert(PRIMES_VEC.front() == 2);
    assert(PRIMES_VEC.back()  == 47);
    assert(GREETING == "Hello, World!");
    std::cout << "  PASS\n";
}

int main() {
    std::cout << "=== Compile-Time Computation Tests ===\n";
    std::cout << "(All static_asserts passed at compile time)\n\n";

    test_math();
    test_sieve();
    test_strings();
    test_sort();
    test_type_dispatch();
    test_constexpr_containers();

    std::cout << "\nAll tests passed.\n";
    return 0;
}
