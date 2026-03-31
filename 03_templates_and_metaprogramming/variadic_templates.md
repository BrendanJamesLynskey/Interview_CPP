# Variadic Templates

## Overview

Variadic templates allow a template to accept an arbitrary number of type or non-type arguments. They underpin `std::tuple`, `std::variant`, perfect-forwarding factories, and fold expressions. This file covers parameter packs, pack expansion, fold expressions (C++17), and common patterns that appear in senior-level interviews.

---

## Tier 1 — Fundamentals

### Q1. What is a parameter pack and how do you declare one?

**Answer:**

A **parameter pack** is a template parameter that accepts zero or more arguments:

```cpp
// Type parameter pack: Ts can hold any number of types
template<typename... Ts>
struct Tuple {};

Tuple<>              empty;    // zero types
Tuple<int>           one;      // one type
Tuple<int, double>   two;      // two types
Tuple<int, double, std::string> three;

// Non-type parameter pack
template<int... Ns>
struct IntSeq {};
IntSeq<1, 2, 3, 4> seq;

// Mixed
template<typename T, typename... Rest>
struct Pair {
    T    first;
    Tuple<Rest...> rest;
};
```

`sizeof...(Ts)` gives the number of elements in the pack at compile time:

```cpp
template<typename... Ts>
constexpr std::size_t count() { return sizeof...(Ts); }

static_assert(count<int, double, char>() == 3);
```

---

### Q2. What is pack expansion and where can it occur?

**Answer:**

Pack expansion applies a pattern to each element of the pack, separated by commas. The pattern is followed by `...`:

```cpp
template<typename... Ts>
void print_all(Ts&&... args) {
    // Expands to: f(args0), f(args1), ..., f(argsN)
    (std::cout << ... << args);    // fold expression (C++17)
}

// Pack expansion in function call arguments
template<typename F, typename... Args>
auto call(F f, Args&&... args) {
    return f(std::forward<Args>(args)...);
    // expands to: f(std::forward<Args0>(args0), ..., std::forward<ArgsN>(argsN))
}

// Pack expansion in base class list
template<typename... Bases>
struct MultiBase : Bases... {
    using Bases::operator()...;  // bring in operator() from each base
};

// Pack expansion in initialiser list
template<typename... Ts>
std::vector<std::common_type_t<Ts...>> make_vec(Ts&&... args) {
    return {std::forward<Ts>(args)...};
}
```

**Valid expansion contexts:**
- Function argument lists
- Template argument lists
- Base class specifiers
- Member initialiser lists
- `using` declarations (for inheriting functions)
- Brace-enclosed initialiser lists

---

### Q3. What are fold expressions (C++17) and what forms do they take?

**Answer:**

Fold expressions reduce a parameter pack over a binary operator:

| Form | Expansion | Example |
|---|---|---|
| `(... op pack)` | Left fold: `((p0 op p1) op p2) ...` | `(... + args)` |
| `(pack op ...)` | Right fold: `(p0 op (p1 op p2))` | `(args + ...)` |
| `(init op ... op pack)` | Left fold with init | `(0 + ... + args)` |
| `(pack op ... op init)` | Right fold with init | `(args + ... + 0)` |

```cpp
// Sum all arguments
template<typename... Ts>
auto sum(Ts... args) { return (args + ...); }
// sum(1, 2, 3) → (1 + (2 + 3)) → 6

// Product with explicit init (handles zero args)
template<typename... Ts>
auto product(Ts... args) { return (1 * ... * args); }
// product() → 1 (identity element)
// product(2, 3, 4) → (((1 * 2) * 3) * 4) → 24

// Print all (comma operator, evaluates left-to-right)
template<typename... Ts>
void print_all(Ts&&... args) {
    ((std::cout << args << ' '), ...);
    std::cout << '\n';
}

// All-of: all predicates satisfied
template<typename... Bools>
bool all_of(Bools... bs) { return (true && ... && bs); }

// Or: any true
template<typename... Bools>
bool any_of(Bools... bs) { return (false || ... || bs); }
```

---

### Q4. How do you implement `printf`-style variadic printing without C varargs?

**Answer:**

```cpp
// Recursive variadic template (C++11 style)
void log() {}   // base case: no arguments

template<typename First, typename... Rest>
void log(First&& first, Rest&&... rest) {
    std::cout << first;
    if constexpr (sizeof...(rest) > 0) std::cout << ' ';
    log(std::forward<Rest>(rest)...);
}

log("value:", 42, "pi:", 3.14);   // value: 42 pi: 3.14

// C++17 fold expression version (cleaner)
template<typename... Ts>
void log17(Ts&&... args) {
    std::size_t i = 0;
    ((std::cout << std::forward<Ts>(args) << (++i < sizeof...(Ts) ? " " : "\n")), ...);
}
```

---

## Tier 2 — Intermediate

### Q5. How does `std::make_unique` / `std::make_shared` use variadic templates?

**Answer:**

```cpp
// Simplified implementation of make_unique
template<typename T, typename... Args>
std::unique_ptr<T> make_unique(Args&&... args) {
    return std::unique_ptr<T>(new T(std::forward<Args>(args)...));
}

// make_unique<Widget>(1, "hello", 3.14)
// → new Widget(std::forward<int>(1),
//              std::forward<const char*>("hello"),
//              std::forward<double>(3.14))
```

Perfect forwarding with `Args&&...` and `std::forward<Args>(args)...` preserves the value category of each argument, allowing lvalues to be copied and rvalues to be moved into the constructed object.

---

### Q6. Implement a simplified `std::tuple` using variadic templates.

**Answer:**

The classic recursive struct approach:

```cpp
// Forward declaration
template<typename... Ts>
struct SimpleTuple;

// Base case: empty tuple
template<>
struct SimpleTuple<> {};

// Recursive case: head + tail
template<typename Head, typename... Tail>
struct SimpleTuple<Head, Tail...> : SimpleTuple<Tail...> {
    Head value;
    explicit SimpleTuple(Head h, Tail... t)
        : SimpleTuple<Tail...>(t...), value(std::move(h)) {}
};

// get<N> helper
template<std::size_t N, typename... Ts>
auto& get(SimpleTuple<Ts...>& t) {
    if constexpr (N == 0) return t.value;
    else return get<N-1>(static_cast<SimpleTuple<typename std::tuple_element<1, std::tuple<Ts...>>::type... >>(t));
}
```

In practice, the standard library uses more sophisticated techniques (inheritance from indexed wrappers to handle duplicate types and empty-base optimisation). The recursive struct approach is good enough for interview discussions.

---

### Q7. What is `std::index_sequence` and how do you use it to iterate over a tuple?

**Answer:**

`std::index_sequence<0, 1, 2, ...N-1>` is a compile-time sequence of integer indices, used to expand template operations over tuple elements:

```cpp
#include <tuple>
#include <utility>
#include <functional>

// Apply a function to each element of a tuple
template<typename Tuple, typename F, std::size_t... Is>
void for_each_impl(Tuple& t, F&& f, std::index_sequence<Is...>) {
    (f(std::get<Is>(t)), ...);   // fold: call f with each element
}

template<typename Tuple, typename F>
void for_each(Tuple& t, F&& f) {
    for_each_impl(t, std::forward<F>(f),
                  std::make_index_sequence<std::tuple_size_v<Tuple>>{});
}

auto tup = std::make_tuple(1, 2.5, std::string("hi"));
for_each(tup, [](const auto& v) { std::cout << v << ' '; });
// Output: 1 2.5 hi

// std::apply: call f with all tuple elements as arguments
std::apply([](auto... args){ (std::cout << ... << args); }, tup);
```

---

### Q8. How do you implement `std::apply` using index_sequence?

**Answer:**

```cpp
// Implementation of std::apply
template<typename F, typename Tuple, std::size_t... Is>
decltype(auto) apply_impl(F&& f, Tuple&& t, std::index_sequence<Is...>) {
    return std::invoke(std::forward<F>(f),
                       std::get<Is>(std::forward<Tuple>(t))...);
}

template<typename F, typename Tuple>
decltype(auto) my_apply(F&& f, Tuple&& t) {
    using Indices = std::make_index_sequence<
        std::tuple_size_v<std::remove_reference_t<Tuple>>>;
    return apply_impl(std::forward<F>(f), std::forward<Tuple>(t), Indices{});
}

// Usage
auto args = std::make_tuple(1, 2, 3);
int result = my_apply([](int a, int b, int c){ return a + b + c; }, args);
assert(result == 6);
```

This technique is the basis for runtime dispatch of type-erased callables and for converting tuple arguments into function calls in generic frameworks.

---

### Q9. How do you use variadic templates to implement a type-safe `printf`?

**Answer:**

```cpp
#include <cstdio>
#include <stdexcept>

// Type-safe printf: checks format specifiers against argument types at compile time
void safe_printf(const char* fmt) {
    while (*fmt) {
        if (*fmt == '%' && *(fmt+1) != '%')
            throw std::runtime_error("too few arguments");
        std::putchar(*fmt++);
    }
}

template<typename T, typename... Ts>
void safe_printf(const char* fmt, T value, Ts... rest) {
    while (*fmt) {
        if (*fmt == '%') {
            if (*(fmt+1) == '%') { std::putchar('%'); fmt += 2; continue; }
            // In a real implementation: check *fmt against T's expected specifier
            // Here we just format
            if constexpr (std::is_integral_v<T>)        std::printf("%lld", (long long)value);
            else if constexpr (std::is_floating_point_v<T>) std::printf("%g", (double)value);
            else                                          std::printf("%s", value);
            ++fmt;
            return safe_printf(fmt, rest...);
        }
        std::putchar(*fmt++);
    }
    if constexpr (sizeof...(rest) > 0)
        throw std::runtime_error("too many arguments");
}

// Usage
safe_printf("Value: %, pi: %\n", 42, 3.14);
```

---

### Q10. What is the pattern for constructing objects from a parameter pack without recursion?

**Answer:**

Before C++17 fold expressions, many patterns required recursive template metaprogramming. C++17 provides cleaner alternatives:

```cpp
// OLD: recursive approach to build a vector from pack
template<typename T>
void fill_vec(std::vector<T>&) {}  // base case

template<typename T, typename First, typename... Rest>
void fill_vec(std::vector<T>& v, First&& first, Rest&&... rest) {
    v.push_back(std::forward<First>(first));
    fill_vec(v, std::forward<Rest>(rest)...);
}

// NEW: brace-initialiser pack expansion (C++11+)
template<typename T, typename... Args>
std::vector<T> make_vector(Args&&... args) {
    return {std::forward<Args>(args)...};  // direct pack expansion
}

// NEW: fold with push_back (C++17)
template<typename T, typename... Args>
std::vector<T> make_vector_fold(Args&&... args) {
    std::vector<T> v;
    v.reserve(sizeof...(args));
    (v.push_back(std::forward<Args>(args)), ...);  // fold over comma operator
    return v;
}
```

---

## Tier 3 — Advanced

### Q11. Implement a compile-time type list and operations on it.

**Answer:**

```cpp
// Type list wrapper
template<typename... Ts>
struct TypeList {
    static constexpr std::size_t size = sizeof...(Ts);
};

// Concat two type lists
template<typename L1, typename L2>
struct Concat;

template<typename... Ts, typename... Us>
struct Concat<TypeList<Ts...>, TypeList<Us...>> {
    using type = TypeList<Ts..., Us...>;
};

// Get Nth type
template<std::size_t N, typename List>
struct TypeAt;

template<std::size_t N, typename Head, typename... Tail>
struct TypeAt<N, TypeList<Head, Tail...>> {
    using type = typename TypeAt<N-1, TypeList<Tail...>>::type;
};

template<typename Head, typename... Tail>
struct TypeAt<0, TypeList<Head, Tail...>> {
    using type = Head;
};

// Filter: keep types satisfying a predicate
template<template<typename> class Pred, typename List>
struct Filter;

template<template<typename> class Pred>
struct Filter<Pred, TypeList<>> {
    using type = TypeList<>;
};

template<template<typename> class Pred, typename Head, typename... Tail>
struct Filter<Pred, TypeList<Head, Tail...>> {
    using FilteredTail = typename Filter<Pred, TypeList<Tail...>>::type;
    using type = std::conditional_t<
        Pred<Head>::value,
        typename Concat<TypeList<Head>, FilteredTail>::type,
        FilteredTail
    >;
};

// Usage
using All      = TypeList<int, double, char, float>;
using Filtered = Filter<std::is_integral, All>::type;
// Filtered = TypeList<int, char>

using T0 = TypeAt<0, All>::type;   // int
using T2 = TypeAt<2, All>::type;   // char
```

---

### Q12. How do you expand a pack into a function call with a different order or transformation?

**Answer:**

Pack expansion applies the same pattern to each element. To transform elements, use a helper expression:

```cpp
// Negate each argument
template<typename... Ts>
auto negate_all(Ts... args) {
    return std::make_tuple(-args...);
    // Expands: std::make_tuple(-arg0, -arg1, -arg2)
}

// Apply an index-based transformation
template<typename Tuple, typename F, std::size_t... Is>
auto transform_tuple_impl(Tuple& t, F f, std::index_sequence<Is...>) {
    return std::make_tuple(f(Is, std::get<Is>(t))...);
}

template<typename Tuple, typename F>
auto transform_tuple(Tuple& t, F f) {
    using Seq = std::make_index_sequence<std::tuple_size_v<Tuple>>;
    return transform_tuple_impl(t, f, Seq{});
}

auto tup = std::make_tuple(10, 20, 30);
// Return each element * its index
auto result = transform_tuple(tup, [](std::size_t idx, int v){ return (int)idx * v; });
// result = tuple(0*10, 1*20, 2*30) = (0, 20, 60)
```

---

### Q13. What is the `std::integer_sequence` pattern and how is it used for compile-time loops?

**Answer:**

`std::integer_sequence<T, Is...>` is a compile-time sequence of integers. It enables "compile-time for loops" by expanding over the indices:

```cpp
// Compute sum of squares at compile time using index_sequence
template<std::size_t... Is>
constexpr int sum_of_squares(std::index_sequence<Is...>) {
    return ((Is * Is) + ...);   // fold: 0*0 + 1*1 + 2*2 + ...
}

constexpr int s = sum_of_squares(std::make_index_sequence<5>{});
// s = 0 + 1 + 4 + 9 + 16 = 30

// Create a compile-time table (array) using pack expansion
template<std::size_t... Is>
constexpr auto make_table(std::index_sequence<Is...>) {
    return std::array<int, sizeof...(Is)>{(Is * Is)...};
}

constexpr auto table = make_table(std::make_index_sequence<10>{});
// table = {0, 1, 4, 9, 16, 25, 36, 49, 64, 81}
```

---

### Q14. What is a parameter pack that contains a mix of types and values?

**Answer:**

C++17 `auto` non-type parameters allow a single pack to hold values of heterogeneous types:

```cpp
// C++17: auto non-type parameter pack
template<auto... Values>
struct ValueList {
    static constexpr std::size_t size = sizeof...(Values);
};

using V = ValueList<1, 2.5, 'A', true>;
// Values... = {int(1), double(2.5), char('A'), bool(true)}

// Sum heterogeneous values
template<auto... Vs>
constexpr auto sum_values() { return (Vs + ...); }

constexpr auto s = sum_values<1, 2, 3>();      // int: 6
constexpr auto f = sum_values<1.0, 2.0, 0.5>(); // double: 3.5
```

---

### Q15. How do fold expressions interact with short-circuit operators?

**Answer:**

Logical operators (`&&`, `||`) preserve short-circuit semantics in fold expressions:

```cpp
// all_of: short-circuits on first false
template<typename... Bools>
bool all_of(Bools... bs) { return (bs && ...); }

// all_of(true, false, expr) — expr is NOT evaluated (short-circuit)

// any_of: short-circuits on first true
template<typename... Bools>
bool any_of(Bools... bs) { return (bs || ...); }

// With predicates on a pack:
template<typename T, typename... Predicates>
bool satisfies_all(T& v, Predicates&&... preds) {
    return (preds(v) && ...);
}

// satisfies_all stops at first false predicate
satisfies_all(42,
    [](int x){ return x > 0; },      // evaluated, true
    [](int x){ return x < 100; },    // evaluated, true
    [](int x){ return x % 2 == 0; }  // evaluated, true
);
```

The comma-fold `(expr, ...)` does **not** short-circuit — every element is evaluated. Use `(expr && ...)` when short-circuiting is needed.

---

## Summary Reference

| Feature | Syntax | Since |
|---|---|---|
| Type parameter pack | `typename... Ts` | C++11 |
| Non-type parameter pack | `int... Ns`, `auto... Vs` | C++11 / C++17 |
| Pack size | `sizeof...(Ts)` | C++11 |
| Pack expansion | `Ts...`, `f(args)...` | C++11 |
| Recursive decomposition | `Head, Tail...` | C++11 |
| Left fold | `(... op pack)` | C++17 |
| Right fold | `(pack op ...)` | C++17 |
| Fold with init | `(init op ... op pack)` | C++17 |
| `std::index_sequence` | `std::make_index_sequence<N>` | C++14 |
| Inheriting functions | `using Bases::operator()...` | C++17 |

**Common patterns:**
- `(f(args), ...)` — call f for each arg (no result)
- `(result op ... op args)` — accumulate
- `std::get<Is>(tuple)...` — expand tuple into function args
- `std::index_sequence` — compile-time iteration over indices
- `TypeList<Ts...>` — compile-time type container for metaprogramming
