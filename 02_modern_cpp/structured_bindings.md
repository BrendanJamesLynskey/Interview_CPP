# Structured Bindings

## Overview

Structured bindings (C++17) decompose arrays, structs, pairs, and tuples into named variables in a single declaration. They are most visible in range-based for over maps and in multi-return-value idioms. This file covers the mechanics, edge cases, and custom-type support that appear in interviews.

---

## Tier 1 — Fundamentals

### Q1. What is a structured binding and what types support it?

**Answer:**

A structured binding declaration `auto [a, b, ...] = expr;` binds names to the elements of `expr`. The following types are supported:

| Category | Condition | Access method |
|---|---|---|
| Arrays | Any built-in array | By position |
| Aggregate structs | No user-declared constructor, no private members | By member declaration order |
| `std::pair` / `std::tuple` | Has `get<N>` and `tuple_size` | Via `get<N>()` |
| `std::array` | Satisfies tuple protocol | Via `get<N>()` |
| Custom types | Implement `get<N>` and specialise `tuple_size` | Via `get<N>()` |

```cpp
// Array
int arr[3] = {1, 2, 3};
auto [x, y, z] = arr;   // x=1, y=2, z=3

// Pair
auto [first, second] = std::pair{42, "hello"};

// Tuple
auto [a, b, c] = std::tuple{1, 2.0, 'A'};

// Aggregate struct
struct RGB { int r, g, b; };
RGB col{255, 128, 0};
auto [red, green, blue] = col;
```

---

### Q2. What is the difference between `auto [a,b]`, `auto& [a,b]`, and `const auto& [a,b]`?

**Answer:**

The qualifier applies to an internal, unnamed **object** `e` that is created from the initialiser. The names `a` and `b` are then references (or copies) into `e`.

```cpp
std::pair<int, std::string> p{1, "hello"};

auto [a, b] = p;            // e is a COPY of p; a and b refer into e
auto& [c, d] = p;           // e is a reference to p; c and d refer into p
const auto& [e2, f] = p;    // e2 is a const reference to p
auto&& [g, h] = p;          // forwarding reference: lvalue -> lvalue ref
auto&& [i, j] = std::move(p); // rvalue -> rvalue ref, moves p
```

Consequence: modifying `c` modifies `p.first` directly, but modifying `a` only modifies the copy.

```cpp
std::pair<int, int> q{10, 20};
auto& [x, y] = q;
x = 99;                 // q.first is now 99
```

---

### Q3. How do structured bindings work with range-based for loops?

**Answer:**

The most common use: iterating over associative containers:

```cpp
#include <map>
#include <iostream>

std::map<std::string, int> scores = {{"Alice", 95}, {"Bob", 87}};

// Without structured bindings (C++14):
for (const auto& pair : scores)
    std::cout << pair.first << ": " << pair.second << '\n';

// With structured bindings (C++17):
for (const auto& [name, score] : scores)
    std::cout << name << ": " << score << '\n';

// Modifying values:
for (auto& [name, score] : scores)
    score += 5;   // modifies the map's values in place
```

Structured bindings also work with `std::unordered_map`, `std::set` pairs from `insert()`, and any range whose element type is decomposable.

---

### Q4. How do you return multiple values using structured bindings?

**Answer:**

Return a `struct`, `pair`, or `tuple` and decompose at the call site:

```cpp
// Option 1: named struct (preferred — names document meaning)
struct DivResult { int quotient, remainder; };
DivResult divide(int a, int b) {
    return {a / b, a % b};
}
auto [q, r] = divide(17, 5);   // q=3, r=2

// Option 2: pair (for exactly two values)
std::pair<bool, int> find_value(const std::vector<int>& v, int target) {
    for (int i = 0; i < (int)v.size(); ++i)
        if (v[i] == target) return {true, i};
    return {false, -1};
}
auto [found, idx] = find_value({1,2,3}, 2);

// Option 3: tuple (for more than two values without a named struct)
std::tuple<int, double, std::string> parse(const std::string& s) {
    return {42, 3.14, "parsed"};
}
auto [n, d, str] = parse("input");
```

Named structs are generally preferred over tuples for readability — the member names document intent at both the definition and use site.

---

## Tier 2 — Intermediate

### Q5. How do structured bindings work with aggregate structs, and what qualifies as an aggregate?

**Answer:**

An aggregate (C++17 definition) is a class or struct with:
- No user-provided constructors.
- No private or protected non-static data members.
- No base classes (C++17 relaxes: base classes are allowed if trivially copyable and trivially destructible).
- No virtual functions.

```cpp
// Aggregate: structured binding works
struct Point { double x, y, z; };
Point p{1.0, 2.0, 3.0};
auto [px, py, pz] = p;

// NOT an aggregate: has user-provided constructor
class Vec {
public:
    Vec(double x, double y) : x_(x), y_(y) {}
private:
    double x_, y_;
};
// auto [vx, vy] = Vec{1,2};  // ERROR: not an aggregate
// Fix: implement the tuple protocol (see Q6)
```

Binding order is the **declaration order** of the data members (depth-first for base classes):

```cpp
struct A { int a; };
struct B : A { int b; };  // C++17 aggregate (trivial base)
B obj{{1}, 2};
auto [field_a, field_b] = obj;   // a=1, b=2
```

---

### Q6. How do you make a custom type work with structured bindings?

**Answer:**

Implement the **tuple protocol**:
1. Specialise `std::tuple_size<T>` with the number of elements.
2. Specialise `std::tuple_element<N, T>` with the type of element `N`.
3. Provide `get<N>(T&)` / `get<N>(const T&)` / `get<N>(T&&)` overloads (free functions in the same namespace as `T`, or as member functions).

```cpp
#include <tuple>
#include <utility>

class Complex {
public:
    double re, im;
    Complex(double r, double i) : re(r), im(i) {}

    template<std::size_t N>
    auto& get() & {
        if constexpr (N == 0) return re;
        else                   return im;
    }
    template<std::size_t N>
    const auto& get() const& {
        if constexpr (N == 0) return re;
        else                   return im;
    }
};

namespace std {
    template<> struct tuple_size<Complex>
        : std::integral_constant<std::size_t, 2> {};
    template<> struct tuple_element<0, Complex> { using type = double; };
    template<> struct tuple_element<1, Complex> { using type = double; };
}

Complex c{3.0, 4.0};
auto [real, imag] = c;
std::cout << real << " + " << imag << "i\n";   // 3 + 4i
```

---

### Q7. What are the lifetime rules for structured bindings?

**Answer:**

The hidden object `e` has the same lifetime as the structured binding declaration:

```cpp
// Safe: e is a copy; outlives the binding names
auto [a, b] = std::pair{1, 2};
// a and b refer into e; e lives until the end of scope

// SAFE: const ref extends temporary's lifetime
const auto& [x, y] = std::pair{10, 20};
// e is the temporary; its lifetime is extended to match the binding

// Potential danger: if the initialiser is a reference to something
// that gets destroyed early, the binding will dangle
std::pair<int, int>* make_pair_ptr() {
    // returning pointer to local -- dangling!
    static std::pair<int, int> p{1,2};
    return &p;
}
// Safely: auto& [a,b] = *make_pair_ptr();  -- bind to what the pointer points to
```

For `const auto& [a, b] = expr;`, the unnamed object `e` is a `const` copy (or const reference), and its lifetime is extended to the scope of the declaration, just like `const T& r = temporary;`.

---

### Q8. Can structured bindings be used with `if` and `switch` init statements (C++17)?

**Answer:**

Yes. C++17 added init-statements to `if` and `switch`, which compose naturally with structured bindings:

```cpp
#include <map>
#include <string>

std::map<std::string, int> registry;

// Insert and check in one expression
if (auto [it, inserted] = registry.emplace("key", 42); inserted) {
    std::cout << "Inserted: " << it->second << '\n';
} else {
    std::cout << "Already existed: " << it->second << '\n';
}

// The result of set/map insert is a pair<iterator, bool>
std::set<int> s;
auto [iter, ok] = s.insert(5);   // pair<iterator, bool>
```

This avoids polluting the enclosing scope with the iterator `it` and the `inserted` flag.

---

### Q9. How do structured bindings interact with `const`?

**Answer:**

The `const` qualifier applies to the hidden object `e`, which then propagates into the bound names:

```cpp
const std::pair<int, int> cp{1, 2};

auto [a, b] = cp;           // e is a copy (type std::pair<int,int>); a,b modifiable
auto& [c, d] = cp;          // e is const ref to cp; c,d are const int&
const auto& [e2, f] = cp;   // same: e2,f are const int&

// Attempting to modify a const binding:
// c = 99;   // ERROR: c is const int&
a = 99;      // OK: a refers into a non-const copy
```

---

### Q10. What happens when you use structured bindings with a tuple returned by value?

**Answer:**

```cpp
#include <tuple>
#include <string>

std::tuple<int, std::string, double> get_config() {
    return {8080, "localhost", 1.5};
}

auto [port, host, timeout] = get_config();
// A copy of the returned tuple is stored in e.
// port, host, timeout refer into that copy.

// If you want references into the tuple:
auto tup = get_config();
auto& [port2, host2, timeout2] = tup;
host2 = "example.com";   // modifies tup
```

For move-only types, use `auto [a] = std::move(tup)` to move the tuple into `e`, then `a` refers into the moved-from location inside `e`.

---

## Tier 3 — Advanced

### Q11. How do structured bindings interact with `decltype`?

**Answer:**

`decltype(binding_name)` gives the **referenced type**, not the underlying member type:

```cpp
std::pair<int, double> p{1, 2.0};
auto& [a, b] = p;

// decltype(a) is int& (reference, because e is a reference to p)
static_assert(std::is_same_v<decltype(a), int&>);

auto [c, d] = p;
// decltype(c) is int (because e is a copy and c is a reference into it,
// but the standard says decltype of a structured binding name gives
// the referenced type, which for a value-bound tuple is the element type)
static_assert(std::is_same_v<decltype(c), int>);
```

This asymmetry (reference binding gives `T&`; value binding gives `T`) can catch people off guard. It means `decltype(auto)` round-trips through structured bindings differently than you might expect.

---

### Q12. What are the limitations of structured bindings?

**Answer:**

1. **Cannot use `auto` with distinct qualifiers per element.** The qualifier (`const`, `&`) applies to the whole binding, not per-element.
   ```cpp
   // Cannot do: const auto& [a], auto& [b]  -- one qualifier for all
   ```

2. **Number of bindings must exactly match the tuple size.** No partial decomposition:
   ```cpp
   auto [a, b, c] = std::tuple{1, 2, 3, 4};  // ERROR: 3 names for 4-element tuple
   ```

3. **Cannot use structured bindings in a `using` declaration, or as function parameters.**

4. **The names cannot be used before their declaration** (unlike structured templates in some other contexts).

5. **Capturing structured binding names in lambdas** was restricted in C++17 (default capture may not work) and improved in C++20.

6. **Not addressable in the same way as variables.** You cannot take the address of a structured binding name portably in all cases (though this works in practice for most compilers).

---

### Q13. Demonstrate structured bindings with a custom iterator returning pairs.

**Answer:**

```cpp
#include <iostream>
#include <vector>
#include <ranges>

std::vector<std::string> names = {"Alice", "Bob", "Carol"};
std::vector<int>         scores = {95, 87, 91};

// C++20 ranges::views::zip (GCC 13+/Clang 16+)
// for (auto&& [name, score] : std::views::zip(names, scores)) { ... }

// Pre-C++23 manual enumerate pattern:
template<typename Range>
auto enumerate(Range&& r) {
    std::vector<std::pair<std::size_t, decltype(*std::begin(r))>> result;
    std::size_t i = 0;
    for (auto& elem : r) result.emplace_back(i++, elem);
    return result;
}

for (const auto& [idx, name] : enumerate(names)) {
    std::cout << idx << ": " << name << '\n';
}
// Output:
// 0: Alice
// 1: Bob
// 2: Carol
```

---

### Q14. What does the following code output?

```cpp
#include <iostream>
#include <map>

int main() {
    std::map<int, int> m = {{1, 10}, {2, 20}};

    for (auto [k, v] : m)      // (1)
        v *= 2;
    for (const auto& [k, v] : m)
        std::cout << k << ":" << v << " ";
    std::cout << '\n';

    for (auto& [k, v] : m)    // (2)
        v *= 2;
    for (const auto& [k, v] : m)
        std::cout << k << ":" << v << " ";
    std::cout << '\n';
}
```

**Answer:**

```
1:10 2:20
1:20 2:40
```

Explanation:
- Loop (1) uses `auto [k, v]` — creates a copy of each `pair<const int, int>`. Modifying `v` only modifies the copy; the map is unchanged.
- Loop (2) uses `auto& [k, v]` — binds `v` as a reference to the map's actual value. Doubling `v` modifies the map in place.

Note: `k` in loop (2) has type `const int&` because the key type in `std::map` is `const int`. Attempting to modify `k` would be a compile error.

---

### Q15. How do structured bindings compare to `std::tie` (C++11)?

**Answer:**

`std::tie` binds existing variables to the elements of a tuple (for out-parameter style):

```cpp
// std::tie approach (C++11)
int x, y;
std::tie(x, y) = std::make_pair(3, 4);

// Structured binding (C++17) -- cleaner, creates new variables
auto [a, b] = std::make_pair(3, 4);
```

`std::tie` is still useful when you need to assign into **pre-existing** variables:

```cpp
int min_val, max_val;
// Cannot structured-bind into pre-existing variables
// auto [min_val, max_val] = result;  // ERROR: introduces NEW names

std::tie(min_val, max_val) = std::minmax({3, 1, 4, 1, 5});
```

Use structured bindings for new variables; use `std::tie` to update existing ones.

---

## Summary Reference

| Syntax | Effect |
|---|---|
| `auto [a,b] = expr` | Copy of expr; a,b refer into copy |
| `auto& [a,b] = expr` | Reference to expr; a,b refer into original |
| `const auto& [a,b] = expr` | Const reference; extends temporary lifetime |
| `auto&& [a,b] = expr` | Forwarding reference; lvalue→lref, rvalue→rref |
| `for (auto& [k,v] : map)` | Modify map values in place |
| `for (const auto& [k,v] : map)` | Read-only iteration over map |

**Types that support structured bindings:**
- Built-in arrays
- Aggregate structs/classes
- `std::pair`, `std::tuple`, `std::array`
- Any type implementing `tuple_size`, `tuple_element`, and `get<N>`

**Golden rules:**
1. Prefer named structs over tuples for multi-value returns — the member names document intent.
2. Use `const auto&` by default for map iteration to avoid copies.
3. Remember: the qualifier applies to the whole binding, not per-element.
4. Use `std::tie` to assign into pre-existing variables; structured bindings always introduce new names.
