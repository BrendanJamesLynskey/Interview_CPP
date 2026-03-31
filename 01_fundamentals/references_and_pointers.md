# References and Pointers

## Overview

References and pointers are foundational to C++ and appear in virtually every interview. This file covers lvalue/rvalue references, the distinction between references and pointers, const correctness, dangling reference hazards, pointer arithmetic, smart pointer motivation, and the nullptr story. Questions are organised into three difficulty tiers.

---

## Tier 1 — Fundamentals

### Q1. What is the difference between a reference and a pointer in C++?

**Answer:**

A **reference** is an alias — another name for an existing object. A **pointer** is a variable that stores a memory address.

Key differences:

| Property | Reference | Pointer |
|---|---|---|
| Must be initialised | Yes (always) | No (can be null or uninitialised) |
| Can be null | No | Yes (`nullptr`) |
| Can be reseated | No (always refers to same object) | Yes (can point to different objects) |
| Syntax to access | Direct (`ref`) | Dereference (`*ptr`) |
| Address of | `&ref` gives address of the original | `ptr` holds an address; `&ptr` gives address of the pointer itself |
| Can point to nothing | No | Yes |

```cpp
int x = 10;
int y = 20;

// Reference: must initialise, cannot reseat
int& ref = x;
ref = y;      // assigns y's VALUE (20) to x — does NOT make ref refer to y
// ref = &y;  // ERROR: cannot take address of y and assign to int&

// Pointer: can be null, can reseat
int* ptr = &x;
ptr = &y;     // now ptr points to y
*ptr = 99;    // y is now 99

// Null pointer is valid; null reference is undefined behaviour
int* null_ptr = nullptr;
// int& null_ref = *null_ptr; // UB — dereferencing null
```

**Why it matters in interviews:** Interviewers use this to probe whether candidates understand indirection and aliasing at the memory level.

**Common mistake:** Thinking `ref = y` makes ref refer to y. Assignment through a reference always modifies the referred-to object.

---

### Q2. What is nullptr and why should you prefer it over NULL or 0?

**Answer:**

- `0` is an integer literal. The compiler allows it as a null pointer constant by special rule, but it is an `int`, which causes ambiguity in overload resolution.
- `NULL` is typically `#define NULL 0` or `#define NULL ((void*)0)`. It is a macro and carries the same ambiguity.
- `nullptr` (C++11) is a keyword of type `std::nullptr_t`. It converts to any pointer type but NOT to an integer type.

```cpp
void f(int)    { std::cout << "int\n"; }
void f(char*)  { std::cout << "char*\n"; }

f(0);       // calls f(int) — almost certainly not what you want
f(NULL);    // may call f(int) or be ambiguous — implementation-defined
f(nullptr); // unambiguously calls f(char*)
```

`nullptr` also works correctly in templates where `0` would deduce as `int`:

```cpp
template<typename T>
void g(T* p) {}

g(nullptr); // T deduced as void — compiles fine
// g(0);    // ERROR: 0 deduces T as int, int* != int
```

**Rule:** Always use `nullptr` in modern C++.

---

### Q3. What is a const reference, and when would you use one as a function parameter?

**Answer:**

A `const` reference binds to an object but prevents modification of the object through the reference. It also extends the lifetime of temporaries.

```cpp
// Without const ref: must pass lvalue of correct type
void print(std::string& s);      // cannot call with string literal
// print("hello");               // ERROR

// With const ref: accepts lvalues, rvalues, temporaries, and related types
void print(const std::string& s); // preferred for read-only access
print("hello");                   // OK: temporary std::string constructed
print(some_string);               // OK: lvalue

// The reference extends the temporary's lifetime to match the reference's
const std::string& r = std::string("temp"); // temporary lives as long as r
```

Use `const T&` when:
- The function only reads the argument (does not modify it).
- The argument type is large (avoids a copy).
- You want to accept both lvalues and rvalues (const lvalue refs bind to rvalues).

**Why not always use `const T&`?** For small trivially-copyable types (`int`, `double`, pointers), passing by value is equally fast or faster due to register passing in calling conventions.

---

### Q4. What is a dangling reference and how do you avoid it?

**Answer:**

A dangling reference is a reference that refers to an object whose lifetime has ended. Using it is undefined behaviour (UB).

```cpp
// Classic dangling reference: returning reference to local
int& dangerous() {
    int local = 42;
    return local;  // local destroyed at end of function
}                  // caller receives reference to dead stack memory

int& ref = dangerous(); // ref is dangling — any use is UB
std::cout << ref;       // UB: may print 42, crash, or anything

// Dangling in temporaries
const int& r = []{return 5;}(); // temporary destroyed... wait: this is OK
// Actually, binding a temporary to a const ref EXTENDS its lifetime.
// But returning such a ref from a function does NOT extend it further:
const int& another_bad() {
    return 5; // temporary int(5) is created, bound to return ref,
              // but destroyed at the semicolon — dangling return
}
```

**Avoidance rules:**
1. Never return a reference to a local variable.
2. Never store a reference to a temporary beyond its statement.
3. Prefer returning by value (RVO/NRVO will elide the copy).
4. Use `std::string_view` carefully — it is essentially a pointer+length and does not own the data.

---

### Q5. What is pointer arithmetic and when is it valid in C++?

**Answer:**

Pointer arithmetic is valid only within an array (or one past the end). Moving a pointer outside that range is undefined behaviour.

```cpp
int arr[5] = {10, 20, 30, 40, 50};
int* p = arr;          // points to arr[0]

p += 2;                // now points to arr[2] (valid)
std::cout << *p;       // 30

*(p + 1) = 99;         // arr[3] = 99 (valid)

int* end = arr + 5;    // one-past-end is a valid pointer (but not dereferenceable)
// int* bad = arr + 6; // UB — outside the array

// Pointer subtraction gives the number of elements between
ptrdiff_t diff = end - arr; // 5

// Comparing pointers: only valid within the same array
// (or using std::less for arbitrary pointers)
bool before = p < end; // true (valid, same array)
```

**In modern C++:** Prefer iterators, ranges, and `std::span` over raw pointer arithmetic. Raw pointer arithmetic is still needed in low-level code (custom allocators, SIMD, etc.).

---

## Tier 2 — Intermediate

### Q6. Explain lvalue references vs rvalue references. What is an rvalue reference?

**Answer:**

An **lvalue** is an expression that refers to a persistent object (has a name, has an address). An **rvalue** is a temporary or value not associated with a named object.

An **lvalue reference** (`T&`) binds to lvalues only (with the exception that `const T&` binds to rvalues).

An **rvalue reference** (`T&&`) binds to rvalues only (xvalues and prvalues).

```cpp
int x = 10;       // x is an lvalue
int& lr = x;      // OK: lvalue ref binds to lvalue
// int& lr2 = 5;  // ERROR: lvalue ref cannot bind to rvalue

int&& rr = 5;     // OK: rvalue ref binds to rvalue (prvalue)
int&& rr2 = std::move(x); // OK: std::move casts x to xvalue (rvalue)
// int&& rr3 = x; // ERROR: rvalue ref cannot bind to lvalue directly

// Named rvalue references are themselves lvalues!
void f(int&& r) {
    // r is an lvalue here (it has a name)
    // To forward it as an rvalue, use std::move(r)
}
```

Rvalue references enable **move semantics**: stealing resources from temporaries instead of copying them.

```cpp
std::vector<int> make() { return {1,2,3}; }

std::vector<int> v = make(); // move constructor used (or NRVO eliminates copy entirely)
```

---

### Q7. When does a reference extend the lifetime of a temporary?

**Answer:**

Binding a temporary to a `const` lvalue reference or an rvalue reference extends the temporary's lifetime to match the reference's lifetime.

```cpp
{
    const std::string& r = std::string("hello"); // temporary's lifetime extended
    std::cout << r; // safe: temporary is still alive
}
// temporary destroyed here, along with r

{
    std::string&& rr = std::string("world"); // also extends lifetime
    rr += "!";      // can even modify through rvalue ref
    std::cout << rr; // safe
}
```

**Exceptions (lifetime is NOT extended):**
- When a `const` reference member is initialised from a temporary in a constructor initializer list — the temporary dies at the end of the constructor.
- When a reference is a sub-object of another object.
- When the reference is a function return value.

```cpp
struct Bad {
    const std::string& ref;
    Bad() : ref(std::string("temp")) {} // temporary dies — ref is dangling!
};
```

---

### Q8. What is the difference between `T*`, `T* const`, `const T*`, and `const T* const`?

**Answer:**

Reading pointer declarations right-to-left clarifies the `const` placement:

```cpp
int x = 1, y = 2;

int* p1 = &x;              // pointer to int: both pointer and value are mutable
p1 = &y;   *p1 = 99;      // both OK

const int* p2 = &x;        // pointer to const int: cannot change value through ptr
p2 = &y;                   // OK: can reseat the pointer
// *p2 = 99;               // ERROR: cannot modify through const pointer-to-const

int* const p3 = &x;        // const pointer to int: cannot reseat pointer
// p3 = &y;                // ERROR: pointer itself is const
*p3 = 99;                  // OK: can modify the value

const int* const p4 = &x;  // const pointer to const int: neither can change
// p4 = &y;                // ERROR
// *p4 = 99;               // ERROR
```

**Mnemonic:** "read right-to-left" — `const int*` reads as "pointer to const int" (the int is const); `int* const` reads as "const pointer to int" (the pointer is const).

---

### Q9. What is `std::reference_wrapper` and when would you use it?

**Answer:**

`std::reference_wrapper<T>` (from `<functional>`) wraps a reference in a copyable, assignable object. This solves the problem that references themselves cannot be stored in STL containers or reseated.

```cpp
#include <functional>
#include <vector>
#include <algorithm>

int a = 1, b = 2, c = 3;

// Cannot do: std::vector<int&> — references are not objects
std::vector<std::reference_wrapper<int>> refs = {a, b, c};

// Can sort using references (sorts the original values via refs)
std::sort(refs.begin(), refs.end()); // sorts by the referenced values

// Access the wrapped value
int& ra = refs[0].get(); // explicit .get()
int  v  = refs[0];       // implicit conversion to int&
```

Common uses:
- `std::bind` when you want to pass by reference.
- `std::thread` constructor (pass `std::ref(x)` to pass by reference).
- Storing references in containers.

```cpp
void increment(int& n) { ++n; }
std::thread t(increment, std::ref(a)); // pass a by reference to thread
```

---

### Q10. Explain how pointer-to-member works in C++.

**Answer:**

A pointer-to-member stores the offset of a member within a class, not a raw address. It must be used with an object of the class.

```cpp
struct Point {
    int x = 1;
    int y = 2;
    void print() const { std::cout << x << " " << y << "\n"; }
};

// Pointer to data member
int Point::*px = &Point::x;  // pointer to the 'x' member

Point p{3, 4};
std::cout << p.*px;           // 3 — access through object
std::cout << (&p)->*px;       // 3 — access through pointer

// Pointer to member function
void (Point::*pfn)() const = &Point::print;
(p.*pfn)();                   // calls p.print()
((&p)->*pfn)();               // also calls p.print()
```

Pointer-to-member is used in:
- Generic algorithm frameworks (e.g., sorting by a specific field).
- `std::mem_fn` and `std::invoke` for type-erased member function calls.
- Signal/slot implementations.

---

## Tier 3 — Advanced

### Q11. What are forwarding references (universal references) and how do they differ from rvalue references?

**Answer:**

A **forwarding reference** (Scott Meyers' term: "universal reference") looks like `T&&` but appears in a deduced context. It can bind to both lvalues and rvalues.

The rule: `T&&` is a forwarding reference when `T` is a deduced template parameter (or when using `auto&&`). It is a plain rvalue reference otherwise.

```cpp
// Forwarding reference: T is deduced
template<typename T>
void f(T&& arg) {   // T&& here is a forwarding reference
    // If called with lvalue: T = int&, arg type = int& && = int& (ref collapsing)
    // If called with rvalue: T = int,  arg type = int&&
}

int x = 10;
f(x);        // T = int&, arg is int& (lvalue ref)
f(42);       // T = int,  arg is int&& (rvalue ref)
f(std::move(x)); // T = int, arg is int&&

// auto&& is also a forwarding reference
auto&& ref = x;  // binds to lvalue: ref is int&
auto&& rref = 42; // binds to rvalue: rref is int&&

// NOT a forwarding reference: Widget&& is always rvalue ref (T is not deduced)
void g(Widget&& w); // always rvalue ref
```

**Reference collapsing rules:**
- `T& &` → `T&`
- `T& &&` → `T&`
- `T&& &` → `T&`
- `T&& &&` → `T&&`

---

### Q12. Explain `std::move`. Does it actually move anything?

**Answer:**

`std::move` does **not** move anything. It is an unconditional cast to an rvalue reference (`static_cast<T&&>`). The actual moving happens in the move constructor or move assignment operator that is subsequently called.

```cpp
template<typename T>
constexpr std::remove_reference_t<T>&& move(T&& t) noexcept {
    return static_cast<std::remove_reference_t<T>&&>(t);
}

std::string s = "hello";
std::string t = std::move(s); // std::move casts s to string&&
                               // string's move constructor does the actual move
// After the move, s is in a valid but unspecified state
// For std::string: s is typically empty
```

**Key insight:** After `std::move(s)`, `s` is still a valid object. You can assign to it again or call operations that do not presuppose a particular state. You just cannot rely on its value.

```cpp
// Common mistake: using a moved-from object
std::vector<int> v = {1, 2, 3};
auto w = std::move(v);
v.push_back(4); // OK: v is valid but unspecified (likely empty after move)
                // v now contains {4}
```

---

### Q13. What are the value categories in C++ (lvalue, rvalue, xvalue, prvalue, glvalue)?

**Answer:**

C++11 formalised a taxonomy of expressions:

```
      expression
     /          \
  glvalue      rvalue
  /    \       /    \
lvalue  xvalue  prvalue
```

- **lvalue (locator value):** Has identity and is not movable-from. Has a name or address. `x`, `arr[i]`, `*ptr`, function returning `T&`.
- **prvalue (pure rvalue):** No identity, can be moved from. Temporaries, literals (`42`, `true`), function returning by value.
- **xvalue (expiring value):** Has identity but can be moved from. Result of `std::move(x)`, function returning `T&&`, member access on rvalue.
- **glvalue (generalised lvalue):** lvalue or xvalue — has identity.
- **rvalue:** prvalue or xvalue — can be moved from.

```cpp
int x = 5;            // x is lvalue, 5 is prvalue
int& r = x;           // r is lvalue
int&& rr = std::move(x); // std::move(x) is xvalue, rr is lvalue

struct S { int m; };
S{}.m;                // S{} is prvalue, S{}.m is xvalue (member of rvalue)
```

**Practical impact:**
- Only glvalues can have `&` applied to get their address.
- Only rvalues bind to `T&&` parameters.
- C++17 guarantees copy elision for prvalues (materialization is deferred).

---

### Q14. What is the aliasing problem with pointers and how does `restrict` relate to C++?

**Answer:**

**Aliasing** occurs when two pointers of compatible types point to the same memory. The C++ standard allows the compiler to assume that pointers of different types (with some exceptions) do not alias — this is the **strict aliasing rule**.

```cpp
// Violates strict aliasing — undefined behaviour
int x = 10;
float* fp = reinterpret_cast<float*>(&x); // UB to dereference fp
*fp = 3.14f; // UB

// Safe: char* can alias anything (exception to strict aliasing)
char* cp = reinterpret_cast<char*>(&x);
*cp = 0; // OK: char aliasing is permitted

// Safe: std::memcpy for type punning
float y;
std::memcpy(&y, &x, sizeof(float)); // defined behaviour
// or use std::bit_cast<float>(x) in C++20
```

**`restrict` in C++:** `restrict` is a C99 keyword not in the C++ standard. Compilers (GCC, Clang) offer `__restrict__` as an extension. It tells the compiler a pointer has no aliases, enabling better optimisation. In C++, the idiomatic alternative is to avoid aliasing by design and rely on the compiler's type-based alias analysis.

---

### Q15. What is `std::launder` and why was it introduced?

**Answer:**

`std::launder` (C++17, `<new>`) is a hint to the compiler that a pointer to an object at a given address is valid even when the compiler might otherwise assume the object at that address has not changed or is of a different type.

The primary use case arose with `const` member variables and placement new:

```cpp
#include <new>

struct Fixed {
    const int value;
};

alignas(Fixed) unsigned char buf[sizeof(Fixed)];

// Place a Fixed object
Fixed* p = new (buf) Fixed{42};
std::cout << p->value; // 42

// Destroy and replace with a new object
p->~Fixed();
Fixed* p2 = new (buf) Fixed{99};

// Without std::launder: the compiler may assume *p still has value 42
// because 'value' is const and the compiler cached the old value
// p2 == p (same address), but reading through p2 may give 42 due to optimisation

// Correct: use std::launder to indicate a new object lives at this address
Fixed* p3 = std::launder(p2);
std::cout << p3->value; // guaranteed 99
```

`std::launder` is a barrier to the compiler's object-lifetime optimisations. It is mostly needed in:
- Allocators doing placement new over `const`-member objects.
- Union-based type punning.
- Advanced metaprogramming with aligned storage.

---

### Q16. How does `std::span` relate to pointers and references, and why is it preferred?

**Answer:**

`std::span<T>` (C++20, `<span>`) is a non-owning view over a contiguous sequence of elements — essentially a `{T*, size_t}` pair. It replaces the common `(T* data, size_t len)` parameter pairs.

```cpp
#include <span>
#include <vector>
#include <array>

void process(std::span<int> data) {
    for (int& x : data) x *= 2;
}

int arr[] = {1, 2, 3, 4, 5};
std::vector<int> vec = {1, 2, 3};
std::array<int, 3> arr2 = {10, 20, 30};

process(arr);   // decays to pointer + size automatically
process(vec);   // works with vector
process(arr2);  // works with array

// Fixed-size span (extent known at compile time)
std::span<int, 5> fixed_span(arr);
// fixed_span.size() is 5 at compile time — bounds-checked access possible

// Read-only view
void read_only(std::span<const int> data);
```

**Advantages over raw pointers:**
- Carries size information — no separate length parameter.
- Enables range-for, iterator-based algorithms.
- Prevents many off-by-one and buffer overrun bugs.
- Zero overhead — no virtual dispatch, no heap allocation.

**Pitfall:** `std::span` does not own data; the underlying data must outlive the span.

---

### Q17. Describe the smart pointer hierarchy and when to use each.

**Answer:**

Modern C++ replaces most raw pointer ownership with smart pointers:

**`std::unique_ptr<T>`** — sole ownership, zero overhead over raw pointer.
```cpp
auto p = std::make_unique<Widget>(args...);
// Cannot copy; can move
auto q = std::move(p); // p is now null; q owns the Widget
```

**`std::shared_ptr<T>`** — shared ownership via reference counting.
```cpp
auto sp1 = std::make_shared<Widget>();
auto sp2 = sp1; // ref count = 2
// Widget destroyed when last shared_ptr goes out of scope
```

**`std::weak_ptr<T>`** — non-owning observer of a shared_ptr-managed object. Breaks cycles.
```cpp
std::weak_ptr<Widget> wp = sp1;
if (auto locked = wp.lock()) { // locked is shared_ptr; returns null if expired
    locked->use();
}
```

**Decision guide:**

| Scenario | Use |
|---|---|
| Single owner, heap-allocated | `unique_ptr` |
| Shared ownership | `shared_ptr` |
| Cache / break cycle with `shared_ptr` | `weak_ptr` |
| Non-owning observer of any object | raw pointer or reference (document the lifetime!) |
| Stack-allocated, lifetime clear | reference or `std::span` |

**Never use `new`/`delete` directly** unless implementing a low-level allocator or container.

---

### Q18. What is pointer provenance and how does it affect compiler optimisations?

**Answer:**

**Pointer provenance** is the formal concept that a pointer's validity is tied to the specific object it was derived from. Two pointers with the same address value are not necessarily interchangeable if they have different provenance.

```cpp
int x = 1;
int y = 2;

// The compiler may lay these out adjacent in memory
// &x + 1 might equal &y numerically, but:
int* p = &x + 1; // one-past-end of x: valid for comparison, NOT for dereference
*p = 99;         // UB: p has provenance from x, not y

// Even though &y == &x + 1 numerically, the access through p is UB
// because p's provenance is for x's one-element "array"

// Correct way to get a pointer to y:
int* py = &y;
*py = 99; // OK
```

**Why it matters for compilers:** The compiler uses provenance to reason that accesses through `&x` cannot affect `y`, enabling constant folding, load elimination, and hoisting of reads out of loops.

The C++ standard defines these rules through the abstract machine; the compiler implements optimisations that are only valid under the provenance model. Violating provenance (via pointer arithmetic past object bounds, illegal casts) produces subtle bugs that optimised builds expose.

---

### Q19. What is the "rebinding" problem with references in class members and how do you solve it?

**Answer:**

References as class members cannot be rebound after initialisation. This prevents assignment:

```cpp
struct Ref {
    int& r;
    Ref(int& x) : r(x) {}
    // Compiler-generated copy assignment is DELETED because you cannot
    // rebind a reference member
};

int a = 1, b = 2;
Ref ra(a), rb(b);
ra = rb; // ERROR: Ref::operator= is implicitly deleted
```

**Solutions:**

1. **Use a pointer instead** (if null is acceptable or ownership is external):
```cpp
struct WithPtr {
    int* p;
    WithPtr(int& x) : p(&x) {}
    // Copy/assignment work normally
};
```

2. **Use `std::reference_wrapper`** (if you want reference semantics with assignability):
```cpp
#include <functional>
struct WithRef {
    std::reference_wrapper<int> r;
    WithRef(int& x) : r(x) {}
    // r = std::ref(y); // can reseat
};
```

3. **Rethink the design** — if the class "owns" the data, store by value; if it borrows, a raw pointer with clear lifetime documentation is often clearest.

---

### Q20. What are the rules for initialising references, and what code would be ill-formed?

**Answer:**

```cpp
// VALID initialisations
int x = 5;
int& r1 = x;              // lvalue ref to lvalue
const int& r2 = 5;        // const lvalue ref to prvalue (extends lifetime)
const int& r3 = x;        // const lvalue ref to lvalue
int&& r4 = 5;             // rvalue ref to prvalue (extends lifetime)
int&& r5 = std::move(x);  // rvalue ref to xvalue

// ILL-FORMED
// int& r6 = 5;            // ERROR: non-const lvalue ref cannot bind to rvalue
// int& r7 = (int)x;       // ERROR: (int)x is a prvalue temporary
// int&& r8 = x;           // ERROR: rvalue ref cannot bind to lvalue

// Subtlety: const ref to derived binds to base slice
struct Base {};
struct Derived : Base {};
Derived d;
const Base& rb = d; // OK: d is lvalue, Derived IS-A Base

// Reference initialisation in function parameters follows the same rules
void f(int& x);
f(5);            // ERROR: cannot bind non-const ref to rvalue
f(x);            // OK

void g(const int& x);
g(5);            // OK: const ref extends temporary's lifetime
```

**Common interview trap:** Asking whether `int& r = static_cast<int&>(some_double)` is valid. `static_cast<int&>` on a `double` creates an `int` temporary (via conversion), but binding a non-const reference to a temporary is ill-formed. The compiler catches this.

---

## Quick Reference Summary

| Topic | Key Rule |
|---|---|
| References | Must initialise, cannot reseat, no null |
| Pointers | Can be null, can reseat, require `*` to dereference |
| `nullptr` | Type `std::nullptr_t`, always prefer over `NULL`/`0` |
| `const T&` | Binds to both lvalues and rvalues; extends temporary lifetime |
| Dangling | Never return local by reference; be careful with temporaries |
| `T&&` (deduced) | Forwarding reference — binds to both; use `std::forward` |
| `std::move` | Cast only; actual move done by move constructor/assignment |
| `std::span` | Non-owning view; prefer over `(T*, size_t)` pairs |
| Smart pointers | `unique_ptr` for sole ownership; `shared_ptr` for shared; `weak_ptr` to break cycles |
