# constexpr and Compile-Time Computation

## Overview

`constexpr` evolved from a limited feature in C++11 to a powerful compile-time computation framework in C++20 that supports dynamic allocation, virtual functions, and most of the standard library. This file covers the full evolution, the distinctions between `constexpr`, `consteval`, and `constinit`, and the interview questions that test deep understanding.

---

## Tier 1 — Fundamentals

### Q1. What does `constexpr` mean and what are its two uses?

**Answer:**

`constexpr` serves two related purposes:

1. **On a variable:** The variable is initialised at compile time and can be used as a constant expression.
2. **On a function:** The function _may_ be evaluated at compile time when called with constant-expression arguments. It _must_ be evaluated at compile time when used in a constant-expression context.

```cpp
// constexpr variable: must be initialised with a constant expression
constexpr int N = 10;
int arr[N];   // OK: N is a compile-time constant

// constexpr function: may run at compile or run time
constexpr int square(int x) { return x * x; }

constexpr int  c = square(5);  // evaluated at compile time (forced)
int            r = square(n);  // n is runtime: evaluated at run time
```

The compile-time/run-time dual nature of `constexpr` functions is what makes them different from plain inline functions and from `consteval` (which is always compile-time only).

---

### Q2. What restrictions applied to `constexpr` functions in C++11, and how have they relaxed over time?

**Answer:**

| Version | Restrictions |
|---|---|
| C++11 | Single return statement; no local variables, loops, or conditionals |
| C++14 | Local variables, loops (`for`/`while`), multiple statements, `if` allowed |
| C++17 | `if constexpr` (separate feature); lambdas can be `constexpr` |
| C++20 | `try`/`catch` blocks (limited), dynamic allocation (`new`/`delete`), virtual functions, `constexpr` containers (`std::vector`, `std::string`), `std::is_constant_evaluated()` |

```cpp
// C++11: restricted to single return
constexpr int abs11(int x) { return x < 0 ? -x : x; }

// C++14+: loops and local variables
constexpr int factorial(int n) {
    int result = 1;
    for (int i = 2; i <= n; ++i) result *= i;
    return result;
}
static_assert(factorial(6) == 720);

// C++20: dynamic allocation
constexpr std::vector<int> make_vec() {
    std::vector<int> v;
    for (int i = 0; i < 5; ++i) v.push_back(i * i);
    return v;
}
constexpr auto v = make_vec();   // C++20: evaluated at compile time
```

---

### Q3. What is `static_assert` and how does it relate to compile-time computation?

**Answer:**

`static_assert(condition, message)` produces a compile-time error if `condition` is false. It is the primary way to enforce compile-time invariants:

```cpp
template<typename T>
class Buffer {
    static_assert(std::is_trivially_copyable_v<T>,
                  "Buffer<T> requires T to be trivially copyable");
    // ...
};

// Verify constexpr computations
constexpr int fib(int n) {
    return n <= 1 ? n : fib(n-1) + fib(n-2);
}
static_assert(fib(10) == 55, "fib(10) should be 55");

// Verify type properties
static_assert(sizeof(int) == 4,      "int must be 4 bytes");
static_assert(alignof(double) == 8,  "double must be 8-byte aligned");
```

Since C++17, the message string is optional: `static_assert(condition);`.

---

### Q4. What is `if constexpr` and how does it differ from a regular `if`?

**Answer:**

`if constexpr (condition)` evaluates the condition at compile time. The discarded branch:
- Is **not instantiated** (not compiled for the current template arguments).
- May contain code that would be ill-formed for the current types — as long as it is syntactically valid (parseable).

```cpp
template<typename T>
std::string describe(T val) {
    if constexpr (std::is_integral_v<T>) {
        return "int: " + std::to_string(val);
    } else if constexpr (std::is_floating_point_v<T>) {
        return "float: " + std::to_string(val);
    } else {
        return "other: " + val.to_string();   // only compiled for T with to_string()
    }
}
```

Contrast with a regular `if`: both branches must compile for all template instantiations.

```cpp
template<typename T>
void bad(T val) {
    if (std::is_integral_v<T>)
        std::cout << val + 1;   // may fail if T doesn't support +1
    else
        val.print();            // may fail if T doesn't have print()
}
// BOTH branches must be valid for every T — compile error for some instantiations
```

---

### Q5. What is `consteval` and how does it differ from `constexpr`?

**Answer:**

`consteval` (C++20) declares an **immediate function** — it _must always_ be evaluated at compile time. Calling it with a non-constant expression is a compile error.

```cpp
constexpr int maybe_ct(int x) { return x * x; }
consteval int always_ct(int x) { return x * x; }

int n = 5;
int a = maybe_ct(n);    // OK: constexpr runs at runtime if needed
// int b = always_ct(n); // ERROR: always_ct requires a constant expression

constexpr int c = maybe_ct(5);  // compile-time
constexpr int d = always_ct(5); // compile-time (only option)
```

**Use `consteval` when:**
- A function computes a table, key, or magic constant that only makes sense at compile time.
- You want to guarantee no runtime overhead.
- You want to catch non-constant arguments as errors at the call site.

---

## Tier 2 — Intermediate

### Q6. What is `constinit` and when do you use it?

**Answer:**

`constinit` (C++20) asserts that a variable is **initialised at compile time** (constant initialisation), but unlike `constexpr`, the variable is not `const` — it can be modified at runtime.

```cpp
// constexpr: compile-time init + immutable
constexpr int limit = 100;

// constinit: compile-time init + mutable
constinit int counter = 0;   // guaranteed zero-initialised
counter = 42;                // OK: can change at runtime

// Problem constinit solves: "static initialisation order fiasco"
// constinit guarantees the initialiser runs at compile time (constant initialisation),
// avoiding undefined order-of-init for globals across translation units.
constinit std::atomic<int> global_count{0};
```

**Why it matters:** If you have a global variable whose initialiser involves non-trivial logic, it might be initialised at runtime and the order across TUs is unspecified. `constinit` enforces constant initialisation, eliminating the risk.

---

### Q7. What is `std::is_constant_evaluated()` and when do you use it?

**Answer:**

`std::is_constant_evaluated()` (C++20) returns `true` when called from within a constant expression context, `false` otherwise. It allows a single function to have an optimised compile-time implementation and a different runtime implementation:

```cpp
#include <cmath>
#include <bit>

constexpr double my_sqrt(double x) {
    if (std::is_constant_evaluated()) {
        // Compile-time: Newton-Raphson (no <cmath> available in constexpr context pre-C++26)
        double r = x;
        for (int i = 0; i < 50; ++i) r = (r + x / r) / 2.0;
        return r;
    } else {
        // Runtime: use optimised hardware instruction
        return std::sqrt(x);
    }
}

constexpr double ct_sqrt = my_sqrt(2.0);  // compile-time Newton-Raphson
double rt_sqrt = my_sqrt(2.0);            // runtime std::sqrt
```

---

### Q8. What can and cannot appear in a `constexpr` function in C++20?

**Answer:**

**Allowed in C++20 constexpr:**
- Local variables of any type that is literal or `constexpr`-constructible.
- Loops and conditionals.
- `new` and `delete` (but the allocated storage must be freed within the same evaluation).
- Virtual function calls.
- `try`/`catch` blocks (the `throw` disqualifies an evaluation; the try/catch structure itself is ok).
- Most standard library containers (`std::vector`, `std::string`, etc.) via `constexpr` allocators.
- `std::is_constant_evaluated()`.

**Still not allowed:**
- Calls to non-`constexpr` functions (unless `std::is_constant_evaluated()` is false at that point).
- `goto` statements.
- Allocation that escapes the constant expression (heap allocation visible to the runtime).
- Calling system functions (I/O, threading).

```cpp
// C++20: constexpr sort!
constexpr std::vector<int> sorted_vec() {
    std::vector<int> v = {3, 1, 4, 1, 5, 9};
    std::sort(v.begin(), v.end());
    return v;
}
constexpr auto sv = sorted_vec();
static_assert(sv[0] == 1 && sv[5] == 9);
```

---

### Q9. What is template metaprogramming (TMP) and how does it relate to `constexpr`?

**Answer:**

TMP uses templates to compute values and select types at compile time. Before `constexpr`, TMP was the only way to do compile-time computation in C++:

```cpp
// TMP style: factorial as a struct
template<unsigned N>
struct Factorial {
    static constexpr unsigned value = N * Factorial<N-1>::value;
};
template<>
struct Factorial<0> {
    static constexpr unsigned value = 1;
};

constexpr unsigned f = Factorial<6>::value;  // 720

// Modern constexpr style (C++14+): far more readable
constexpr unsigned factorial(unsigned n) {
    unsigned r = 1;
    for (unsigned i = 2; i <= n; ++i) r *= i;
    return r;
}
constexpr unsigned g = factorial(6);  // 720
```

Modern C++ prefers `constexpr` functions over TMP for value computation because they are readable, debuggable, and reusable at runtime. TMP is still valuable for **type computation** (selecting types, filtering type lists, SFINAE) where constexpr functions do not apply.

---

### Q10. How do you write a compile-time lookup table?

**Answer:**

```cpp
#include <array>
#include <cstddef>

// Generate a table of factorials at compile time
template<std::size_t N>
constexpr auto make_factorial_table() {
    std::array<long long, N> table{};
    table[0] = 1;
    for (std::size_t i = 1; i < N; ++i)
        table[i] = table[i-1] * static_cast<long long>(i);
    return table;
}

constexpr auto FACTORIAL = make_factorial_table<13>();
// FACTORIAL[6] == 720 — accessed at runtime with zero computation

// Compile-time CRC table (used in network/storage code)
constexpr auto make_crc_table() {
    std::array<uint32_t, 256> table{};
    for (uint32_t i = 0; i < 256; ++i) {
        uint32_t c = i;
        for (int j = 0; j < 8; ++j)
            c = (c & 1) ? (0xEDB88320 ^ (c >> 1)) : (c >> 1);
        table[i] = c;
    }
    return table;
}
constexpr auto CRC_TABLE = make_crc_table();
```

This is one of the most common real-world uses of `constexpr`: generating lookup tables at compile time that are then embedded in the binary as static data.

---

### Q11. What is the difference between `constexpr` and `inline` for functions?

**Answer:**

| Property | `inline` | `constexpr` |
|---|---|---|
| Compile-time evaluation | No | Yes (when possible/forced) |
| Multiple definitions | Yes (one per TU) | Yes (implicitly inline) |
| Linkage | External (ODR: identical) | External (ODR: identical) |
| Body required in header | Yes | Yes |
| Runtime callable | Yes | Yes |

`constexpr` implies `inline`. Every `constexpr` function can also be called at runtime. The primary difference is that `constexpr` enables compile-time evaluation and can appear in constant expression contexts.

---

## Tier 3 — Advanced

### Q12. Can virtual functions be `constexpr`?

**Answer:**

Yes, since C++20. Virtual `constexpr` functions can be called on objects whose dynamic type is known at compile time:

```cpp
struct Shape {
    virtual constexpr double area() const = 0;
    virtual ~Shape() = default;
};

struct Circle : Shape {
    double r;
    constexpr Circle(double radius) : r(radius) {}
    constexpr double area() const override { return 3.14159265 * r * r; }
};

struct Square : Shape {
    double s;
    constexpr Square(double side) : s(side) {}
    constexpr double area() const override { return s * s; }
};

constexpr Circle c{5.0};
constexpr double ca = c.area();   // compile-time virtual dispatch!
static_assert(ca > 78.0 && ca < 79.0);

// Dynamic dispatch at runtime still works
std::unique_ptr<Shape> shape = std::make_unique<Circle>(3.0);
double ra = shape->area();        // runtime polymorphism
```

---

### Q13. What is `std::integral_constant` and how is it used in type traits?

**Answer:**

`std::integral_constant<T, V>` is the building block for all type traits:

```cpp
template<typename T, T V>
struct integral_constant {
    static constexpr T value = V;
    using value_type = T;
    using type       = integral_constant;
    constexpr operator value_type() const noexcept { return value; }
    constexpr value_type operator()() const noexcept { return value; }
};

using true_type  = integral_constant<bool, true>;
using false_type = integral_constant<bool, false>;

// Custom type trait
template<typename T>
struct is_pointer : false_type {};

template<typename T>
struct is_pointer<T*> : true_type {};

static_assert( is_pointer<int*>::value);
static_assert(!is_pointer<int>::value);

// C++17 variable template shortcut
template<typename T>
inline constexpr bool is_pointer_v = is_pointer<T>::value;
```

The `operator()` on `integral_constant` makes it usable as a nullary callable in tag dispatch:

```cpp
template<typename T>
void process(T& x, std::true_type)  { /* integral path */ }
void process(T& x, std::false_type) { /* other path */ }

void process(T& x) {
    process(x, std::is_integral<T>{});  // tag dispatch
}
```

---

### Q14. How do you write a compile-time string and use it in a template?

**Answer:**

Since C++20, `constexpr` strings can be used in many contexts. For use as non-type template parameters, you need a wrapper:

```cpp
// C++20: non-type template parameter of class type (requires literal type)
template<std::size_t N>
struct FixedString {
    char data[N];
    constexpr FixedString(const char (&str)[N]) {
        std::copy_n(str, N, data);
    }
    constexpr bool operator==(const FixedString&) const = default;
};

// Deduction guide
template<std::size_t N>
FixedString(const char(&)[N]) -> FixedString<N>;

// Use as NTTP (C++20)
template<FixedString Name>
struct Tag {
    static constexpr const char* name() { return Name.data; }
};

using HelloTag = Tag<"hello">;
static_assert(HelloTag::name()[0] == 'h');

// Each unique string creates a unique type at compile time
using WorldTag = Tag<"world">;
static_assert(!std::is_same_v<HelloTag, WorldTag>);
```

---

### Q15. What is `constexpr` evaluation depth and how do you handle it?

**Answer:**

Compilers impose a limit on `constexpr` evaluation steps to prevent infinite loops from infinite compilation. GCC defaults to 262144 steps; Clang varies.

```cpp
constexpr int big_fib(int n) {
    int a = 0, b = 1;
    for (int i = 0; i < n; ++i) {
        int tmp = a + b;
        a = b;
        b = tmp;
    }
    return a;
}

// constexpr int f1000 = big_fib(1000);  // may exceed step limit for naive implementations
constexpr int f50 = big_fib(50);  // OK on most compilers
```

To avoid hitting the limit:
- Prefer iterative constexpr functions over recursive ones (each recursion is many steps).
- Use `std::array`-based approaches rather than linked structures.
- For deep recursive TMP, use iterative TMP or `std::index_sequence` techniques.

GCC: `--fconstexpr-steps=N` to raise the limit.
Clang: `-fconstexpr-steps=N`.

---

### Q16. How does `constexpr` interact with exceptions?

**Answer:**

In C++20, `constexpr` functions may contain `try`/`catch` blocks, but:
- **Throwing** during a constant expression evaluation makes that evaluation non-constant (it does not become a compile error automatically).
- If the result is required to be constant (e.g., `constexpr int x = f()`), then throwing causes a compile error.

```cpp
constexpr int safe_divide(int a, int b) {
    if (b == 0) throw std::domain_error("div by zero");
    return a / b;
}

constexpr int r1 = safe_divide(10, 2);  // OK: 5
// constexpr int r2 = safe_divide(10, 0); // compile error: throws in constexpr context

int n = 0;
int r3 = safe_divide(10, n);  // runtime: exception can be thrown and caught normally
```

This lets the same function serve as both a compile-time validator (where runtime exceptions are reported as compile errors) and a runtime function (where exceptions work normally).

---

### Q17. What output does the following produce?

```cpp
#include <iostream>
#include <type_traits>

constexpr int compute(int x) {
    if (std::is_constant_evaluated()) {
        return x * x;
    } else {
        std::cout << "runtime\n";
        return x + 1;
    }
}

int main() {
    constexpr int a = compute(5);  // (1)
    int n = 5;
    int b = compute(n);             // (2)
    std::cout << a << ' ' << b << '\n';
}
```

**Answer:**

```
runtime
25 6
```

- `a = compute(5)`: forced into a constant expression by `constexpr`. `is_constant_evaluated()` returns `true` → computes `5*5 = 25`. No output at runtime.
- `b = compute(n)`: `n` is a runtime variable. `is_constant_evaluated()` returns `false` → prints "runtime", returns `5+1 = 6`.

---

## Summary Reference

| Keyword | Since | Property |
|---|---|---|
| `constexpr` variable | C++11 | Compile-time init, immutable |
| `constexpr` function | C++11 | May run at compile or runtime |
| `static_assert` | C++11 | Compile-time assertion |
| `if constexpr` | C++17 | Compile-time branch selection |
| `consteval` | C++20 | Must run at compile time (immediate function) |
| `constinit` | C++20 | Compile-time init, runtime mutable |
| `is_constant_evaluated()` | C++20 | Detect compile-time context |
| constexpr `new`/`delete` | C++20 | Dynamic allocation in constexpr |
| constexpr virtual | C++20 | Virtual dispatch in constexpr |
| constexpr std::vector | C++20 | STL containers in constexpr |

**Golden rules:**
1. Prefer `constexpr` functions over TMP structs for value computation.
2. Use `consteval` when a function must never run at runtime.
3. Use `constinit` for globals that should be zero-initialised to avoid SIOF.
4. `if constexpr` replaces tag dispatch and most `enable_if` for body-level branching.
5. Lookup tables generated by `constexpr` functions are one of the most impactful real-world uses.
