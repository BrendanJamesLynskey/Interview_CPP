// Challenge 03: Optional and Expected Types
//
// Part A — Implement Optional<T> from scratch:
//   - Stores T in aligned storage (no heap allocation)
//   - Rule of Five
//   - value(), value_or(), has_value(), operator bool
//   - map(), and_then(), or_else() — monadic operations (C++23 style)
//
// Part B — Implement Expected<T, E>:
//   - Holds either a T (success) or E (error), never both
//   - value(), error(), has_value(), map(), map_error()
//   - Exception-based access for safety
//
// Part C — Practical: parse pipeline using Expected
//
// Compile: g++ -std=c++20 -Wall -Wextra -o challenge_03 challenge_03_optional_expected.cpp
// Run:     ./challenge_03

#include <iostream>
#include <cassert>
#include <string>
#include <stdexcept>
#include <functional>
#include <type_traits>
#include <utility>
#include <charconv>

// ============================================================
// Part A: Optional<T>
// ============================================================

template<typename T>
class Optional {
public:
    // ---- Constructors ----

    // Empty optional
    Optional() noexcept : has_value_(false) {}
    Optional(std::nullopt_t) noexcept : has_value_(false) {}

    // Construct from value (copy)
    Optional(const T& val) : has_value_(true) {
        new(storage()) T(val);
    }

    // Construct from value (move)
    Optional(T&& val) : has_value_(true) {
        new(storage()) T(std::move(val));
    }

    // In-place construction
    template<typename... Args>
    explicit Optional(std::in_place_t, Args&&... args) : has_value_(true) {
        new(storage()) T(std::forward<Args>(args)...);
    }

    // ---- Rule of Five ----

    Optional(const Optional& other) : has_value_(other.has_value_) {
        if (has_value_) new(storage()) T(*other);
    }

    Optional(Optional&& other) noexcept(std::is_nothrow_move_constructible_v<T>)
        : has_value_(other.has_value_)
    {
        if (has_value_) {
            new(storage()) T(std::move(*other));
            other.reset();
        }
    }

    Optional& operator=(const Optional& other) {
        if (this != &other) {
            reset();
            has_value_ = other.has_value_;
            if (has_value_) new(storage()) T(*other);
        }
        return *this;
    }

    Optional& operator=(Optional&& other) noexcept(
        std::is_nothrow_move_constructible_v<T> &&
        std::is_nothrow_move_assignable_v<T>)
    {
        if (this != &other) {
            reset();
            has_value_ = other.has_value_;
            if (has_value_) {
                new(storage()) T(std::move(*other));
                other.reset();
            }
        }
        return *this;
    }

    Optional& operator=(std::nullopt_t) noexcept {
        reset();
        return *this;
    }

    template<typename U = T>
    Optional& operator=(U&& val) {
        reset();
        has_value_ = true;
        new(storage()) T(std::forward<U>(val));
        return *this;
    }

    ~Optional() { reset(); }

    // ---- Observers ----

    bool has_value() const noexcept { return has_value_; }
    explicit operator bool() const noexcept { return has_value_; }

    T& operator*() & noexcept { return *ptr(); }
    const T& operator*() const& noexcept { return *ptr(); }
    T&& operator*() && noexcept { return std::move(*ptr()); }

    T* operator->() noexcept { return ptr(); }
    const T* operator->() const noexcept { return ptr(); }

    T& value() & {
        if (!has_value_) throw std::bad_optional_access{};
        return *ptr();
    }
    const T& value() const& {
        if (!has_value_) throw std::bad_optional_access{};
        return *ptr();
    }
    T&& value() && {
        if (!has_value_) throw std::bad_optional_access{};
        return std::move(*ptr());
    }

    template<typename U>
    T value_or(U&& default_val) const& {
        if (has_value_) return *ptr();
        return static_cast<T>(std::forward<U>(default_val));
    }

    template<typename U>
    T value_or(U&& default_val) && {
        if (has_value_) return std::move(*ptr());
        return static_cast<T>(std::forward<U>(default_val));
    }

    // ---- Modifiers ----

    void reset() noexcept {
        if (has_value_) {
            ptr()->~T();
            has_value_ = false;
        }
    }

    template<typename... Args>
    T& emplace(Args&&... args) {
        reset();
        new(storage()) T(std::forward<Args>(args)...);
        has_value_ = true;
        return *ptr();
    }

    // ---- Monadic operations (C++23 style) ----

    // map: transform the value if present
    template<typename F>
    auto map(F&& f) const& -> Optional<std::invoke_result_t<F, const T&>> {
        if (has_value_) return {std::forward<F>(f)(*ptr())};
        return std::nullopt;
    }

    template<typename F>
    auto map(F&& f) && -> Optional<std::invoke_result_t<F, T&&>> {
        if (has_value_) return {std::forward<F>(f)(std::move(*ptr()))};
        return std::nullopt;
    }

    // and_then: chain optionals (flat_map)
    template<typename F>
    auto and_then(F&& f) const& {
        using Result = std::invoke_result_t<F, const T&>;
        static_assert(std::is_same_v<Result, Optional<typename Result::value_type>>,
                      "and_then: F must return Optional<U>");
        if (has_value_) return std::forward<F>(f)(*ptr());
        return Result{std::nullopt};
    }

    // or_else: provide alternative if empty
    template<typename F>
    Optional or_else(F&& f) const& {
        if (has_value_) return *this;
        return std::forward<F>(f)();
    }

    using value_type = T;

private:
    void* storage() noexcept { return &storage_; }
    const void* storage() const noexcept { return &storage_; }
    T* ptr() noexcept { return static_cast<T*>(storage()); }
    const T* ptr() const noexcept { return static_cast<const T*>(storage()); }

    bool has_value_;
    alignas(T) unsigned char storage_[sizeof(T)];
};

// Convenience factory
template<typename T, typename... Args>
Optional<T> make_optional(Args&&... args) {
    return Optional<T>(std::in_place, std::forward<Args>(args)...);
}

// Comparison
template<typename T>
bool operator==(const Optional<T>& a, const Optional<T>& b) {
    if (a.has_value() != b.has_value()) return false;
    if (!a.has_value()) return true;
    return *a == *b;
}

template<typename T>
bool operator==(const Optional<T>& a, std::nullopt_t) { return !a.has_value(); }

// ============================================================
// Part B: Expected<T, E>
// ============================================================

// Tag type to construct Expected in error state
template<typename E>
struct Unexpected {
    E error;
    explicit Unexpected(E e) : error(std::move(e)) {}
};
template<typename E>
Unexpected<E> make_unexpected(E e) { return Unexpected<E>{std::move(e)}; }

template<typename T, typename E>
class Expected {
public:
    // ---- Constructors ----

    // Success value (copy)
    Expected(const T& val) : has_value_(true) {
        new(val_storage()) T(val);
    }

    // Success value (move)
    Expected(T&& val) : has_value_(true) {
        new(val_storage()) T(std::move(val));
    }

    // Error value
    Expected(Unexpected<E> u) : has_value_(false) {
        new(err_storage()) E(std::move(u.error));
    }

    // ---- Rule of Five ----

    Expected(const Expected& other) : has_value_(other.has_value_) {
        if (has_value_) new(val_storage()) T(other.value_ref());
        else            new(err_storage()) E(other.error_ref());
    }

    Expected(Expected&& other) noexcept : has_value_(other.has_value_) {
        if (has_value_) new(val_storage()) T(std::move(other.value_ref()));
        else            new(err_storage()) E(std::move(other.error_ref()));
    }

    Expected& operator=(const Expected& other) {
        if (this != &other) {
            destroy();
            has_value_ = other.has_value_;
            if (has_value_) new(val_storage()) T(other.value_ref());
            else            new(err_storage()) E(other.error_ref());
        }
        return *this;
    }

    Expected& operator=(Expected&& other) noexcept {
        if (this != &other) {
            destroy();
            has_value_ = other.has_value_;
            if (has_value_) new(val_storage()) T(std::move(other.value_ref()));
            else            new(err_storage()) E(std::move(other.error_ref()));
        }
        return *this;
    }

    ~Expected() { destroy(); }

    // ---- Observers ----

    bool has_value() const noexcept { return has_value_; }
    explicit operator bool() const noexcept { return has_value_; }

    T& value() {
        if (!has_value_) throw std::runtime_error("Expected: no value");
        return value_ref();
    }
    const T& value() const {
        if (!has_value_) throw std::runtime_error("Expected: no value");
        return value_ref();
    }

    E& error() {
        if (has_value_) throw std::runtime_error("Expected: no error");
        return error_ref();
    }
    const E& error() const {
        if (has_value_) throw std::runtime_error("Expected: no error");
        return error_ref();
    }

    T& operator*() noexcept { return value_ref(); }
    const T& operator*() const noexcept { return value_ref(); }
    T* operator->() noexcept { return &value_ref(); }
    const T* operator->() const noexcept { return &value_ref(); }

    template<typename U>
    T value_or(U&& default_val) const {
        if (has_value_) return value_ref();
        return static_cast<T>(std::forward<U>(default_val));
    }

    // ---- Monadic operations ----

    // map: transform T if present, preserve E otherwise
    template<typename F>
    auto map(F&& f) const -> Expected<std::invoke_result_t<F, const T&>, E> {
        using R = Expected<std::invoke_result_t<F, const T&>, E>;
        if (has_value_) return R{std::forward<F>(f)(value_ref())};
        return R{make_unexpected(error_ref())};
    }

    // map_error: transform E if present, preserve T otherwise
    template<typename F>
    auto map_error(F&& f) const -> Expected<T, std::invoke_result_t<F, const E&>> {
        using RE = Expected<T, std::invoke_result_t<F, const E&>>;
        if (has_value_) return RE{value_ref()};
        return RE{make_unexpected(std::forward<F>(f)(error_ref()))};
    }

    // and_then: chain Expecteds
    template<typename F>
    auto and_then(F&& f) const {
        using R = std::invoke_result_t<F, const T&>;
        if (has_value_) return std::forward<F>(f)(value_ref());
        return R{make_unexpected(error_ref())};
    }

private:
    void  destroy() {
        if (has_value_) value_ref().~T();
        else            error_ref().~E();
    }
    void* val_storage() noexcept { return &storage_; }
    void* err_storage() noexcept { return &storage_; }
    const void* val_storage() const noexcept { return &storage_; }
    const void* err_storage() const noexcept { return &storage_; }

    T& value_ref() noexcept {
        return *std::launder(reinterpret_cast<T*>(&storage_));
    }
    const T& value_ref() const noexcept {
        return *std::launder(reinterpret_cast<const T*>(&storage_));
    }
    E& error_ref() noexcept {
        return *std::launder(reinterpret_cast<E*>(&storage_));
    }
    const E& error_ref() const noexcept {
        return *std::launder(reinterpret_cast<const E*>(&storage_));
    }

    bool has_value_;
    alignas(std::max(alignof(T), alignof(E)))
    unsigned char storage_[std::max(sizeof(T), sizeof(E))];
};

// ============================================================
// Part C: Practical parse pipeline
// ============================================================

enum class ParseError { empty_string, invalid_number, out_of_range };

std::string to_string(ParseError e) {
    switch (e) {
        case ParseError::empty_string:   return "empty string";
        case ParseError::invalid_number: return "invalid number";
        case ParseError::out_of_range:   return "out of range";
    }
    return "unknown";
}

Expected<int, ParseError> parse_int(const std::string& s) {
    if (s.empty()) return make_unexpected(ParseError::empty_string);
    int result = 0;
    auto [ptr, ec] = std::from_chars(s.data(), s.data() + s.size(), result);
    if (ec == std::errc::invalid_argument)
        return make_unexpected(ParseError::invalid_number);
    if (ec == std::errc::result_out_of_range)
        return make_unexpected(ParseError::out_of_range);
    return result;
}

Expected<double, ParseError> to_celsius(int fahrenheit) {
    double c = (static_cast<double>(fahrenheit) - 32.0) * 5.0 / 9.0;
    if (c < -273.15) return make_unexpected(ParseError::out_of_range);
    return c;
}

// ============================================================
// Tests
// ============================================================

static void test_optional_basics() {
    std::cout << "[Optional] basics\n";

    Optional<int> empty;
    assert(!empty);
    assert(!empty.has_value());
    assert(empty.value_or(42) == 42);

    Optional<int> with_val(99);
    assert(with_val);
    assert(with_val.value() == 99);
    assert(*with_val == 99);

    bool caught = false;
    try { empty.value(); } catch (const std::bad_optional_access&) { caught = true; }
    assert(caught);

    std::cout << "  PASS\n";
}

static void test_optional_rule_of_five() {
    std::cout << "[Optional] Rule of Five\n";

    Optional<std::string> a("hello");
    Optional<std::string> b = a;           // copy
    assert(*b == "hello");
    b->push_back('!');
    assert(*a == "hello");                 // independent copy

    Optional<std::string> c = std::move(a); // move
    assert(*c == "hello");
    assert(!a.has_value() || a->empty()); // a in valid-but-unspecified state

    Optional<std::string> d;
    d = std::string("world");             // assign value
    assert(*d == "world");

    d = std::nullopt;                     // reset
    assert(!d);

    std::cout << "  PASS\n";
}

static void test_optional_monadic() {
    std::cout << "[Optional] monadic operations\n";

    Optional<int> x{5};
    Optional<int> empty;

    // map: present
    auto doubled = x.map([](int v){ return v * 2; });
    assert(doubled && *doubled == 10);

    // map: empty
    auto also_empty = empty.map([](int v){ return v * 2; });
    assert(!also_empty);

    // and_then (flat_map)
    auto safe_sqrt = [](int v) -> Optional<double> {
        if (v < 0) return std::nullopt;
        return std::sqrt(static_cast<double>(v));
    };
    auto result = x.and_then(safe_sqrt);
    assert(result && *result > 2.2);

    Optional<int> neg{-1};
    auto neg_result = neg.and_then(safe_sqrt);
    assert(!neg_result);

    // or_else
    auto fallback = empty.or_else([]{ return Optional<int>{0}; });
    assert(fallback && *fallback == 0);

    std::cout << "  PASS\n";
}

static void test_optional_in_place() {
    std::cout << "[Optional] in-place construction\n";

    Optional<std::string> opt(std::in_place, 5, 'z');
    assert(opt && *opt == "zzzzz");

    opt.emplace(3, 'a');
    assert(*opt == "aaa");

    opt.reset();
    assert(!opt);

    std::cout << "  PASS\n";
}

static void test_expected_basics() {
    std::cout << "[Expected] basics\n";

    Expected<int, std::string> ok{42};
    assert(ok && ok.value() == 42);

    Expected<int, std::string> err{make_unexpected(std::string("oops"))};
    assert(!err && err.error() == "oops");

    assert(ok.value_or(-1) == 42);
    assert(err.value_or(-1) == -1);

    std::cout << "  PASS\n";
}

static void test_expected_monadic() {
    std::cout << "[Expected] monadic operations\n";

    Expected<int, std::string> ok{10};
    Expected<int, std::string> err{make_unexpected(std::string("fail"))};

    // map: transforms value, passes through error
    auto doubled = ok.map([](int v){ return v * 2; });
    assert(doubled && *doubled == 20);

    auto still_err = err.map([](int v){ return v * 2; });
    assert(!still_err && still_err.error() == "fail");

    // map_error: transforms error, passes through value
    auto upper_err = err.map_error([](const std::string& e){ return e + "!"; });
    assert(!upper_err && upper_err.error() == "fail!");

    // and_then chaining
    auto chain = ok
        .and_then([](int v) -> Expected<double, std::string> { return v * 1.5; })
        .map([](double d){ return d + 0.5; });
    assert(chain && std::abs(*chain - 15.5) < 1e-9);

    std::cout << "  PASS\n";
}

static void test_parse_pipeline() {
    std::cout << "[Pipeline] parse_int -> to_celsius\n";

    // Happy path
    auto result = parse_int("212")
        .and_then(to_celsius);
    assert(result && std::abs(*result - 100.0) < 1e-9);

    // Error: invalid
    auto bad = parse_int("abc")
        .and_then(to_celsius);
    assert(!bad && bad.error() == ParseError::invalid_number);

    // Error: empty
    auto empty = parse_int("")
        .and_then(to_celsius);
    assert(!empty && empty.error() == ParseError::empty_string);

    // Format error description
    auto desc = bad.map_error(to_string);
    assert(!desc && desc.error() == "invalid number");

    std::cout << "  PASS\n";
}

int main() {
    std::cout << "=== Optional and Expected Tests ===\n\n";

    test_optional_basics();
    test_optional_rule_of_five();
    test_optional_monadic();
    test_optional_in_place();

    test_expected_basics();
    test_expected_monadic();

    test_parse_pipeline();

    std::cout << "\nAll tests passed.\n";
    return 0;
}
