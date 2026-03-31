# auto and decltype

## Overview

`auto` and `decltype` are the two primary type deduction mechanisms added in C++11. Together with `decltype(auto)`, trailing return types, structured bindings, and class template argument deduction (CTAD), they underpin modern C++ style. This file covers deduction rules, edge cases, and the interview questions that separate C++ practitioners from those who have merely used the features.

---

## Tier 1 — Fundamentals

### Q1. How does `auto` deduce types?

**Answer:**

`auto` type deduction follows the same rules as template argument deduction. Think of `auto x = expr;` as if you wrote:

```cpp
template<typename T>
void f(T x);
f(expr);
```

The deduced type `T` becomes the type of `x`.

Key consequences:

1. **References are stripped:** `auto` deduces the underlying type, not a reference.
2. **Top-level `const`/`volatile` are stripped.**
3. **Arrays and functions decay** to pointers.

```cpp
int  x = 5;
int& r = x;

auto a = x;    // int        (not int&)
auto b = r;    // int        (reference stripped)
auto c = &x;   // int*
auto d = 42;   // int

const int ci = 5;
auto e = ci;   // int        (const stripped)
auto& f = ci;  // const int& (const preserved because f is a reference)
```

---

### Q2. How do you preserve const and reference qualifiers with `auto`?

**Answer:**

Qualify the `auto` explicitly:

```cpp
int x = 5;
const int cx = 5;

auto        a = cx;    // int           -- const stripped
const auto  b = cx;    // const int
auto&       c = cx;    // const int&    -- const preserved via reference
const auto& d = cx;    // const int&
auto&&      e = cx;    // const int&    -- forwarding reference deduces const int&
auto&&      f = 42;    // int&&         -- forwarding reference deduces int&&
```

---

### Q3. What is `decltype` and how does it differ from `auto`?

**Answer:**

`decltype(expr)` deduces the **declared type** of an expression without stripping qualifiers or decaying arrays:

| Expression `e` | `auto x = e` | `decltype(e)` |
|---|---|---|
| `int x` | `int` | `int` |
| `int& r` | `int` | `int&` |
| `const int& cr` | `int` | `const int&` |
| `int arr[5]` | `int*` (decayed) | `int[5]` |
| `func()` (returns `int&`) | `int` | `int&` |

```cpp
int x = 5;
int& r = x;

auto        a = r;         // int    -- strips reference
decltype(r) b = r;         // int&   -- exact type preserved

const int ci = 5;
auto         c = ci;       // int    -- strips const
decltype(ci) d = ci;       // const int
```

`decltype` is essential for generic code that must preserve exact return types.

---

### Q4. What are the two forms of `decltype` and when does the parenthesised form differ?

**Answer:**

`decltype` has two distinct behaviours:

1. **`decltype(entity)`** — applied to an unparenthesised variable name or member: yields the **declared type** of that entity.
2. **`decltype(expression)`** — applied to any other expression: yields the type according to the expression's value category.

Value category rules for the expression form:
- prvalue gives `T`
- lvalue gives `T&`
- xvalue gives `T&&`

```cpp
int x = 5;

decltype(x)    // int      -- entity form: declared type
decltype((x))  // int&     -- expression form: x is an lvalue, so int&

// Warning: the extra parentheses around a local variable in a
// decltype trailing return can accidentally return a dangling reference:
decltype(auto) h() {
    int local = 42;
    return (local);   // decltype((local)) = int& -- DANGLING reference!
}
```

---

### Q5. What is `decltype(auto)` and when should you use it?

**Answer:**

`decltype(auto)` deduces the type using `decltype` rules (preserving references and const) rather than `auto` rules (stripping them). It is used when you want to perfectly forward the return type of another expression:

```cpp
// auto return: always strips references
auto get_a(std::vector<int>& v, int i) {
    return v[i];   // returns int (copy), not int&
}

// decltype(auto): preserves reference
decltype(auto) get_b(std::vector<int>& v, int i) {
    return v[i];   // returns int& (reference into vector)
}

// In a generic wrapper -- forwarding the exact return type of func(args)
template<typename F, typename... Args>
decltype(auto) call(F&& f, Args&&... args) {
    return std::forward<F>(f)(std::forward<Args>(args)...);
}
```

**Common mistake:** Using `decltype(auto)` with a parenthesised return — parenthesised variable is an lvalue expression, so `decltype((local))` is `T&`, yielding a dangling reference.

---

## Tier 2 — Intermediate

### Q6. How does `auto` interact with initializer lists?

**Answer:**

This is a well-known inconsistency between `auto` and template argument deduction:

```cpp
auto a = {1, 2, 3};   // std::initializer_list<int>  -- SPECIAL RULE
auto b = 42;          // int
auto c{42};           // int (C++17: single-element direct-list-init deduces T)

// Template does NOT deduce initializer_list from braced-init:
template<typename T> void f(T x);
f({1, 2, 3});         // ERROR: cannot deduce T from {1,2,3}

// So auto and template deduction diverge for brace-initialised lists
```

Since C++17:
- `auto x = {1};` deduces `std::initializer_list<int>`.
- `auto x{1};` deduces `int`.
- `auto x{1, 2};` is an error (direct-list-init with multiple elements).

---

### Q7. What is a trailing return type and when is it necessary?

**Answer:**

A trailing return type (`-> type` after the parameter list) allows the return type to reference parameter names:

```cpp
// Leading return type: parameters not yet in scope at the point of the return type
template<typename T, typename U>
T add(T a, U b) { return a + b; }   // forces return to T, losing precision

// Trailing return type: a and b are in scope
template<typename T, typename U>
auto add(T a, U b) -> decltype(a + b) { return a + b; }
// Returns the natural type of a + b (e.g., int+double -> double)
```

In C++14 and later, `decltype(auto)` or plain deduced return types (just `auto`) remove the need for explicit trailing types in most cases:

```cpp
// C++14: return type deduced from body
template<typename T, typename U>
auto add(T a, U b) { return a + b; }  // same effect, cleaner syntax
```

Trailing return types are still required when the return type name exists only after a `::` scope resolution, or for disambiguation in complex template scenarios.

---

### Q8. How does `auto` work for range-based for loops?

**Answer:**

The range-for loop `for (auto x : container)` creates a **copy** of each element:

```cpp
std::vector<std::string> v = {"hello", "world"};
for (auto s : v)      // copies each string
    s += "!";         // modifies copy, not v
// v is unchanged

for (auto& s : v)     // reference -- modifies in place
    s += "!";
// v is now {"hello!", "world!"}

for (const auto& s : v)  // const reference -- read-only, avoids copy
    std::cout << s;

for (auto&& s : v)    // forwarding reference -- binds to lvalue or rvalue elements
    std::cout << s;   // most generic choice for read-only
```

**Rule of thumb:** Use `const auto&` for read-only iteration. Use `auto&` for modifying elements. Use `auto` only for cheap-to-copy types like `int` or `char`.

---

### Q9. What are structured bindings (C++17) and how does `auto` apply to them?

**Answer:**

Structured bindings decompose arrays, pairs, tuples, and aggregate structs:

```cpp
// Pair
auto [key, value] = std::pair<int, std::string>{1, "one"};
// key is int, value is std::string (copies)

// Tuple
auto [a, b, c] = std::make_tuple(1, 2.0, "three");

// Array
int arr[3] = {10, 20, 30};
auto [x, y, z] = arr;   // x, y, z are copies

// Map iteration
std::map<std::string, int> m = {{"a", 1}, {"b", 2}};
for (const auto& [k, v] : m)
    std::cout << k << "=" << v << '\n';

// Aggregate struct
struct Point { int x, y; };
Point p{3, 4};
auto& [rx, ry] = p;     // references into p
rx = 99;                 // modifies p.x
```

The binding qualifier (`auto`, `auto&`, `const auto&`, `auto&&`) applies to the **entire** binding, not individually to each name. Under the hood, a hidden variable `e` is created first, then the names are bound as references into `e`.

---

### Q10. What is Class Template Argument Deduction (CTAD) and how does it relate to `auto`?

**Answer:**

Before C++17, you had to explicitly specify template arguments when constructing class templates:

```cpp
std::pair<int, std::string> p(1, "hello");     // C++14
std::pair p(1, "hello");                       // C++17 CTAD
```

CTAD uses **deduction guides** (explicit or implicit) to infer template arguments from constructor arguments:

```cpp
// std::pair's implicit deduction guide deduces pair<int, const char*>
auto p = std::pair(42, "world");
auto v = std::vector{1, 2, 3};     // vector<int>
auto l = std::lock_guard(mtx);     // lock_guard<std::mutex>

// Custom class with explicit deduction guide
template<typename T>
struct Wrapper {
    T value;
    Wrapper(T v) : value(v) {}
};
// Implicit guide generated: Wrapper(T) -> Wrapper<T>
Wrapper w{42};   // Wrapper<int>

// Explicit guide (needed when constructor args don't directly reveal T)
template<typename Iter>
struct Range {
    Iter begin_, end_;
    Range(Iter b, Iter e) : begin_(b), end_(e) {}
};
template<typename Iter>
Range(Iter, Iter) -> Range<Iter>;

std::vector<int> nums = {1,2,3};
Range r(nums.begin(), nums.end());   // Range<std::vector<int>::iterator>
```

---

### Q11. How does `auto` interact with `const` references to temporaries?

**Answer:**

`const T&` and `auto&&` extend the lifetime of a temporary to match the reference's scope:

```cpp
const auto& ref = std::string("hello");   // lifetime extended to ref's scope
auto&&      fwd = std::string("hello");   // also extends lifetime (forwarding ref)

// SAFE: ref and fwd are still valid here
std::cout << ref << fwd;
```

However, `auto&` (non-const lvalue reference) cannot bind to a temporary:

```cpp
// auto& r = std::string("hello");   // ERROR: cannot bind non-const ref to temp
```

This matters in range-based for when the range expression returns a temporary:

```cpp
// DANGLING risk: if get_vec() returns by value, the temporary is destroyed
// after the init clause of the for loop, leaving dangling references.
// for (auto& x : get_vec()) { ... }  // potentially dangling

// SAFE: materialise the range first
auto vec = get_vec();
for (auto& x : vec) { ... }
```

C++23 range-for range-init solves this: `for (auto vec = get_vec(); auto& x : vec) { ... }`.

---

### Q12. What is `auto` return type deduction for functions?

**Answer:**

C++14 allows functions to deduce their return type from the body:

```cpp
auto square(int x) { return x * x; }   // deduced: int

// Multiple return statements must agree on type
auto ambiguous(bool b) {
    if (b) return 1;       // deduces int
    return 2.0;            // ERROR: int vs double incompatible
}

// Fix: be explicit or ensure uniform type
auto fixed(bool b) -> double {
    if (b) return 1;       // int implicitly converted to double
    return 2.0;
}
```

For recursive functions, the return type must be deducible from a return statement reached before the recursive call:

```cpp
auto fib(int n) {
    if (n <= 1) return n;           // first return: deduced int
    return fib(n-1) + fib(n-2);    // OK: return type already known
}
```

`decltype(auto)` as a return type preserves reference/const — see Q5.

---

## Tier 3 — Advanced

### Q13. How does `auto` interact with proxy objects (e.g., `std::vector<bool>`)?

**Answer:**

`std::vector<bool>` is a specialisation that packs bits. `operator[]` returns a **proxy object** (`std::vector<bool>::reference`), not a real `bool&`:

```cpp
std::vector<bool> vb = {true, false, true};

auto x = vb[0];   // x is vector<bool>::reference -- NOT bool!
x = false;        // modifies vb[0] -- surprising side effect

bool y = vb[0];   // y is bool -- safe, explicit copy
```

This is the classic `auto` trap with proxy types. Prefer explicit types or `static_cast`:

```cpp
bool safe = static_cast<bool>(vb[0]);
const bool also_safe = vb[0];
```

Other proxy types encountered in practice: Eigen matrix expressions, range view elements, `std::bitset::reference`, smart reference wrappers in embedded libraries.

---

### Q14. How does `decltype(auto)` enable perfect-forwarding wrappers?

**Answer:**

```cpp
#include <type_traits>
#include <utility>

// Wrapper that transparently forwards return type (value, lvalue-ref, or rvalue-ref)
template<typename F, typename... Args>
decltype(auto) transparent_call(F&& f, Args&&... args) {
    return std::forward<F>(f)(std::forward<Args>(args)...);
}

int x = 42;
auto get_ref  = [&]() -> int& { return x; };
auto get_copy = [&]() -> int  { return x; };

decltype(auto) r1 = transparent_call(get_ref);    // int& -- reference preserved
decltype(auto) r2 = transparent_call(get_copy);   // int  -- copy preserved

// Without decltype(auto):
// auto r1 = transparent_call(get_ref);   // int -- reference silently dropped!
```

---

### Q15. What does the following code output, and why?

```cpp
#include <iostream>

int main() {
    int x = 5;
    const int& cr = x;

    auto         a = cr;   // (1)
    auto&        b = cr;   // (2)
    decltype(cr) c = cr;   // (3)
    decltype(x)  d = x;    // (4)
    decltype((x)) e = x;   // (5)

    a = 10;   // (6)
    // b = 10;   // (7) -- compile error?
    // c = 10;   // (8) -- compile error?
    d = 10;   // (9)
    e = 10;   // (10)
}
```

**Answer:**

| Variable | Deduced type | Assignable? | Explanation |
|---|---|---|---|
| `a` | `int` | Yes (6 OK) | `auto` strips top-level const and ref |
| `b` | `const int&` | No (7 error) | `auto&` preserves const from `cr` |
| `c` | `const int&` | No (8 error) | `decltype(cr)` is exact declared type |
| `d` | `int` | Yes (9 OK) | `decltype(x)` entity form: declared type `int` |
| `e` | `int&` | Yes (10 OK, modifies x) | `decltype((x))` expr form: lvalue → `int&` |

Key insight: `decltype(x)` vs `decltype((x))` — the extra parentheses activate the expression form, which yields a reference because `x` is an lvalue.

---

### Q16. How does CTAD interact with inheriting constructors?

**Answer:**

CTAD does not propagate through inheritance in C++17. If a derived class inherits base class constructors, CTAD on the derived class may not work as expected:

```cpp
template<typename T>
struct Base {
    Base(T) {}
};

template<typename T>
struct Derived : Base<T> {
    using Base<T>::Base;  // inherited constructors
};

Base b(42);      // OK: deduces Base<int>
// Derived d(42);  // may fail or require explicit deduction guide in C++17/20
```

C++20 improves this but explicit deduction guides are still needed in many cases:

```cpp
template<typename T>
Derived(T) -> Derived<T>;   // explicit guide
Derived d(42);   // now works: Derived<int>
```

---

### Q17. How does `auto` improve code when iterating over complex containers?

**Answer:**

```cpp
#include <map>
#include <vector>
#include <string>

// Pre-C++11: verbose and error-prone
std::map<std::string, std::vector<int>> data;
for (std::map<std::string, std::vector<int>>::const_iterator it = data.begin();
     it != data.end(); ++it) {
    const std::string& key = it->first;
    const std::vector<int>&  val = it->second;
}

// C++11: auto simplifies
for (auto it = data.cbegin(); it != data.cend(); ++it) {
    const auto& key = it->first;
    const auto& val = it->second;
}

// C++17: structured bindings -- clearest form
for (const auto& [key, val] : data) {
    std::cout << key << ": " << val.size() << '\n';
}
```

The structured binding form is most readable and least error-prone. `auto` also avoids accidentally naming the wrong type — a common source of bugs when iterator types are long and similar-looking.

---

## Summary Reference

| Expression | Deduced type | Note |
|---|---|---|
| `auto x = expr` | `T` (no ref, no top const) | Template deduction rules |
| `auto& x = expr` | `T&` | Const preserved if expr is const |
| `const auto& x = expr` | `const T&` | Extends lifetime of temporaries |
| `auto&& x = expr` | `T&` or `T&&` | Forwarding reference |
| `decltype(name)` | Declared type of `name` | No stripping, no decay |
| `decltype(expr)` | Value-category-dependent type | `T`, `T&`, or `T&&` |
| `decltype(auto) x = expr` | Same as `decltype(expr)` | Preserves refs and const |
| `auto` return type | Deduced from `return` stmt | Like template deduction |
| `decltype(auto)` return | Preserves ref/const of return expr | For forwarding wrappers |
| Structured binding `auto [a,b]` | Per-element, same qualifier | Qualifier applies to whole |
| CTAD `std::vector{1,2,3}` | `std::vector<int>` | C++17 deduction guides |

**Golden rules:**
1. Use `const auto&` for read-only iteration and storage.
2. Never use plain `auto` where a proxy type could surprise you (e.g., `vector<bool>`).
3. Use `decltype(auto)` in generic wrappers that must forward the exact return type.
4. Avoid extra parentheses in `decltype` unless you explicitly want the expression (reference) form.
5. CTAD simplifies construction; explicit deduction guides allow precise control when implicit guides are insufficient.
