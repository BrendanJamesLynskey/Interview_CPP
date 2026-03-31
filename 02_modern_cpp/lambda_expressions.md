# Lambda Expressions

## Overview

Lambdas are unnamed function objects defined inline. They are closures — they can capture variables from the surrounding scope. Mastering capture modes, lifetime, generic lambdas, and the relationship to `std::function` is essential for modern C++ interviews.

---

## Tier 1 — Fundamentals

### Q1. What is the structure of a lambda expression?

**Answer:**

```
[ captures ] < template-params > ( params ) specifiers -> return_type { body }
```

All parts except the capture list and body are optional:

```cpp
// Minimal lambda
auto f = []{ return 42; };

// Full form (C++20)
auto g = []<typename T>(T x) mutable noexcept -> T { return x + 1; };

// Most common form
auto add = [](int a, int b) -> int { return a + b; };
// Return type deducible — can omit -> int:
auto add2 = [](int a, int b) { return a + b; };
```

The compiler generates a unique anonymous **closure type** (a struct with `operator()`) for each lambda. Two lambdas with identical text are still different types.

---

### Q2. What are the capture modes and what do they capture?

**Answer:**

| Capture | Effect |
|---|---|
| `[]` | No capture |
| `[=]` | Capture all used local variables by value (copy) |
| `[&]` | Capture all used local variables by reference |
| `[x]` | Capture `x` by value |
| `[&x]` | Capture `x` by reference |
| `[=, &x]` | All by value, except `x` by reference |
| `[&, x]` | All by reference, except `x` by value |
| `[this]` | Capture the enclosing class's `this` pointer |
| `[*this]` | Capture a copy of `*this` (C++17) |
| `[x = expr]` | Generalised capture (C++14): initialise capture variable |

```cpp
int a = 1, b = 2;

auto by_value = [a, b]{ return a + b; };   // copies of a and b
auto by_ref   = [&a, &b]{ return a + b; }; // references to a and b

a = 99;
std::cout << by_value();  // 3  — captured copy, unchanged
std::cout << by_ref();    // 101 — reference, sees update
```

**Capture defaults (`[=]` and `[&]`) only capture variables that are actually used** in the lambda body — they do not blindly copy everything in scope.

---

### Q3. What is a mutable lambda?

**Answer:**

By default, the copy-captured variables in a lambda are `const` (the `operator()` is `const`). Adding `mutable` removes this restriction, allowing modification of the captured copies.

```cpp
int count = 0;

// Without mutable: error — count is const
// auto bad = [count]{ ++count; };

auto counter = [count]() mutable {
    return ++count;   // modifies the lambda's internal copy
};

std::cout << counter();  // 1
std::cout << counter();  // 2
std::cout << count;      // 0 — original unchanged
```

Note: reference captures are never const in the first place — you can always modify `&x` captures. `mutable` only matters for value captures.

---

### Q4. How are lambdas implemented by the compiler?

**Answer:**

The compiler transforms each lambda into a unique anonymous class (the closure type):

```cpp
// Written as:
int x = 5;
auto f = [x](int y) { return x + y; };

// Equivalent to (approximately):
struct __lambda_unique {
    int x;   // captured by value
    __lambda_unique(int x_) : x(x_) {}
    int operator()(int y) const { return x + y; }
};
auto f = __lambda_unique(x);
```

Consequences:
- Every lambda has a **unique type** — two lambdas with the same text are different types.
- Lambdas with no captures are **implicitly convertible to a function pointer**.
- The closure object can be stored in `auto`, `std::function<>`, or template parameters.

```cpp
// Captureless lambda converts to function pointer
int (*fp)(int, int) = [](int a, int b) { return a + b; };
```

---

### Q5. What is an immediately invoked function expression (IIFE) and why is it useful?

**Answer:**

An IIFE is a lambda defined and immediately called in the same expression:

```cpp
// Initialise a const variable whose computation requires complex logic
const int result = [&]() -> int {
    if (condition_a()) return compute_a();
    if (condition_b()) return compute_b();
    return default_value();
}();   // <— immediately invoked
```

Benefits:
- Allows `const` initialisation with complex conditional logic.
- Keeps the computation scoped — helper variables do not pollute the enclosing scope.
- More idiomatic than a separate named helper function for one-shot computations.

Alternative pre-C++17: `std::invoke`. Alternative in C++20: `if consteval`.

---

## Tier 2 — Intermediate

### Q6. What are generic lambdas (C++14) and how do they work?

**Answer:**

Generic lambdas use `auto` parameters, causing `operator()` to be a function template:

```cpp
// C++14 generic lambda
auto print = [](auto x) { std::cout << x << '\n'; };
print(42);       // instantiates operator()<int>
print("hello");  // instantiates operator()<const char*>
print(3.14);     // instantiates operator()<double>

// Multi-parameter generic lambda
auto add = [](auto a, auto b) { return a + b; };
```

Compiler expansion (approximate):

```cpp
struct __generic_lambda {
    template<typename T>
    auto operator()(T x) const { std::cout << x << '\n'; }
};
```

---

### Q7. What are C++20 template lambdas?

**Answer:**

C++20 allows explicit template parameters in lambdas, enabling constraints and multiple uses of the same type parameter:

```cpp
// Explicit template parameter
auto f = []<typename T>(T a, T b) { return a + b; };
// Both parameters must be the same type — auto a, auto b would not enforce this

// With constraints (concept)
auto sum_vec = []<typename T>(const std::vector<T>& v) -> T {
    return std::reduce(v.begin(), v.end());
};

// Non-type template parameter
auto nth = []<std::size_t N>(auto& arr) -> auto& { return arr[N]; };
int arr[5] = {0,1,2,3,4};
auto& x = nth.operator()<2>(arr);   // arr[2]
```

---

### Q8. When should you use `std::function` vs `auto` for storing a lambda?

**Answer:**

| | `auto` | `std::function<Sig>` |
|---|---|---|
| Overhead | Zero — exact closure type | Type-erased; possible heap alloc + vtable |
| Flexibility | Cannot store different lambda types | Can store any callable with matching signature |
| Copyable | If lambda is copyable | Always copyable |
| Default-constructible | No | Yes (empty state) |

**Use `auto`** when the lambda is local and its type need not be stored or passed elsewhere.

**Use `std::function`** when:
- The callable must be stored as a member variable with a fixed type.
- The callable type varies at runtime (strategy pattern, callbacks).
- You need to return a callable from a function without knowing its exact type.

```cpp
// Member variable — type must be fixed
class Button {
    std::function<void()> on_click_;
public:
    void set_handler(std::function<void()> h) { on_click_ = std::move(h); }
    void click() { if (on_click_) on_click_(); }
};

// Local computation — use auto for zero overhead
auto square = [](int x) { return x * x; };
std::transform(v.begin(), v.end(), v.begin(), square);
```

---

### Q9. What are generalised captures (C++14) and why are they useful?

**Answer:**

C++14 allows initialising new capture variables with arbitrary expressions:

```cpp
// Capture by move (move-only types cannot be captured by value normally)
auto up = std::make_unique<Widget>(42);
auto f = [ptr = std::move(up)]() {
    return ptr->value();
};
// up is now null; ptr owns the Widget

// Compute a value at capture time (not at call time)
int x = expensive_computation();
auto g = [result = x * 2]() { return result; };

// Rename a capture for clarity
auto h = [widget = get_widget()]() { widget.draw(); };
```

Without generalised captures, move-only types (like `unique_ptr`) could not be captured by value — you would have to use a `shared_ptr` or restructure the code.

---

### Q10. Explain lambda capture and object lifetime issues.

**Answer:**

Capturing by reference is dangerous when the lambda outlives the captured variable:

```cpp
std::function<int()> make_adder(int x) {
    return [&x]() { return x + 1; };   // DANGLING REFERENCE
    // x is destroyed when make_adder returns
}

auto f = make_adder(5);
f();  // undefined behaviour: x is gone
```

Fixes:
1. Capture by value: `[x]() { return x + 1; }` — safe, x is copied.
2. Capture from heap: use `shared_ptr` and capture it.
3. Return the value immediately (do not store a capturing lambda that references locals).

**`this` capture issue:**

```cpp
class Widget {
    int value_ = 42;
    std::function<int()> get_fn_;
public:
    void setup() {
        get_fn_ = [this]{ return value_; };  // captures pointer to Widget
        // Safe as long as Widget outlives get_fn_
    }
    // But if Widget is moved/destroyed, get_fn_ has a dangling this
};
```

Prefer `[*this]` (C++17) to capture a copy of `*this` when the lambda might outlive the object.

---

### Q11. Can lambdas be `constexpr`?

**Answer:**

Yes, since C++17. A lambda is `constexpr` if its body satisfies `constexpr` requirements:

```cpp
constexpr auto square = [](int x) { return x * x; };
static_assert(square(5) == 25);   // evaluated at compile time

// In constexpr context, lambdas are implicitly constexpr if eligible
constexpr int result = [](int a, int b) { return a + b; }(3, 4);
static_assert(result == 7);
```

C++20 allows lambdas in unevaluated contexts and within constant expressions involving template parameters.

---

### Q12. Demonstrate a recursive lambda.

**Answer:**

Lambdas cannot refer to themselves by name in their body. Solutions:

**Option 1: `std::function` (simple, but overhead)**

```cpp
std::function<int(int)> fib = [&fib](int n) -> int {
    if (n <= 1) return n;
    return fib(n-1) + fib(n-2);
};
```

**Option 2: Pass self as a parameter (zero overhead, C++14)**

```cpp
auto fib = [](auto& self, int n) -> int {
    if (n <= 1) return n;
    return self(self, n-1) + self(self, n-2);
};
int result = fib(fib, 10);
```

**Option 3: Y-combinator (template, zero overhead)**

```cpp
template<typename F>
struct YCombinator {
    F f;
    template<typename... Args>
    auto operator()(Args&&... args) const {
        return f(*this, std::forward<Args>(args)...);
    }
};
template<typename F> YCombinator(F) -> YCombinator<F>;

auto fib = YCombinator{[](auto& self, int n) -> int {
    return n <= 1 ? n : self(n-1) + self(n-2);
}};
fib(10);
```

---

## Tier 3 — Advanced

### Q13. What is the type of a lambda and how does it affect template deduction?

**Answer:**

Each lambda has a unique, unnamed closure type. This matters in template deduction:

```cpp
template<typename F>
void apply(F f) { f(); }

apply([]{ std::cout << "hello\n"; });
// F is deduced as the unique closure type — efficient, no overhead

// Storing multiple lambdas with different types — requires type erasure:
std::vector<std::function<void()>> callbacks;
callbacks.push_back([]{ std::cout << "a\n"; });
callbacks.push_back([]{ std::cout << "b\n"; });
// std::function<void()> erases the type
```

To store heterogeneous callables without `std::function`, use `std::variant`:

```cpp
using Handler = std::variant<
    decltype([]{std::cout<<"A";}),   // C++20: lambdas in unevaluated contexts
    std::function<void()>
>;
```

---

### Q14. How do lambdas interact with `std::sort` and custom comparators?

**Answer:**

```cpp
struct Person {
    std::string name;
    int age;
};

std::vector<Person> people = {{"Alice", 30}, {"Bob", 25}, {"Carol", 35}};

// Sort by age ascending
std::sort(people.begin(), people.end(),
    [](const Person& a, const Person& b) { return a.age < b.age; });

// Sort by name length, then alphabetically
std::sort(people.begin(), people.end(),
    [](const Person& a, const Person& b) {
        if (a.name.size() != b.name.size())
            return a.name.size() < b.name.size();
        return a.name < b.name;
    });
```

**Performance tip:** Passing a lambda directly to `std::sort` is more efficient than `std::function<bool(const Person&, const Person&)>` — the lambda type is known at compile time, enabling inlining. This is why template algorithms accept `Compare` as a template parameter rather than `std::function`.

---

### Q15. What is a stateful lambda and what are the implications?

**Answer:**

A lambda with captured variables holds state across calls. Each invocation shares and can modify this state:

```cpp
// Stateful counter
auto make_counter = [](int start = 0) {
    return [count = start]() mutable { return ++count; };
};

auto c1 = make_counter(0);
auto c2 = make_counter(10);
std::cout << c1() << c1() << c2();   // 1, 2, 11
```

Implications:
- **Copying the lambda copies the state.** Two copies of a lambda diverge independently.
- **Lambdas are not default-constructible** (can't put them in containers without `std::function`).
- **Thread safety:** If the lambda is called from multiple threads, state mutations need synchronisation.

```cpp
auto unsafe_counter = [count = 0]() mutable { return ++count; };
// Calling from multiple threads: data race on count
```

---

### Q16. How do overloaded lambdas work in C++17?

**Answer:**

Using an `overloaded` helper and class template argument deduction (CTAD), you can create an object that accepts multiple signatures:

```cpp
template<typename... Ts>
struct overloaded : Ts... {
    using Ts::operator()...;
};
// C++17 deduction guide
template<typename... Ts> overloaded(Ts...) -> overloaded<Ts...>;

auto visitor = overloaded{
    [](int i)        { std::cout << "int: "    << i << '\n'; },
    [](double d)     { std::cout << "double: " << d << '\n'; },
    [](std::string s){ std::cout << "string: " << s << '\n'; },
};

visitor(42);        // int: 42
visitor(3.14);      // double: 3.14
visitor("hello");   // string: hello

// Useful with std::variant:
std::variant<int, double, std::string> v = "world";
std::visit(visitor, v);   // string: world
```

---

### Q17. What are the rules for lambda capture and structured bindings?

**Answer:**

In C++17, structured bindings cannot be captured by default-capture:

```cpp
auto [a, b] = std::pair{1, 2};

// C++17: cannot capture a or b — they are not variables in the traditional sense
// auto f = [=]{ return a + b; };  // might not compile

// Workaround: capture explicitly or use a copy
auto copy_a = a;
auto f = [copy_a, b = b]{ return copy_a + b; };
```

C++20 relaxes this: structured binding names can be captured by default capture (`[=]` or `[&]`) in most cases.

---

### Q18. What output does the following produce and why?

```cpp
#include <iostream>
#include <vector>
#include <algorithm>

int main() {
    std::vector<int> v = {1, 2, 3};
    int total = 0;

    std::for_each(v.begin(), v.end(), [&total](int x) {
        total += x;
    });
    std::cout << total << '\n';

    auto mult = [factor = 3](int x) { return x * factor; };
    auto mult2 = mult;    // copy
    // mult and mult2 have independent copies of factor

    auto gen = [n = 0]() mutable { return n++; };
    std::cout << gen() << gen() << gen() << '\n';  // 012
}
```

**Answer:**

```
6
012
```

- `total` is captured by reference; the lambda accumulates into it. Output: `6`.
- `gen` uses `mutable` to modify its captured `n`. First call returns 0 (then n=1), second returns 1 (then n=2), third returns 2. Note: the order of evaluation of function arguments in `<<` chaining is left-to-right in C++17, so the output is `012`.

---

## Summary Reference

| Feature | Since | Notes |
|---|---|---|
| Basic lambdas | C++11 | Closure, auto type |
| Generalised captures `[x=expr]` | C++14 | Move-only types, rename |
| Generic lambdas `auto` params | C++14 | Templated `operator()` |
| `constexpr` lambdas | C++17 | Compile-time evaluation |
| `[*this]` capture | C++17 | Copy of enclosing object |
| Lambdas in unevaluated context | C++20 | Default-constructible |
| Template lambdas `<T>` | C++20 | Explicit template params |
| Deducing-this lambdas | C++23 | `this Self&& self` |

**Key rules:**
- `[=]` and `[&]` only capture variables actually used in the body.
- Captureless lambdas are convertible to function pointers.
- Prefer `auto` over `std::function` for local storage (zero overhead).
- Reference captures are dangerous when the lambda outlives the scope.
- `mutable` only affects value-captured variables.
