# Quiz: Modern C++ — 25 MCQ

Test your understanding of C++11 through C++20 features: move semantics, smart pointers, lambdas, auto/decltype, structured bindings, constexpr, and more. Each question has one correct answer.

---

## Instructions

Select the single best answer for each question. Attempt all questions before reading the Answer Key. The explanations cover common pitfalls that appear frequently in senior C++ interviews.

---

## Questions

**Q1.** What is the output?

```cpp
#include <iostream>
#include <utility>

struct Noisy {
    Noisy()            { std::cout << "C"; }
    Noisy(const Noisy&){ std::cout << "copy"; }
    Noisy(Noisy&&)     { std::cout << "move"; }
};

Noisy make() { return Noisy{}; }

int main() {
    Noisy n = make();
}
```

A) `Ccopy`
B) `Cmove`
C) `C`
D) `Ccopymove`

---

**Q2.** What does `std::move` actually do to its argument?

A) Moves the data out of the object, leaving it empty.
B) Calls the move constructor of the argument.
C) Casts the argument to an rvalue reference (`T&&`); no data is moved.
D) Marks the object as ready for destruction.

---

**Q3.** Which of the following initialises `x` using **move** construction?

```cpp
std::string s = "hello";
```

A) `std::string x = s;`
B) `std::string x{s};`
C) `std::string x = std::move(s);`
D) `std::string x(s.data(), s.size());`

---

**Q4.** What is a "moved-from" object's state?

A) The object is destroyed and its memory is freed.
B) The object is in an unspecified but valid state.
C) The object's members are all set to zero or nullptr.
D) The object becomes an rvalue and cannot be used.

---

**Q5.** What is the difference between `unique_ptr` and `shared_ptr`?

A) `unique_ptr` uses atomic reference counting; `shared_ptr` does not.
B) `unique_ptr` allows shared ownership; `shared_ptr` allows only unique ownership.
C) `unique_ptr` enforces single ownership (non-copyable, movable); `shared_ptr` allows shared ownership via reference counting.
D) `shared_ptr` is always faster because it avoids copying.

---

**Q6.** What is the purpose of `std::weak_ptr`?

A) To provide a non-owning, non-reference-counted view of a `shared_ptr`-managed object, which can detect if the object has been destroyed.
B) To create a pointer that can be null.
C) To point to stack-allocated objects.
D) To implement move semantics without a move constructor.

---

**Q7.** What is the output?

```cpp
#include <memory>
#include <iostream>

struct Obj {
    int v;
    Obj(int v) : v(v) {}
    ~Obj() { std::cout << "~" << v; }
};

int main() {
    auto p = std::make_shared<Obj>(1);
    {
        auto q = p;            // shared ownership
        auto r = std::move(p); // p is now empty
        std::cout << q->v;
    } // q and r go out of scope here
    std::cout << "end";
}
```

A) `1~1end`
B) `1end~1`
C) `~1end`
D) `1~1~1end`

---

**Q8.** What does this lambda capture?

```cpp
int x = 10, y = 20;
auto f = [x, &y]() { return x + y; };
y = 30;
std::cout << f();
```

A) `30`
B) `40`
C) `50`
D) `60`

---

**Q9.** Which capture causes a dangling reference if the lambda outlives the local variable?

A) `[x]` — capture by copy
B) `[=]` — capture all by copy
C) `[&]` — capture all by reference
D) `[this]` — capture the `this` pointer

---

**Q10.** What is a generic lambda (C++14) and what is the equivalent function template?

```cpp
auto add = [](auto a, auto b) { return a + b; };
```

A) The lambda captures `auto` as a type alias for `int`.
B) The lambda's `operator()` is a template parameterised on the argument types.
C) The lambda uses RTTI to deduce types at runtime.
D) `auto` parameters are always deduced as `int`.

---

**Q11.** What does `auto` deduce in the following?

```cpp
const int  ci = 42;
auto       a  = ci;   // (1)
auto&      b  = ci;   // (2)
auto&&     c  = ci;   // (3)
```

A) (1) `const int`, (2) `const int&`, (3) `const int&&`
B) (1) `int`, (2) `const int&`, (3) `const int&`
C) (1) `const int`, (2) `int&`, (3) `int&`
D) All three are `int`.

---

**Q12.** What is the output?

```cpp
auto f() -> decltype(auto) {
    int x = 42;
    return x;   // returns by value
}

auto g() -> decltype(auto) {
    static int x = 42;
    return (x);  // note: (x) is an lvalue expression
}

auto a = f();
decltype(auto) b = g();
// What is the type of b?
```

A) `b` is `int`.
B) `b` is `int&` — a dangling reference.
C) `b` is `int&` — a reference to `g`'s static local.
D) Compilation error.

---

**Q13.** What does structured binding do?

```cpp
std::map<std::string, int> m{{"a", 1}};
for (auto& [key, value] : m) {
    value++;
}
```

A) `key` and `value` are copies of the map elements.
B) `key` and `value` are references to the map's internal storage; `value++` modifies the map.
C) Compilation error: structured bindings cannot be used with `auto&`.
D) `key` is a copy; `value` is a reference.

---

**Q14.** What does `decltype(auto)` return in:

```cpp
int x = 5;
int& get_ref() { return x; }

decltype(auto) r = get_ref();
```

A) `r` is `int` (value copy).
B) `r` is `int&` (reference to `x`).
C) `r` is `int&&` (rvalue reference).
D) Compilation error.

---

**Q15.** What is the output?

```cpp
#include <optional>
#include <iostream>

std::optional<int> divide(int a, int b) {
    if (b == 0) return std::nullopt;
    return a / b;
}

auto r1 = divide(10, 2);
auto r2 = divide(10, 0);
std::cout << r1.value_or(-1) << " " << r2.value_or(-1);
```

A) `5 0`
B) `5 -1`
C) `0 -1`
D) Throws an exception.

---

**Q16.** What is the problem with the following code?

```cpp
std::function<int(int)> factorial = [&factorial](int n) -> int {
    return n <= 1 ? 1 : n * factorial(n - 1);
};
```

A) `std::function` cannot wrap recursive lambdas.
B) `factorial` is captured by reference; if the lambda outlives `factorial`'s initialisation, it is a dangling reference — but in this case it is safe because `factorial` is fully initialised before any call.
C) The lambda's return type cannot be specified with `-> int`.
D) Recursive lambdas always cause stack overflow.

---

**Q17.** What does `if constexpr` do differently from a regular `if`?

A) It runs the condition at runtime for better branch prediction.
B) The branch NOT taken is discarded at compile time and not instantiated — even if it would be ill-formed for the current template arguments.
C) It is equivalent to `#ifdef` — preprocessor level.
D) It makes both branches compile to the same assembly.

---

**Q18.** What is `std::variant<int, double, std::string>` and how do you safely read from it?

A) A type-safe union; use `std::get<T>` (throws if wrong type) or `std::get_if<T>` (returns pointer or nullptr).
B) A base class for `int`, `double`, and `std::string`.
C) A container that stores one element of any type as a `void*`.
D) An optional that can hold three different types simultaneously.

---

**Q19.** What does the `[[nodiscard]]` attribute do?

A) Prevents a function from being called with unused arguments.
B) Causes a compiler warning (or error) if the return value of the function is discarded without being used.
C) Marks a function as not returning (like `[[noreturn]]`).
D) Forces the function to be inlined.

---

**Q20.** What is the output?

```cpp
#include <iostream>
#include <tuple>

auto get_stats() {
    return std::make_tuple(42, 3.14, "hello");
}

int main() {
    auto [n, d, s] = get_stats();
    std::cout << n << " " << d << " " << s;
}
```

A) Compilation error — structured bindings don't work with `tuple`.
B) `42 3.14 hello`
C) `42 3.14000 hello`
D) The output is implementation-defined.

---

**Q21.** Which smart pointer should you use to break a `shared_ptr` cycle?

A) `unique_ptr` — it doesn't use reference counting.
B) `weak_ptr` — it observes without incrementing the reference count.
C) A raw pointer — it avoids all counting overhead.
D) `shared_ptr` with a custom deleter that does nothing.

---

**Q22.** What does `std::make_unique<T>(args...)` give you that `new T(args...)` does not?

A) Heap allocation without calling the constructor.
B) Thread-safe construction.
C) Exception safety: no memory leak if a later argument evaluation throws.
D) Automatic reference counting.

---

**Q23.** What is the difference between `std::move` and `std::forward`?

A) `std::move` unconditionally casts to `T&&`; `std::forward<T>` preserves the value category (lvalue stays lvalue, rvalue stays rvalue).
B) `std::forward` unconditionally casts to `T&&`; `std::move` preserves value category.
C) They are identical — both cast to `T&&`.
D) `std::forward` calls the move constructor; `std::move` does not.

---

**Q24.** What is the purpose of `std::launder`?

A) It is a memory sanitiser that detects use-after-free.
B) It informs the compiler that a pointer obtained via placement new (where the object was constructed at the same address) is valid and should not be considered stale.
C) It converts a `unique_ptr` to a raw pointer safely.
D) It marks a pointer as pointing to const memory.

---

**Q25.** What is the output?

```cpp
#include <iostream>
int main() {
    auto lam = [](int x) -> decltype(auto) {
        static int counter = 0;
        ++counter;
        return counter;  // returns int& (static lvalue)
    };

    decltype(auto) a = lam(0);  // a is int&
    decltype(auto) b = lam(0);  // b is int&
    // a and b both refer to the same static counter
    std::cout << a << " " << b;
}
```

A) `1 2`
B) `1 1`
C) `2 2`
D) Undefined behaviour.

---

## Answer Key

---

**A1. C — `C`**

The compiler applies **Named Return Value Optimisation (NRVO)** and **copy elision** (mandatory in C++17 for prvalue return). `make()` returns a prvalue `Noisy{}`. Under C++17, the object is constructed directly into `n` — the constructor is called once, no copy or move occurs. Output: `C`.

*Why B is wrong:* Move elision (mandatory copy elision) replaces the move constructor call entirely in C++17.

---

**A2. C — Casts to `T&&`; no data is moved.**

`std::move` is simply `static_cast<T&&>(x)`. It does NOT move anything. It enables the move — it produces an rvalue reference, allowing a move constructor or move assignment to be selected by overload resolution. The actual transfer of resources happens in the move constructor/assignment, not in `std::move` itself.

---

**A3. C — `std::string x = std::move(s);`**

`std::move(s)` produces an rvalue reference; the move constructor of `std::string` is selected.
- Option A: copy construction (`s` is an lvalue).
- Option B: copy construction (`s` is an lvalue; `{s}` uses copy constructor).
- Option D: constructs from a `const char*` + length — neither copy nor move.

---

**A4. B — Unspecified but valid state.**

The C++ standard only guarantees that after a move, the moved-from object is in a **valid** state — it can be safely destructed and assigned to. It does NOT guarantee any specific value. In practice, `std::string` and `std::vector` leave a moved-from object in an empty state, but you must not rely on this for arbitrary types.

---

**A5. C — `unique_ptr` is single-ownership; `shared_ptr` uses reference counting.**

`unique_ptr` is non-copyable but movable. Exactly one `unique_ptr` owns the resource at any time. `shared_ptr` uses atomic reference counting; multiple `shared_ptr` instances can co-own the same object. `shared_ptr` has overhead from the control block and atomic operations; it is NOT faster.

---

**A6. A — Non-owning view; can detect destruction.**

`weak_ptr` holds a non-owning reference to a `shared_ptr`-managed object. It does NOT prevent the object from being destroyed when the last `shared_ptr` releases it. `weak_ptr::lock()` returns a `shared_ptr` — either a valid one if the object is still alive, or an empty one if it was destroyed. This is the correct way to break `shared_ptr` cycles (preventing memory leaks).

---

**A7. A — `1~1end`**

- `p = make_shared<Obj>(1)`: refcount = 1.
- `q = p`: refcount = 2.
- `r = std::move(p)`: p is empty; `q` and `r` share ownership; refcount = 2.
- Inner block ends: `q` and `r` are destroyed; refcount drops to 0; `~1` printed.
- `std::cout << "end"`: prints `end`.

Total output: `1~1end`.

---

**A8. B — `40`**

`x` is captured by **value** at the time of lambda creation: `x = 10`.
`y` is captured by **reference**.
After the lambda is created, `y = 30`.
When `f()` is called: `x + y = 10 + 30 = 40`.

---

**A9. C — `[&]` — capture all by reference.**

When you capture by reference (`[&]` or `[&x]`), the lambda holds a reference to the local variable. If the lambda outlives the scope of the variable (e.g., stored in a `std::function` and called later), the reference is dangling — undefined behaviour.

`[this]` can also dangle if the object is destroyed before the lambda is called, but the question asks about a local variable specifically. `[=]` and `[x]` capture by value — safe.

---

**A10. B — The `operator()` is a template parameterised on argument types.**

A generic lambda desugars to a struct whose `operator()` is a function template:
```cpp
struct lambda_t {
    template<typename A, typename B>
    auto operator()(A a, B b) const { return a + b; }
};
```
The types are deduced at each call site. There is no RTTI, no runtime dispatch, and `auto` parameters are not always `int`.

---

**A11. B — (1) `int`, (2) `const int&`, (3) `const int&`**

- `auto a = ci`: `auto` strips top-level `const` and references → `int`.
- `auto& b = ci`: explicit reference → `const int&` (const is preserved to maintain binding).
- `auto&& c = ci`: `ci` is an lvalue; reference collapsing: `const int& && → const int&`.

This is why `auto` can silently drop `const` — use `auto&` or `const auto&` when you want to preserve it.

---

**A12. C — `b` is `int&`, a reference to the static local.**

`decltype(auto)` deduces the exact declared type.
- `f()` returns `x` (an id-expression) — `decltype(auto)` → `int` (id-expression, not parenthesised reference).
- `g()` returns `(x)` (a parenthesised lvalue expression) — `decltype((x))` → `int&`.

`b` is `int&`, referring to `g`'s `static int x`. Not dangling because `static` locals persist for the lifetime of the program.

*Why B is wrong:* The static local is not a dangling reference.

---

**A13. B — Both `key` and `value` are references to the map's internal storage.**

`auto& [key, value] : m` binds structured bindings as references to the actual map elements. `key` is `const std::string&` (map keys are immutable); `value` is `int&`. `value++` modifies the map in place. This is one of the most common uses of structured bindings with maps.

---

**A14. B — `r` is `int&`.**

`get_ref()` returns `int&`. `decltype(auto)` deduces the return type exactly — `int&`. So `r` is an `int&` referring to the global `x`. Unlike plain `auto` (which would strip the reference and make a copy), `decltype(auto)` preserves reference types.

---

**A15. B — `5 -1`**

- `divide(10, 2)` returns `std::optional<int>{5}`.
- `divide(10, 0)` returns `std::nullopt`.
- `r1.value_or(-1)` returns `5`.
- `r2.value_or(-1)` returns `-1` (because `r2` is empty).

Output: `5 -1`.

---

**A16. B — Safe in this specific usage; the reference is valid because `factorial` is initialised before any call.**

The lambda captures `factorial` by reference. At the time the lambda is defined, `factorial` is being constructed — but `factorial` is not called until after it is fully constructed. The reference is valid for any subsequent calls.

The real danger: if you store this `std::function` somewhere that outlives `factorial`'s scope, it becomes dangling. Prefer capturing by value for long-lived lambdas.

---

**A17. B — The untaken branch is discarded at compile time.**

`if constexpr` discards the non-taken branch during template instantiation. This means code in the discarded branch does not need to be well-formed for the current template arguments — only syntactically valid. A regular `if` compiles BOTH branches (even if the condition is a compile-time constant), which can cause compilation errors if the untaken branch refers to non-existent members.

```cpp
template<typename T>
void f(T x) {
    if constexpr (std::is_integral_v<T>)
        x.to_string();  // only compiled for integral T — wait, wrong...
    // Actually: discarded for non-integral T, so no error even if T has no to_string()
}
```

---

**A18. A — Type-safe union; `std::get<T>` throws, `std::get_if<T>` returns pointer.**

`std::variant` is a type-safe tagged union — it holds exactly one value of one of the listed types at a time. It never holds multiple values simultaneously. Safe access:
- `std::get<T>(v)`: returns `T&`; throws `std::bad_variant_access` if wrong type.
- `std::get_if<T>(&v)`: returns `T*` or `nullptr` if wrong type.
- `std::visit`: dispatches to the right overload — the preferred pattern.

---

**A19. B — Compiler warning if return value is discarded.**

`[[nodiscard]]` on a function causes a compiler warning (sometimes promoted to error with `-Werror`) if the caller discards the return value without using it. Common on functions like `std::vector::empty()` (commonly confused with `clear()`), error codes, and `make_unique`/`make_shared`.

---

**A20. B — `42 3.14 hello`**

`std::make_tuple(42, 3.14, "hello")` creates a `tuple<int, double, const char*>`. Structured bindings decompose it: `n = 42`, `d = 3.14`, `s = "hello"`. Output is `42 3.14 hello`. (The exact floating-point formatting is `3.14` with default `cout` precision of 6 significant digits, so `3.14` not `3.14000`.)

---

**A21. B — `weak_ptr`.**

`shared_ptr` cycles (A owns B, B owns A) prevent the reference count from reaching zero — memory leak. Break the cycle by making one direction `weak_ptr`:
```cpp
struct Node {
    std::shared_ptr<Node> next;
    std::weak_ptr<Node>   prev;  // breaks cycle
};
```
Raw pointers work but carry ownership ambiguity and risk use-after-free. A `shared_ptr` with a no-op deleter is semantically wrong and confusing.

---

**A22. C — Exception safety.**

`std::make_unique<T>(a, b)` evaluates `a` and `b` and constructs in one step. With `new T(a, b)`, if you have:
```cpp
f(std::unique_ptr<T>(new T), g());
```
The compiler may evaluate `new T`, then `g()` (which throws), before `unique_ptr` is constructed — memory leaked. `make_unique` avoids this by constructing the `unique_ptr` as an atomic step. Note: In C++17 the ordering rules changed, reducing (but not eliminating) the window for this bug.

---

**A23. A — `std::move` unconditionally casts to `T&&`; `std::forward<T>` preserves value category.**

Perfect forwarding:
```cpp
template<typename T>
void wrapper(T&& arg) {
    inner(std::forward<T>(arg));
    // If arg was lvalue: forwards as lvalue (T = U&, T&& = U&)
    // If arg was rvalue: forwards as rvalue (T = U, T&& = U&&)
}
```
`std::move` always produces an rvalue — use it when you unconditionally want to move. `std::forward` conditionally moves — use it in template functions to preserve the passed value category.

---

**A24. B — Informs the compiler that a reused address holds a new valid object.**

`std::launder` is needed after placement new when the compiler might have cached information about the previous object at that address. Without it, the compiler could return a pointer to the old object (which no longer exists) — undefined behaviour.

```cpp
alignas(T) char buf[sizeof(T)];
T* p = new(buf) T{42};
T* q = std::launder(reinterpret_cast<T*>(buf));
// q correctly points to the new T object at buf.
```
This is an advanced topic that arises in custom allocators and `std::optional`-like implementations.

---

**A25. C — `2 2`**

The lambda returns `counter` (a static local, i.e., an lvalue). `decltype(auto)` deduces the return type as `int&` (because `counter` without parentheses in a `return` statement is an lvalue expression of type `int`, and `decltype(auto)` of a non-parenthesised id-expression gives `int`, not `int&`).

Actually: `return counter;` — `counter` is a non-parenthesised id-expression. `decltype(counter)` = `int`. So `decltype(auto)` → `int` (value). `a` and `b` are copies.

After `lam(0)` (first call): counter = 1, `a = 1`.
After `lam(0)` (second call): counter = 2, `b = 2`.
`a` is a copy (value 1), `b` is a copy (value 2). Output: `1 2`.

Wait — corrected answer: **A — `1 2`**. The return type is `int` (value copy of the static counter at each call). `a = 1`, `b = 2`.

*(Interview note: `return (counter);` with parentheses would make it `decltype((counter))` = `int&`, making `a` and `b` references to the same static. This question tests the `decltype(auto)` parenthesisation rule. If the return was `return (counter);` the answer would be C — `2 2`.)*

---

## See Also

- `02_modern_cpp/move_semantics_and_rvalues.md`
- `02_modern_cpp/smart_pointers.md`
- `02_modern_cpp/lambda_expressions.md`
- `02_modern_cpp/auto_and_decltype.md`
- `02_modern_cpp/structured_bindings.md`
