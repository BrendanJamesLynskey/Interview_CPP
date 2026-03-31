# Move Semantics and Rvalues

## Overview

Move semantics, introduced in C++11, allow resources to be transferred rather than copied. Understanding the value category system (lvalue / prvalue / xvalue), `std::move`, `std::forward`, and return value optimisation is essential for writing efficient modern C++ and is tested heavily at senior-level interviews.

---

## Tier 1 — Fundamentals

### Q1. What is the difference between an lvalue, a prvalue, and an xvalue?

**Answer:**

C++ categorises every expression by two independent properties:
- **Has identity** — the expression refers to a specific memory location.
- **Can be moved from** — its resources may be stolen.

| Category | Has identity | Can be moved from | Example |
|---|---|---|---|
| lvalue | yes | no | `x`, `*p`, `a[0]`, `++i` |
| prvalue | no | yes | `42`, `x + 1`, `std::string("hi")` |
| xvalue | yes | yes | `std::move(x)`, `std::move(v)[0]` |

The super-categories are:
- **glvalue** = lvalue | xvalue (has identity)
- **rvalue** = prvalue | xvalue (can be moved from)

```cpp
int x = 5;
int& r = x;        // r is an lvalue reference; x is an lvalue

// std::move casts x to an xvalue (rvalue reference to x's identity)
int&& rr = std::move(x);   // xvalue

// Prvalue: no identity, temporary
int&& pr = 42;     // 42 is a prvalue; lifetime extended to pr's scope
```

**Why it matters:** Overload resolution uses value category to pick between copy and move constructors/assignment operators.

---

### Q2. What does `std::move` actually do?

**Answer:**

`std::move` performs a **cast** — nothing else. It converts its argument to an rvalue reference, signalling "this object may be moved from." It does not move anything itself.

```cpp
template<typename T>
constexpr std::remove_reference_t<T>&& move(T&& t) noexcept {
    return static_cast<std::remove_reference_t<T>&&>(t);
}
```

The actual transfer happens inside the **move constructor or move assignment operator** of the target type. If a type has no move constructor, `std::move` silently falls back to a copy.

```cpp
std::string a = "hello";
std::string b = std::move(a);   // calls std::string's move ctor
// a is now valid but unspecified (typically empty)
// b is "hello"
```

**Common mistake:** Returning a local variable with `std::move` prevents Named Return Value Optimisation (NRVO):

```cpp
// BAD — disables NRVO, forces a move instead of elision
std::string bad() {
    std::string s = "data";
    return std::move(s);   // do not do this
}

// GOOD — lets the compiler elide the move entirely
std::string good() {
    std::string s = "data";
    return s;
}
```

---

### Q3. What is a move constructor and when is it called?

**Answer:**

A move constructor takes an rvalue reference parameter and "steals" resources from the source, leaving it in a valid-but-unspecified state.

```cpp
class Buffer {
public:
    // Move constructor
    Buffer(Buffer&& other) noexcept
        : data_(other.data_), size_(other.size_)
    {
        other.data_ = nullptr;   // prevent double-free
        other.size_ = 0;
    }

private:
    int*   data_;
    size_t size_;
};
```

It is called when:
- Initialising an object from an rvalue: `Buffer b = std::move(a);`
- Passing a temporary to a function expecting a value parameter.
- Returning a local from a function (when NRVO does not apply).

**Important:** Mark move constructors `noexcept`. Many standard library algorithms and containers (e.g., `std::vector::push_back`) will only use the move constructor if it is declared `noexcept`; otherwise they fall back to copying for exception safety.

---

### Q4. What are the rules for implicit generation of move constructor and move assignment?

**Answer:**

The move constructor is **implicitly declared** only if the class does not have a user-declared:
- Copy constructor
- Copy assignment operator
- Move assignment operator
- Destructor

Similarly for move assignment (replace "Move assignment" with "Move constructor" in the above list).

```cpp
struct A {
    ~A() {}                 // user-declared destructor
    // Move ctor NOT generated (suppressed by destructor declaration)
    // Copy ctor IS generated (deprecated: suppressed eventually)
};

struct B {
    B(const B&) = default;  // user-declared copy ctor
    // Move ctor NOT generated
};

struct C {
    // No user declarations → all six special members generated
};
```

**Rule of Five:** If you declare any one of {destructor, copy ctor, copy assign, move ctor, move assign}, explicitly declare all five.

---

### Q5. What is the difference between move semantics and copy elision?

**Answer:**

**Copy elision** (including NRVO and mandatory prvalue elision since C++17) eliminates the construction entirely — no object is even temporarily created. It is a compiler transformation, not a user-defined operation.

**Move semantics** are a language feature: the move constructor/assignment is called, but it is cheap because it only copies pointers (O(1)) rather than copying data (O(n)).

Hierarchy of preference (best to worst):
1. Copy elision / RVO — zero cost, no ctor called at all.
2. Move constructor — O(1) pointer transfer.
3. Copy constructor — O(n) data duplication.

```cpp
std::string make_string() {
    return std::string("hello");   // C++17: mandatory copy elision (prvalue)
}

std::string local_return() {
    std::string s = "world";
    return s;                      // NRVO candidate; if applied, zero cost
                                   // if not applied, move ctor used (not copy)
}
```

---

## Tier 2 — Intermediate

### Q6. What is a forwarding reference (universal reference) and how does reference collapsing work?

**Answer:**

A **forwarding reference** occurs when a template parameter `T` is deduced and the parameter is declared as `T&&`. Despite the `&&` syntax, it can bind to both lvalues and rvalues.

```cpp
template<typename T>
void f(T&& x);   // x is a forwarding reference
```

**Reference collapsing rules** (applied when `T` is substituted):

| T deduced as | Parameter type | Result |
|---|---|---|
| `int` (from rvalue) | `int&&` | rvalue ref |
| `int&` (from lvalue) | `int& &&` → | `int&` |
| `int&&` (from xvalue) | `int&& &&` → | `int&&` |

Mnemonic: `& + anything = &`; `&& + && = &&`.

```cpp
int x = 5;
f(x);         // T = int&,  parameter type = int&
f(42);        // T = int,   parameter type = int&&
f(std::move(x)); // T = int, parameter type = int&&
```

A non-template `T&&` where T is a concrete type (not a deduced parameter) is simply an rvalue reference, not a forwarding reference.

---

### Q7. Explain `std::forward` and perfect forwarding.

**Answer:**

`std::forward<T>(x)` conditionally casts `x` to an rvalue reference if and only if `T` was deduced as a non-reference type (meaning the original argument was an rvalue). If `T` was deduced as an lvalue reference, the cast is to an lvalue reference, preserving the original category.

```cpp
template<typename T>
T&& forward(std::remove_reference_t<T>& t) noexcept {
    return static_cast<T&&>(t);
}
```

**Perfect forwarding** passes arguments through a function while preserving their value category:

```cpp
template<typename T, typename... Args>
std::unique_ptr<T> make_unique(Args&&... args) {
    // Forward each arg: lvalues stay lvalues, rvalues stay rvalues
    return std::unique_ptr<T>(new T(std::forward<Args>(args)...));
}

void sink(std::string s)  { std::cout << "by value: " << s << '\n'; }
void sink(std::string& s) { std::cout << "by lref:  " << s << '\n'; }
void sink(std::string&&s) { std::cout << "by rref:  " << s << '\n'; }

template<typename T>
void relay(T&& arg) {
    sink(std::forward<T>(arg));   // exact overload picked
}

std::string s = "hi";
relay(s);              // calls sink(std::string&)
relay(std::move(s));   // calls sink(std::string&&)
relay("tmp");          // calls sink(std::string&&)  (prvalue → rvalue)
```

**Why not just use `std::move`?** `std::move` always produces an rvalue, which would incorrectly move from lvalue arguments and prevent the caller from using them afterwards.

---

### Q8. What is RVO (Return Value Optimisation) and NRVO?

**Answer:**

**RVO (Return Value Optimisation)** — applies to prvalue returns (temporaries). Since C++17 this is **mandatory** (guaranteed copy elision). The compiler constructs the return value directly in the caller's storage — no copy or move constructor is called.

**NRVO (Named RVO)** — applies when a named local variable is returned. This is still optional (a quality-of-implementation optimisation), but essentially all major compilers apply it in straightforward cases.

```cpp
Widget make_widget_rvo() {
    return Widget(42);   // C++17: mandatory — zero-cost, no ctor called
}

Widget make_widget_nrvo() {
    Widget w(42);
    return w;            // NRVO: compiler likely constructs w in caller's slot
}

Widget make_widget_no_nrvo() {
    Widget a(1), b(2);
    if (condition()) return a;
    return b;            // two candidates: NRVO cannot apply, move is used
}
```

**Interview gotcha:** Adding `std::move` to a return of a named local always prevents NRVO. C++20 and later also treat implicit-move (the implicit rvalue treatment of return statements) more aggressively.

---

### Q9. What is the Rule of Zero?

**Answer:**

If your class manages no resources directly (all resources are managed by member objects that already implement the Rule of Five correctly), you should declare **none** of the five special members. The compiler-generated versions will correctly compose the members of your fields.

```cpp
// BAD: unnecessary manual special members
class Person {
    std::string name_;
    std::vector<int> scores_;
public:
    Person(const Person&) = default;            // redundant
    Person& operator=(const Person&) = default; // redundant
    ~Person() = default;                        // redundant
};

// GOOD: Rule of Zero — compiler generates everything correctly
class Person {
    std::string name_;
    std::vector<int> scores_;
public:
    Person(std::string name, std::vector<int> scores)
        : name_(std::move(name)), scores_(std::move(scores)) {}
    // No special members declared. All five are auto-generated and correct.
};
```

---

### Q10. What is a "sink" parameter pattern and when should you use it?

**Answer:**

A sink parameter is one that the function always intends to take ownership of. Instead of overloading for const-ref and rvalue-ref, take the parameter by value and move from it.

```cpp
// Old style: two overloads
void set_name(const std::string& s) { name_ = s; }
void set_name(std::string&& s)      { name_ = std::move(s); }

// Sink style: one overload
void set_name(std::string s) {        // copied or moved into s
    name_ = std::move(s);             // then moved into name_
}
```

The cost analysis:
- Called with lvalue: one copy (into `s`) + one move (into `name_`) — same as lvalue overload.
- Called with rvalue: one move (into `s`) + one move (into `name_`) — one extra move vs rvalue overload.

The sink pattern is idiomatic for constructors and setters where `std::string` / `std::vector` are small types where extra moves are negligible. For expensive types (large allocations), prefer the two-overload approach.

---

### Q11. What happens when a moved-from object is used?

**Answer:**

After a move, the source object is in a **valid but unspecified** state. You can:
- Assign to it (reset it to a known state).
- Call operations with no preconditions (e.g., `size()` might be 0, `empty()` might be true).
- Destroy it.

You **cannot** rely on specific contents. The standard library guarantees that moved-from standard types satisfy their class invariants and can be safely destroyed or reassigned.

```cpp
std::vector<int> v = {1, 2, 3};
std::vector<int> w = std::move(v);
// v is valid but unspecified — possibly empty
v.push_back(99);   // OK: assigning to moved-from is safe
v = {4, 5, 6};     // OK: assignment resets the state
```

For your own types, document and implement the moved-from state explicitly.

---

### Q12. Why should move constructors be declared `noexcept`?

**Answer:**

`std::vector` and other containers use a strong exception safety guarantee when resizing. They will only use move operations if the move constructor is `noexcept`; otherwise they fall back to copying to ensure that if an exception occurs mid-resize, the original data is unchanged.

```cpp
class Safe {
public:
    Safe(Safe&& other) noexcept { /* ... */ }  // vector will use this
};

class Unsafe {
public:
    Unsafe(Unsafe&& other) { /* ... */ }       // vector copies instead
};

std::vector<Safe>   vs;   // push_back uses move
std::vector<Unsafe> vu;   // push_back copies (much slower)
```

Use `static_assert(std::is_nothrow_move_constructible_v<Safe>);` to verify.

---

## Tier 3 — Advanced

### Q13. Explain guaranteed copy elision (C++17) and how it differs from NRVO.

**Answer:**

C++17 redefined prvalue semantics. A prvalue does not materialise an object until it is used to initialise another object. This is called **deferred materialisation** or **unmaterialised prvalue**.

**Before C++17:** The compiler was permitted to elide copies/moves but did not have to. Code that relied on elision might break if the copy/move constructor was deleted.

**Since C++17:** For a prvalue return, no copy or move constructor is needed at all. The prvalue is "identity-less" until the point of use.

```cpp
// C++17: this compiles even if Widget is non-copyable and non-moveable
struct Widget {
    Widget(int) {}
    Widget(const Widget&) = delete;
    Widget(Widget&&)      = delete;
};

Widget make() {
    return Widget(42);   // mandatory elision — no move/copy needed
}
Widget w = make();       // w is constructed in-place
```

NRVO is still optional; the mandatory guarantee only applies to prvalues.

---

### Q14. What is "implicit move" in return statements (C++11 through C++23)?

**Answer:**

When a return statement names a local variable or parameter, the compiler may treat it as an rvalue (enabling a move rather than a copy) without an explicit `std::move`. The rules have evolved:

- **C++11/14:** Compiler may implicitly move if the type matches exactly.
- **C++17:** Same, plus extended slightly for derived-to-base conversions.
- **C++20:** Extended to by-value parameters, implicitly-moveable rvalue references.
- **C++23:** Further extended (P2266) — implicit move applies more broadly.

```cpp
struct Base { virtual ~Base() = default; };
struct Derived : Base {};

std::unique_ptr<Base> make() {
    std::unique_ptr<Derived> d = std::make_unique<Derived>();
    return d;   // C++20: implicit move from Derived* unique_ptr to Base* unique_ptr
}
```

---

### Q15. What is "deducing this" (C++23) and how does it relate to move semantics?

**Answer:**

C++23 introduces explicit object parameters (`this` as a deducible template parameter), allowing a single function template to handle all combinations of const/ref qualifiers on `*this`.

```cpp
struct Widget {
    std::string data;

    // C++23: one template handles const&, &, &&
    template<typename Self>
    auto&& get_data(this Self&& self) {
        return std::forward<Self>(self).data;
    }
};

Widget w{"hello"};
auto&  ref  = w.get_data();               // returns std::string&
auto&& rref = std::move(w).get_data();    // returns std::string&&
```

Before C++23, you needed four overloads (`const&`, `&`, `const&&`, `&&`) to achieve the same effect. This is most useful for chained builders and recursive CRTP patterns.

---

### Q16. How does move semantics interact with inheritance and slicing?

**Answer:**

Move semantics do not eliminate the object slicing problem. When a derived object is moved into a base object (by value), only the base subobject is moved.

```cpp
struct Animal {
    std::string name;
    Animal(Animal&&) = default;
};

struct Dog : Animal {
    std::string breed;
};

Dog d{"Rex", "Labrador"};
Animal a = std::move(d);   // slicing: breed is lost, name is moved
```

To avoid slicing:
- Always use pointers or references to base class.
- Use `unique_ptr<Base>` with virtual destructors.
- Move through the pointer, not the value.

For virtual move assignment, mark it `= delete` in the base to prevent accidental slicing, and handle moves through smart pointers.

---

### Q17. What is the "move-on-last-use" optimisation and how does `std::move` interact with it?

**Answer:**

Compilers and static analysers increasingly warn about:
1. Redundant `std::move` that prevents NRVO.
2. Missing `std::move` on last use of an expensive object.

**Clang's `-Wpessimizing-move`:** Warns when `std::move` on a return statement prevents copy elision.

**Clang's `-Wmove`:** Warns about `std::move` on a const object (which silently falls back to copy).

```cpp
const std::string s = "hello";
std::string t = std::move(s);  // WARNING: moving const — copies instead
```

The implicit move in return statements (Q14) means you almost never need `std::move` on a returned local variable. Adding it is actively harmful.

---

### Q18. How do small buffer optimisation (SBO) and move semantics interact?

**Answer:**

Types with SBO (like `std::string` with short-string optimisation, or `std::function`) may not achieve O(1) moves for small values.

For `std::string`:
- Short strings (typically ≤ 15 chars on 64-bit) are stored inline in the object itself.
- Moving a short string copies the inline buffer — same cost as copying.
- Moving a long string (heap-allocated) is O(1): pointer swap.

This means the naive assumption "move is always O(1)" is incorrect for SBO types.

```cpp
std::string short_str = "hi";         // SBO: move copies 3 bytes
std::string long_str(100, 'x');       // heap: move is pointer swap

// Measure: in tight loops with short strings, copy and move cost the same
```

**Interview implication:** Do not assume move is free. For hot paths with SBO strings or small `std::function` objects, profile before optimising.

---

### Q19. Demonstrate a complete move-aware class that handles all edge cases.

**Answer:**

```cpp
#include <iostream>
#include <utility>
#include <stdexcept>

class Resource {
public:
    explicit Resource(int id) : id_(new int(id)) {
        std::cout << "construct(" << *id_ << ")\n";
    }

    ~Resource() {
        if (id_) std::cout << "destroy(" << *id_ << ")\n";
        delete id_;
    }

    // Copy: deep
    Resource(const Resource& o) : id_(new int(*o.id_)) {
        std::cout << "copy(" << *id_ << ")\n";
    }

    Resource& operator=(const Resource& o) {
        if (this != &o) {
            Resource tmp(o);
            swap(tmp);
        }
        std::cout << "copy-assign(" << *id_ << ")\n";
        return *this;
    }

    // Move: steal
    Resource(Resource&& o) noexcept : id_(o.id_) {
        o.id_ = nullptr;
        std::cout << "move(" << *id_ << ")\n";
    }

    Resource& operator=(Resource&& o) noexcept {
        swap(o);   // safe for self-move
        std::cout << "move-assign\n";
        return *this;
    }

    void swap(Resource& o) noexcept { std::swap(id_, o.id_); }

    int value() const {
        if (!id_) throw std::runtime_error("use after move");
        return *id_;
    }

private:
    int* id_;
};
```

Key decisions:
- `noexcept` on move members so `std::vector` uses them.
- `swap` helper for copy-and-swap idiom.
- Null-check `id_` after move to detect use-after-move bugs.
- Move-assign uses `swap` to be self-move-safe.

---

### Q20. What output does the following produce and why?

```cpp
#include <iostream>
#include <vector>
struct Loud {
    Loud()            { std::cout << "ctor\n"; }
    Loud(const Loud&) { std::cout << "copy\n"; }
    Loud(Loud&&)      { std::cout << "move\n"; }
};
int main() {
    std::vector<Loud> v;
    v.reserve(2);
    v.push_back(Loud{});   // (1)
    v.push_back(Loud{});   // (2)
}
```

**Answer:**

```
ctor    // Loud{} — temporary for push_back (1)
move    // temporary moved into vector
ctor    // Loud{} — temporary for push_back (2)
move    // temporary moved into vector
        // No copies: reserve(2) prevents reallocation
```

If `reserve` were omitted and the vector reallocated after the first push_back, you would see an additional `move` for each existing element (because `Loud(Loud&&)` is not marked `noexcept`, so technically the standard allows copying on reallocation — but most implementations will still move here in practice; mark it `noexcept` to guarantee it).

---

## Summary Reference

| Concept | Key Point |
|---|---|
| lvalue | Has identity, cannot be implicitly moved |
| prvalue | No identity, created from temporary expressions |
| xvalue | Has identity, but designated as moveable (`std::move`) |
| `std::move` | Cast only — no actual movement |
| `std::forward` | Conditionally cast to rvalue — preserves original category |
| RVO | C++17 mandatory for prvalue returns |
| NRVO | Compiler-optional but near-universal |
| `noexcept` moves | Required for `std::vector` to prefer move over copy |
| Rule of Five | Declare all five if you declare any one |
| Rule of Zero | Prefer member types that handle their own resources |
| Sink parameter | Pass by value then `std::move` — one overload covers both lvalue and rvalue |
