# SFINAE and Concepts

## Overview

SFINAE (Substitution Failure Is Not An Error) is the mechanism that makes template overload resolution work by discarding ill-formed specialisations rather than producing errors. C++20 Concepts replace most SFINAE patterns with cleaner, more readable syntax and superior error messages. Understanding both is expected at senior C++ interviews.

---

## Tier 1 — Fundamentals

### Q1. What is SFINAE and why does it exist?

**Answer:**

When the compiler forms a function template specialisation by substituting template arguments, the resulting types or expressions may be invalid. SFINAE says: instead of a hard compile error, silently remove that specialisation from the overload candidate set.

```cpp
#include <type_traits>

// Overload A: enabled only for integral types
template<typename T>
typename std::enable_if<std::is_integral<T>::value, T>::type
double_it(T x) { return x * 2; }

// Overload B: enabled only for floating-point types
template<typename T>
typename std::enable_if<std::is_floating_point<T>::value, T>::type
double_it(T x) { return x * 2.0; }

double_it(5);    // selects A (int → integral)
double_it(3.0);  // selects B (double → floating-point)
```

Without SFINAE, the enable_if failure would be a compile error instead of a quiet discard.

**SFINAE only applies to the function signature** (return type, parameter types, template parameters). A failure inside the function body is always a hard error.

---

### Q2. How does `std::enable_if` work?

**Answer:**

```cpp
// Implementation
template<bool Condition, typename T = void>
struct enable_if {};   // primary: no 'type' member

template<typename T>
struct enable_if<true, T> {
    using type = T;    // only exists when Condition is true
};

// Helper alias (C++14)
template<bool Condition, typename T = void>
using enable_if_t = typename enable_if<Condition, T>::type;
```

When `Condition` is false, `enable_if<false>::type` does not exist. Accessing it causes a substitution failure, which (by SFINAE) silently removes the overload.

**Common placement patterns:**

```cpp
// 1. Return type
template<typename T>
std::enable_if_t<std::is_integral_v<T>, T> abs_val(T x) { ... }

// 2. Defaulted template parameter (does not pollute return type)
template<typename T,
         typename = std::enable_if_t<std::is_integral_v<T>>>
T abs_val(T x) { ... }

// 3. Non-type parameter with default (allows overloads without ambiguity)
template<typename T,
         std::enable_if_t<std::is_integral_v<T>, int> = 0>
T abs_val(T x) { ... }
```

Pattern 3 is generally preferred when you have multiple overloads because each specialisation has a different type for the non-type parameter, preventing "ambiguous default template argument" errors.

---

### Q3. What is `void_t` and how does it enable type-trait detection?

**Answer:**

`std::void_t<...>` (C++17) maps any sequence of valid types to `void`. It is used to detect whether a type has a particular member or operation:

```cpp
template<typename... Ts>
using void_t = void;

// Detect whether T has a member function 'push_back'
template<typename T, typename = void>
struct has_push_back : std::false_type {};

template<typename T>
struct has_push_back<T, void_t<decltype(std::declval<T>().push_back(std::declval<typename T::value_type>()))>>
    : std::true_type {};

static_assert( has_push_back<std::vector<int>>::value);
static_assert(!has_push_back<std::array<int,3>>::value);
```

**How it works:** The second template parameter of the primary template defaults to `void`. The specialisation attempts to form `void_t<...>`. If the inner expression is invalid, substitution fails and the primary template (false_type) is selected. If valid, `void_t<...>` = `void`, matching the specialisation (true_type).

---

### Q4. What is `std::declval` and when do you need it?

**Answer:**

`std::declval<T>()` produces a reference to `T` at compile time without constructing an object. It is usable only in unevaluated contexts (like `decltype`, `sizeof`, `noexcept`):

```cpp
// Without declval: T might not be default-constructible
// decltype(T{}.method()) would fail if T has no default ctor

// With declval: works for any T
template<typename T>
using MethodResult = decltype(std::declval<T>().method());

// In a type trait
template<typename T, typename = void>
struct has_method : std::false_type {};

template<typename T>
struct has_method<T, std::void_t<decltype(std::declval<T>().method())>>
    : std::true_type {};
```

`std::declval<T>()` returns `T&&` (and `std::declval<T&>()` returns `T&`). Using the right form matters for detecting member functions with different ref-qualifications.

---

## Tier 2 — Intermediate

### Q5. What are C++20 Concepts and how do they differ from SFINAE?

**Answer:**

A **concept** is a named compile-time boolean predicate that constrains template parameters. Concepts are:
- Defined with `concept` keyword.
- Used in `requires` clauses or as constrained placeholders.
- Enable **overloading based on constraint subsumption**.
- Produce **clear, human-readable error messages** — no cryptic substitution failure chains.

```cpp
// C++20 Concept
template<typename T>
concept Addable = requires(T a, T b) {
    { a + b } -> std::convertible_to<T>;
};

// Use in template constraint
template<Addable T>
T sum(T a, T b) { return a + b; }

sum(1, 2);      // OK
// sum("a","b"); // Error: "a" (const char*) does not satisfy Addable — clear message
```

**Comparison with SFINAE:**

| | SFINAE + enable_if | C++20 Concepts |
|---|---|---|
| Readability | Poor — intent buried | Clear — constraint is the documentation |
| Error messages | Cryptic substitution failures | Direct: "T does not satisfy Concept" |
| Overloading | Requires awkward dummy parameters | Concept subsumption handles it |
| Compile time | Can be slow (many substitution attempts) | Generally faster |

---

### Q6. How do you write a `requires` expression?

**Answer:**

A `requires` expression tests whether a set of statements is well-formed:

```cpp
// Simple requires expression: check syntax validity
template<typename T>
concept HasSize = requires(T t) {
    t.size();                             // simple requirement: must compile
};

// Type requirement: check nested type exists
template<typename T>
concept HasValueType = requires {
    typename T::value_type;
};

// Compound requirement: check expression + return type constraint
template<typename T>
concept Comparable = requires(T a, T b) {
    { a < b } -> std::convertible_to<bool>;
    { a == b } -> std::same_as<bool>;
};

// Nested requirement: check a sub-constraint
template<typename T>
concept SmallAndComparable = requires(T t) {
    requires sizeof(T) <= 8;              // nested requirement
    requires Comparable<T>;              // another concept
};
```

---

### Q7. What is concept subsumption and why is it important for overloading?

**Answer:**

Concept A **subsumes** concept B if the definition of A includes B as a sub-requirement. When multiple overloads are viable, the compiler prefers the more-constrained one (the one with a subsumption relationship).

```cpp
template<typename T>
concept Incrementable = requires(T t) { ++t; };

template<typename T>
concept RandomAccess = Incrementable<T> && requires(T t, int n) {
    t += n;      // RandomAccess is strictly more constrained than Incrementable
};

// Overloads
template<Incrementable T>
void advance(T& it, int n) {
    while (n--) ++it;   // O(n)
}

template<RandomAccess T>
void advance(T& it, int n) {
    it += n;            // O(1) — more constrained, preferred for random-access types
}

std::vector<int>::iterator v_it;
std::list<int>::iterator   l_it;

advance(v_it, 5);  // calls RandomAccess overload (vector is RandomAccess)
advance(l_it, 5);  // calls Incrementable overload (list is not RandomAccess)
```

Without subsumption (in SFINAE), this would require careful ordering or dummy parameters to avoid ambiguity.

---

### Q8. What are the four ways to use a concept to constrain a template?

**Answer:**

```cpp
template<typename T>
concept Printable = requires(T t) { std::cout << t; };

// 1. Constrained template parameter
template<Printable T>
void print(const T& x) { std::cout << x << '\n'; }

// 2. requires clause after template parameter list
template<typename T>
    requires Printable<T>
void print2(const T& x) { std::cout << x << '\n'; }

// 3. Trailing requires clause (after function signature)
template<typename T>
void print3(const T& x) requires Printable<T> { std::cout << x << '\n'; }

// 4. Abbreviated function template (C++20): auto parameter with concept
void print4(const Printable auto& x) { std::cout << x << '\n'; }
```

Form 1 and 4 are most concise. Form 2 and 3 allow more complex expressions (e.g., combining multiple concepts or compound requires).

---

### Q9. What are the standard library concepts and where are they defined?

**Answer:**

C++20 adds a rich set of concepts in `<concepts>` and other headers:

**Core language concepts (`<concepts>`):**

| Concept | Meaning |
|---|---|
| `std::same_as<T, U>` | T and U are the same type |
| `std::derived_from<D, B>` | D derives from B |
| `std::convertible_to<From, To>` | From implicitly converts to To |
| `std::integral<T>` | T is an integral type |
| `std::floating_point<T>` | T is floating-point |
| `std::default_initializable<T>` | T can be default-constructed |
| `std::copy_constructible<T>` | T has a copy constructor |
| `std::move_constructible<T>` | T has a move constructor |
| `std::copyable<T>` | Combines copy-constructible, movable, assignable |
| `std::equality_comparable<T>` | T supports == and != |
| `std::totally_ordered<T>` | T supports all comparison operators |
| `std::invocable<F, Args...>` | F is callable with Args |
| `std::regular<T>` | Default-constructible, copyable, equality-comparable |

**Range/iterator concepts (`<iterator>`, `<ranges>`):**

```cpp
std::input_iterator, std::forward_iterator, std::bidirectional_iterator,
std::random_access_iterator, std::contiguous_iterator
std::ranges::range, std::ranges::sized_range, std::ranges::contiguous_range
```

---

### Q10. How does SFINAE work with constructor templates?

**Answer:**

Constructors that take a single argument are tricky: if not constrained, they can silently hijack copy/move operations or implicit conversions:

```cpp
struct Widget {
    // Unconstrained converting constructor: would greedily match anything!
    template<typename T>
    Widget(T&& t) { /* ... */ }

    // This suppresses the copy constructor — T deduces to Widget&,
    // which is a better match than Widget(const Widget&)
};

Widget a;
Widget b = a;   // calls template ctor, NOT copy ctor!

// Fix: constrain away same-type construction
struct WidgetFixed {
    template<typename T>
        requires (!std::same_as<std::decay_t<T>, WidgetFixed>)
    WidgetFixed(T&& t) { /* ... */ }
    // Now copy/move ctors are chosen for Widget arguments
};
```

---

## Tier 3 — Advanced

### Q11. Implement a `detected_t` utility using SFINAE / void_t.

**Answer:**

`detected_t` from the Library Fundamentals TS (now in the detection idiom) checks whether an operation yields a specific type:

```cpp
#include <type_traits>

// Sentinel: substitution failure marker
struct nonesuch {
    nonesuch() = delete;
    ~nonesuch() = delete;
    nonesuch(const nonesuch&) = delete;
};

template<typename Default, typename AlwaysVoid, template<typename...> class Op, typename... Args>
struct detector {
    using value_t = std::false_type;
    using type    = Default;
};

template<typename Default, template<typename...> class Op, typename... Args>
struct detector<Default, std::void_t<Op<Args...>>, Op, Args...> {
    using value_t = std::true_type;
    using type    = Op<Args...>;
};

template<template<typename...> class Op, typename... Args>
using is_detected = typename detector<nonesuch, void, Op, Args...>::value_t;

template<template<typename...> class Op, typename... Args>
using detected_t = typename detector<nonesuch, void, Op, Args...>::type;

// Usage
template<typename T>
using begin_t = decltype(std::declval<T>().begin());

static_assert(is_detected<begin_t, std::vector<int>>::value);
static_assert(!is_detected<begin_t, int>::value);

using IterType = detected_t<begin_t, std::vector<int>>;
// IterType = std::vector<int>::iterator
```

---

### Q12. What is the requires-requires idiom and why is it sometimes necessary?

**Answer:**

A `requires requires` expression lets you check a constraint inline in a requires clause without naming a concept:

```cpp
// Inline check: has .size() returning something convertible to size_t
template<typename T>
    requires requires(T t) { { t.size() } -> std::convertible_to<std::size_t>; }
void show_size(const T& x) {
    std::cout << x.size() << '\n';
}
```

The outer `requires` is the **requires clause** (part of the template). The inner `requires(...)` is the **requires expression** (a boolean predicate). The double form is idiomatic for ad hoc inline constraints.

Named concepts are generally preferred (more readable, reusable, subsumable), but the double-requires form is useful for one-off checks or in function definitions where defining a full concept is overkill.

---

### Q13. How do you write a concept that constrains a type to be range-iterable and element-type convertible?

**Answer:**

```cpp
#include <ranges>
#include <concepts>

// Concept: T is a range whose elements are convertible to U
template<typename T, typename U>
concept RangeOf = std::ranges::range<T> &&
    std::convertible_to<std::ranges::range_value_t<T>, U>;

template<RangeOf<double> R>
double mean(const R& range) {
    double sum = 0;
    int    cnt = 0;
    for (auto v : range) { sum += v; ++cnt; }
    return cnt ? sum / cnt : 0.0;
}

std::vector<int>    ints  = {1, 2, 3, 4};
std::vector<float>  floats= {1.5f, 2.5f};
std::array<double,3> dbls  = {1.0, 2.0, 3.0};

mean(ints);    // OK: int -> double
mean(floats);  // OK: float -> double
mean(dbls);    // OK: double -> double
// mean(std::vector<std::string>{});  // Error: string not convertible to double
```

---

### Q14. Explain the difference between `std::is_same_v<T,U>` and the `std::same_as<T,U>` concept.

**Answer:**

`std::is_same_v<T,U>` is a **type trait** — a `constexpr bool` value. It can be used in `if constexpr`, `static_assert`, or `enable_if`.

`std::same_as<T,U>` is a **concept** — it participates in overload resolution, concept subsumption, and can be used in `requires` clauses directly.

```cpp
// Type trait: used in enable_if or if constexpr
template<typename T>
void f(T x) {
    if constexpr (std::is_same_v<T, int>) { /* ... */ }
}

// Concept: used in constraints, overloading, subsumption
template<typename T, typename U>
    requires std::same_as<T, U>
void g(T a, U b) { /* ... */ }
```

Additionally, `std::same_as<T, U>` is defined symmetrically — `same_as<T,U>` requires both `T == U` and `U == T` (bidirectional constraint), which matters for subsumption reasoning.

---

### Q15. When should you use SFINAE vs Concepts in new C++20 code?

**Answer:**

**Use Concepts (C++20)** for:
- All new generic code targeting C++20 or later.
- Overloading based on type properties.
- Providing meaningful error messages to users of your API.
- Any constraint that can be expressed as a named concept.

**Still use SFINAE / `enable_if` when:**
- Targeting C++17 or earlier.
- Needing compatibility with compilers that do not fully support concepts.
- Working with legacy APIs that already use SFINAE.

**Migration pattern:**

```cpp
// C++17 SFINAE style
template<typename T,
         std::enable_if_t<std::is_integral_v<T>, int> = 0>
T twice(T x) { return x * 2; }

// C++20 Concepts style
template<std::integral T>
T twice(T x) { return x * 2; }
```

The concepts version is more expressive, participates in subsumption, and gives better diagnostics. The SFINAE version is portable to C++17.

---

## Summary Reference

| Tool | Since | Use for |
|---|---|---|
| SFINAE | C++98 | Removing overloads via substitution failure |
| `enable_if` | C++11 | Conditional overload enablement |
| `void_t` | C++17 | Detecting member types / operations |
| `declval` | C++11 | Type expressions without construction |
| `if constexpr` | C++17 | Conditional code within template body |
| `concept` | C++20 | Named, composable type predicates |
| `requires` clause | C++20 | Constraint on template parameters |
| `requires` expression | C++20 | Inline validity check |
| Concept subsumption | C++20 | Automatic overload preference |

**Golden rules:**
1. Prefer `concept` + `requires` in C++20 code.
2. Use `std::enable_if_t` in the non-type parameter (`= 0` form) for multiple overloads.
3. `void_t` is the detection idiom backbone in C++17.
4. Always use `std::declval<T>()` in unevaluated contexts when T may not be default-constructible.
5. Name your constraints — anonymous inline constraints cannot be subsumed.
