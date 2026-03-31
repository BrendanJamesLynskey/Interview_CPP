# Quiz: Templates and Metaprogramming — 25 MCQ

Test your understanding of C++ template programming: function templates, class templates, SFINAE, Concepts, variadic templates, fold expressions, constexpr, type traits, CRTP, and template metaprogramming patterns. Each question has one correct answer.

---

## Instructions

Select the single best answer for each question before reading the Answer Key. These questions reflect the depth expected at senior and staff-level interviews at companies where template-heavy code is common (game engines, high-frequency trading, compilers, embedded systems).

---

## Questions

**Q1.** When is a function template instantiated?

A) When the template is first declared in a header.
B) When the compiler encounters a call that requires a specific instantiation.
C) At program startup, before `main()`.
D) Only when explicitly specialised.

---

**Q2.** What is the difference between a template parameter and a template argument?

A) They are synonyms.
B) A template parameter is the placeholder in the template definition (e.g., `T`); a template argument is the concrete type or value supplied at the call/instantiation site.
C) A template argument is the placeholder; a template parameter is the concrete type.
D) Template parameters are runtime values; template arguments are compile-time values.

---

**Q3.** What is the output?

```cpp
template<typename T>
T max_val(T a, T b) { return a > b ? a : b; }

template<>
int max_val<int>(int a, int b) { return -1; }  // explicit specialisation

std::cout << max_val(3, 4) << " " << max_val(3.0, 4.0);
```

A) `4 4`
B) `-1 4`
C) `-1 4.0`
D) Compilation error

---

**Q4.** What does SFINAE stand for and what problem does it solve?

A) Static Function Injection And Name Erasure — it renames template functions to avoid conflicts.
B) Substitution Failure Is Not An Error — it allows overload resolution to discard template instantiations that would be ill-formed without producing a hard error.
C) Simple Function Inline And New Evaluation — it inlines functions at compile time.
D) Standard Function Interface for Native API Environments — it bridges C and C++ ABIs.

---

**Q5.** What does `std::enable_if_t<condition, T>` evaluate to?

A) `T` if condition is false; nothing if true.
B) A compiler error if condition is false.
C) `T` if condition is true; a substitution failure (SFINAE'd out) if false.
D) `bool` regardless of condition.

---

**Q6.** What is the output?

```cpp
#include <type_traits>

template<typename T>
std::enable_if_t<std::is_integral_v<T>, std::string>
describe(T) { return "integral"; }

template<typename T>
std::enable_if_t<std::is_floating_point_v<T>, std::string>
describe(T) { return "float"; }

std::cout << describe(42) << " " << describe(3.14);
```

A) `integral float`
B) `float integral`
C) `integral integral`
D) Compilation error — ambiguous overload

---

**Q7.** What is a variadic template and how do you determine how many arguments it holds?

A) A template that takes a fixed number of arguments; `std::count` gives the count.
B) A template that takes zero or more template arguments; `sizeof...(Pack)` gives the count.
C) A template that accepts runtime-variable argument counts; `va_list` is used internally.
D) A template where all arguments must be the same type.

---

**Q8.** What does the following fold expression compute?

```cpp
template<typename... Ts>
auto sum(Ts... args) {
    return (... + args);
}
std::cout << sum(1, 2, 3, 4, 5);
```

A) `1`
B) `15`
C) `120` (product)
D) Compilation error

---

**Q9.** What is the difference between a left fold and a right fold?

```cpp
(... op pack)   // (1)
(pack op ...)   // (2)
```

A) (1) and (2) produce the same result for all operators.
B) (1) is `((a op b) op c) op d` (left-associative); (2) is `a op (b op (c op d))` (right-associative).
C) (1) requires an initialiser; (2) does not.
D) (2) is `((a op b) op c) op d` (left-associative); (1) is right-associative.

---

**Q10.** What concept constraint does the following require?

```cpp
template<typename T>
concept Addable = requires(T a, T b) {
    { a + b } -> std::same_as<T>;
};

template<Addable T>
T add(T a, T b) { return a + b; }
```

A) `T` must have `operator+` returning any type.
B) `T` must have `operator+` returning exactly `T`.
C) `T` must be a built-in arithmetic type.
D) `T` must be default constructible.

---

**Q11.** What does `std::void_t<...>` do in SFINAE contexts?

A) Returns `void` if all the listed types exist; causes a compilation error otherwise.
B) Maps any valid list of type expressions to `void`, enabling partial specialisation to select based on expression validity.
C) Converts any type to `void`.
D) It is a synonym for `std::monostate`.

---

**Q12.** What is `if constexpr` and how does it differ from a normal `if`?

A) `if constexpr` is evaluated at runtime but with branch prediction disabled.
B) The untaken branch of `if constexpr` is discarded at compile time and not instantiated, even if it would be ill-formed for the current template arguments.
C) `if constexpr` compiles both branches but only executes one at runtime.
D) It is a macro that expands to a `#ifdef` block.

---

**Q13.** What is the output?

```cpp
template<typename T>
void print_type() {
    if constexpr (std::is_integral_v<T>)
        std::cout << "int";
    else
        std::cout << "other";
}

print_type<int>();
print_type<double>();
```

A) `intother`
B) `intint`
C) `otherother`
D) Compilation error

---

**Q14.** How does CRTP (Curiously Recurring Template Pattern) achieve static polymorphism?

A) The base class stores a function pointer to the derived class's method.
B) The base class template is parameterised by the derived class and calls `static_cast<Derived*>(this)->method()` — resolved at compile time with no virtual dispatch.
C) The base class uses virtual functions internally but hides them from the user.
D) CRTP uses runtime type information (RTTI) to dispatch to the correct method.

---

**Q15.** What is the difference between `std::is_same<T, U>::value` and `std::is_same_v<T, U>`?

A) `is_same_v<T,U>` is true only for identical types; `is_same<T,U>::value` may ignore const/volatile.
B) `is_same_v<T,U>` is a C++17 variable template shorthand for `is_same<T,U>::value`; they are identical in meaning.
C) `is_same<T,U>::value` is a runtime check; `is_same_v<T,U>` is a compile-time check.
D) They differ for pointer types.

---

**Q16.** What does `std::declval<T>()` do and why is it used in `requires` expressions?

A) Default-constructs a `T` object at compile time.
B) Produces an expression of type `T&&` without constructing any object, allowing use of `T` in unevaluated contexts (e.g., `decltype`, `requires`) even if `T` is not constructible.
C) Casts a value to type `T` at runtime.
D) Destroys a `T` object and returns the memory to the system.

---

**Q17.** What is the output?

```cpp
template<int N>
struct Factorial {
    static constexpr int value = N * Factorial<N-1>::value;
};

template<>
struct Factorial<0> {
    static constexpr int value = 1;
};

std::cout << Factorial<5>::value;
```

A) `5`
B) `25`
C) `120`
D) Infinite recursion at compile time — compilation error

---

**Q18.** What is a type trait and how do you write one to detect if a type has a `serialize()` member?

A) Type traits are runtime checks stored in a global registry.
B) A type trait is a template struct providing a `value` or `type` member. A detection trait uses `std::void_t` and partial specialisation to check for the existence of a member.
C) Type traits are macros that expand to `static_assert`.
D) Type traits can only be written for built-in types.

---

**Q19.** What does the following code do?

```cpp
template<typename T, typename U>
struct is_same : std::false_type {};

template<typename T>
struct is_same<T, T> : std::true_type {};
```

A) Implements a runtime type-equality check.
B) Implements `std::is_same` using partial specialisation: the primary template is `false`; when both template arguments are identical, the specialisation is selected and it is `true`.
C) Causes a compilation error due to the two identical template parameters.
D) This is a full specialisation, not a partial specialisation.

---

**Q20.** What is a fold expression with an empty pack and how does it behave?

```cpp
template<typename... Ts>
bool all_true(Ts... args) {
    return (... && args);
}

all_true();  // empty pack
```

A) Compilation error — fold expressions require at least one element.
B) Returns `false` — the identity element for `&&` with zero operands.
C) Returns `true` — the identity element for `&&` with zero operands.
D) Returns `0` (int, not bool).

---

**Q21.** What is explicit template specialisation vs partial template specialisation?

A) They are the same thing.
B) Explicit (full) specialisation provides a specific implementation for one exact set of template arguments; partial specialisation provides an implementation for a subset of possible arguments (still parameterised).
C) Partial specialisation works only for function templates; full specialisation only for class templates.
D) Full specialisation is for variables; partial specialisation is for functions.

---

**Q22.** Why can't you partially specialise function templates in C++?

A) You can — partial specialisation of function templates was added in C++17.
B) The standard does not permit it; use function overloading or class template specialisation instead.
C) You can, but only with `enable_if`.
D) Because function templates cannot have default arguments.

---

**Q23.** What is the output?

```cpp
template<typename T>
struct Wrapper {
    T value;
    Wrapper(T v) : value(v) {}
    operator T() const { return value; }
};

template<typename T>
void print(Wrapper<T> w) { std::cout << "Wrapper"; }

template<typename T>
void print(T x) { std::cout << "T"; }

Wrapper<int> w{42};
print(w);
print(42);
```

A) `WrapperT`
B) `TT`
C) `WrapperWrapper`
D) Ambiguous — compilation error

---

**Q24.** What is the purpose of `std::integral_constant` and how is it used as a tag?

A) It wraps a runtime integer value in a type.
B) It wraps a compile-time integer constant as a type, enabling tag dispatch based on constant values.
C) It checks whether a type is an integer at runtime.
D) It defines a constexpr variable in a type-safe way.

---

**Q25.** What is a template template parameter?

```cpp
template<template<typename> class Container>
class Registry {
    Container<int> items_;
};
```

A) A template parameter that is itself a template — `Registry` can be instantiated with `std::vector`, `std::list`, etc.
B) A template parameter that takes two levels of type deduction.
C) A variadic template where each argument is also a template.
D) Deprecated syntax removed in C++20.

---

## Answer Key

---

**A1. B — When the compiler encounters a call requiring that instantiation.**

Function templates are not compiled until a specific instantiation is needed. The compiler generates code for `max_val<int>` the first time it sees `max_val(1, 2)`. This is why template definitions must appear in headers (not just `.cpp` files) — the definition must be visible at the point of instantiation.

*Why A is wrong:* Declaration alone does not trigger instantiation.
*Why C is wrong:* Instantiation happens at compile time when the call is seen, not at runtime startup.

---

**A2. B — Parameter is the placeholder; argument is the concrete type supplied.**

```cpp
template<typename T>    // T is the template PARAMETER
T max_val(T a, T b);

max_val<int>(1, 2);     // int is the template ARGUMENT
```
The analogy to function parameters and arguments is exact.

---

**A3. B — `-1 4`**

`max_val(3, 4)`: deduced as `max_val<int>` — the explicit specialisation for `int` is selected → returns `-1`.
`max_val(3.0, 4.0)`: deduced as `max_val<double>` — the primary template is used → returns `4.0` (printed as `4`).

Output: `-1 4`.

*Key rule:* Explicit specialisations are chosen AFTER overload resolution selects the primary template. They do not participate in overload resolution themselves.

---

**A4. B — Substitution Failure Is Not An Error.**

When the compiler tries to instantiate a function template with specific arguments, it substitutes the arguments into the function signature. If this substitution results in an invalid type or expression, it is NOT a compilation error — the overload is silently discarded. This allows multiple template overloads to coexist, each valid for different sets of types.

---

**A5. C — `T` if condition is true; SFINAE failure if false.**

`std::enable_if_t<cond, T>` is defined as:
- When `cond` is `true`: a member `type = T`, so `enable_if_t<true, T>` is `T`.
- When `cond` is `false`: no member `type`, causing substitution failure — the overload is excluded from consideration.

This is the SFINAE mechanism in action.

---

**A6. A — `integral float`**

`describe(42)`: `42` is `int`, `is_integral_v<int>` is true → first overload selected → "integral".
`describe(3.14)`: `3.14` is `double`, `is_floating_point_v<double>` is true → second overload selected → "float".

The conditions are mutually exclusive for any arithmetic type, so there is no ambiguity.

---

**A7. B — Zero or more template arguments; `sizeof...` gives the count.**

```cpp
template<typename... Ts>   // Ts is a parameter pack
void f(Ts... args) {
    constexpr auto n = sizeof...(Ts);  // number of types in pack
    constexpr auto m = sizeof...(args);  // same: number of arguments
}
```
Variadic templates are a pure compile-time feature with no connection to C-style `va_list`.

---

**A8. B — `15`**

`(... + args)` is a unary left fold over `+`: `((((1 + 2) + 3) + 4) + 5) = 15`.

---

**A9. B — (1) left-associative; (2) right-associative.**

```
(... op pack) → ((a op b) op c) op d    // left fold
(pack op ...) → a op (b op (c op d))    // right fold
```

For `+`, `-`, these give different results for non-associative operations. For `+` with integers they are equal. For `-` or string concatenation they differ. A binary fold `(init op ... op pack)` adds an explicit initial value.

---

**A10. B — `T` must have `operator+` returning exactly `T`.**

The constraint `{ a + b } -> std::same_as<T>` specifies:
1. `a + b` must be a valid expression.
2. The type of `a + b` must be exactly `T` (same type, not convertible-to).

If `int + int` returned `long`, it would NOT satisfy this concept for `T = int`.

---

**A11. B — Maps any valid type list to `void`, enabling SFINAE-based specialisation.**

`std::void_t<expr1, expr2, ...>` is defined as `void` if all the listed expressions are valid types. If any expression is invalid (e.g., accessing a non-existent member), the substitution fails and the specialisation is discarded. The primary template (with a default argument of `void`) acts as the fallback.

---

**A12. B — The untaken branch is discarded at compile time; it need not be well-formed.**

```cpp
template<typename T>
void process(T x) {
    if constexpr (std::is_integral_v<T>)
        x.to_int();   // only compiled when T is integral
    else
        x.to_float(); // only compiled when T is not integral
}
```
A regular `if` would attempt to compile both branches and fail if either is invalid for the given `T`. `if constexpr` allows type-dependent code without SFINAE.

---

**A13. A — `intother`**

- `print_type<int>()`: `is_integral_v<int>` is true → `if constexpr` branch taken → `"int"`.
- `print_type<double>()`: `is_integral_v<double>` is false → `else` branch → `"other"`.

Output: `intother`.

---

**A14. B — Base calls `static_cast<Derived*>(this)->method()`.**

```cpp
template<typename Derived>
class Base {
    void interface() {
        static_cast<Derived*>(this)->implementation();  // no vtable
    }
};
```
The derived type is known at compile time via the template parameter. The cast is safe because `Derived` inherits from `Base<Derived>`. The call is a direct function call — zero virtual dispatch overhead.

---

**A15. B — `is_same_v<T,U>` is a C++17 shorthand; they are identical in meaning.**

Variable templates (`_v` suffix) are C++17 shortcuts:
```cpp
template<typename T, typename U>
inline constexpr bool is_same_v = is_same<T, U>::value;
```
Both are `true` only when `T` and `U` are exactly the same type (including const/volatile qualifiers and references). `is_same<const int, int>::value` is `false`.

---

**A16. B — Produces `T&&` without constructing any object.**

`std::declval<T>()` is declared but never defined. It is only usable in unevaluated contexts (like `decltype`, `sizeof`, `requires`). It allows you to write:
```cpp
decltype(std::declval<T>().serialize())  // T need not be constructible
```
Without `declval`, you'd need to construct a `T` to take `decltype` — impossible for abstract classes or types without default constructors.

---

**A17. C — `120`**

The template instantiates recursively:
- `Factorial<5>::value = 5 * Factorial<4>::value`
- `Factorial<4>::value = 4 * Factorial<3>::value`
- ... down to `Factorial<0>::value = 1`

Total: `5 * 4 * 3 * 2 * 1 = 120`. This is computed entirely at compile time.

---

**A18. B — A template struct with `value` or `type`; detection uses `std::void_t`.**

```cpp
// Primary: no serialize()
template<typename T, typename = void>
struct has_serialize : std::false_type {};

// Specialisation: enabled only when T().serialize() is valid
template<typename T>
struct has_serialize<T,
    std::void_t<decltype(std::declval<T>().serialize())>>
    : std::true_type {};
```
`std::void_t` reduces the expression `T().serialize()` to `void` if valid, triggering the partial specialisation. Modern C++20: use concepts instead.

---

**A19. B — Partial specialisation; primary is false, identical-type specialisation is true.**

This is a partial specialisation because `template<typename T> struct is_same<T, T>` still has an unresolved template parameter `T`. A full (explicit) specialisation would supply all template arguments: `template<> struct is_same<int, int>`. The partial specialisation is more general — it matches any pair `(T, T)` for any `T`.

---

**A20. C — Returns `true`.**

For a unary left fold `(... && args)` with an empty pack, the C++ standard defines the identity element:
- `&&` empty pack → `true`
- `||` empty pack → `false`
- `+`  empty pack → `0`
- `*`  empty pack → `1`
- `,`  empty pack → `void()`

"All of an empty set are true" — vacuous truth.

---

**A21. B — Full specialisation is for exact arguments; partial is for a subset still parameterised.**

```cpp
// Full (explicit) specialisation: exactly <int, int>
template<>
struct Pair<int, int> { /* ... */ };

// Partial specialisation: any <T, T*> (pointer to T)
template<typename T>
struct Pair<T, T*> { /* ... */ };
```
Function templates CANNOT be partially specialised (see Q22). Class and variable templates can.

---

**A22. B — The standard does not permit partial specialisation of function templates.**

The workaround is to use overloading (for function templates) or delegate to a partially-specialised class template:

```cpp
// Instead of partial specialisation on function template, use a helper class:
template<typename T>
struct Helper { static void work(T x) { /* default */ } };

template<typename T>
struct Helper<T*> { static void work(T* x) { /* pointer version */ } };

template<typename T>
void foo(T x) { Helper<T>::work(x); }
```

This pattern is ubiquitous in the standard library internals.

---

**A23. A — `WrapperT`**

`print(w)`: `w` has type `Wrapper<int>`. The overload `print(Wrapper<T>)` is an exact match → "Wrapper".
`print(42)`: `42` is `int`. The overload `print(T x)` matches with `T = int` → "T".

Output: `WrapperT`.

The `Wrapper<int>` overload is preferred over `print(T)` for `w` because it is a more specialised match.

---

**A24. B — Wraps a compile-time constant as a type; enables tag dispatch.**

```cpp
std::integral_constant<int, 5>    // type representing the value 5
std::true_type   // integral_constant<bool, true>
std::false_type  // integral_constant<bool, false>
```

Used for tag dispatch:
```cpp
template<typename T>
void process_impl(T x, std::true_type)  { /* integral path */ }
void process_impl(T x, std::false_type) { /* non-integral path */ }

template<typename T>
void process(T x) {
    process_impl(x, std::is_integral<T>{});  // dispatch via tag type
}
```
The value is a compile-time constant embedded in the type system.

---

**A25. A — A template parameter that is itself a template.**

```cpp
template<template<typename> class Container>
class Registry {
    Container<int> items_;   // could be vector<int>, list<int>, etc.
};

Registry<std::vector> r1;  // Container = std::vector
Registry<std::list>   r2;  // Container = std::list
```

This allows writing code that is polymorphic over container types without specifying the element type in the outer template. In C++17, `template<typename> class` can be written as `template<typename> typename` (more consistent).

---

## See Also

- `03_templates_and_metaprogramming/template_basics.md`
- `03_templates_and_metaprogramming/sfinae_and_concepts.md`
- `03_templates_and_metaprogramming/variadic_templates.md`
- `03_templates_and_metaprogramming/constexpr_and_compile_time.md`
- `05_stl_and_idioms/common_idioms.md` (CRTP, type erasure)
