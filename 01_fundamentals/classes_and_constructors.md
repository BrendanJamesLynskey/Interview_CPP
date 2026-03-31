# Classes and Constructors

## Overview

Class design and the special member functions are among the most tested topics in C++ interviews. This file covers the full constructor/destructor lifecycle, the Rule of Five, member initializer list subtleties, `explicit`, `default`/`delete`, aggregate and POD types, and trivially copyable types. Questions are organised into three difficulty tiers.

---

## Tier 1 — Fundamentals

### Q1. What are the six special member functions in C++11 and when are they implicitly generated?

**Answer:**

The six special member functions are:

| Member | Implicitly declared when... |
|---|---|
| Default constructor | No user-declared constructor exists |
| Copy constructor | No user-declared move constructor/assignment exists |
| Copy assignment | No user-declared move constructor/assignment exists |
| Destructor | Always (unless user declares one) |
| Move constructor | No user-declared copy/move/destructor exists |
| Move assignment | No user-declared copy/move/destructor exists |

```cpp
struct Trivial {
    int x, y;
    // All six are implicitly generated and are trivial
};

struct WithDestructor {
    ~WithDestructor() {} // user-declared destructor
    // Move constructor and move assignment are NOT generated (suppressed)
    // Copy constructor and copy assignment ARE generated (deprecated behaviour)
};

struct WithMove {
    WithMove(WithMove&&) noexcept = default; // user-declared move constructor
    // Copy constructor: still generated (move does not suppress copy in C++11)
    // Move assignment: NOT generated (user declared move constructor)
};
```

**The Rule of Five:** If you declare any of {copy constructor, copy assignment, move constructor, move assignment, destructor}, you should explicitly declare all five. Letting the compiler silently suppress or generate deprecated versions leads to bugs.

---

### Q2. What is a member initializer list and why should you use it instead of assignment in the constructor body?

**Answer:**

A **member initializer list** initialises members before the constructor body runs. The constructor body performs *assignment* to already-constructed members.

```cpp
class Widget {
    std::string name;
    const int id;
    int& ref;

    // WRONG: assignment in body — name is default-constructed, then assigned
    Widget(std::string n, int i, int& r) {
        name = n;   // name was default-constructed (empty string), now assigned
        // id = i;  // ERROR: const member cannot be assigned
        // ref = r; // ERROR: reference member cannot be rebound
    }

    // CORRECT: member initializer list
    Widget(std::string n, int i, int& r)
        : name(std::move(n))  // constructed directly from moved argument
        , id(i)               // const member: MUST use initializer list
        , ref(r)              // reference member: MUST use initializer list
    {}
};
```

**Performance:** For non-trivial types, the initializer list avoids default construction followed by copy/move assignment. For `std::string`, `std::vector`, etc., this can be a meaningful difference.

**Mandatory cases for initializer list:**
- `const` members (no default constructor, cannot assign to const).
- Reference members (must bind at construction, cannot rebind).
- Base class with no default constructor.
- Members that are expensive to default-construct.

---

### Q3. What is the order of member initialisation and why does it matter?

**Answer:**

Members are initialised in the order they are **declared in the class**, regardless of the order in the initializer list. The compiler will warn (with `-Wreorder`) if the list order differs from declaration order.

```cpp
class Danger {
    int length;
    int* data;

public:
    // BUG: initializer list order is length, data — but length appears first
    // in declarations, so length is initialised first. This is correct here.
    // The danger appears when data depends on length being initialised:
    Danger(int n)
        : data(new int[n]) // WRONG ORDER in list: data initialised before length
        , length(n)        // length is declared AFTER data — initialised second
    {}
    // Because length is declared AFTER data, length is initialised second.
    // Accessing length during data's initialiser would read uninitialised memory.
};

class Correct {
    int length;  // declared first
    int* data;   // declared second

public:
    Correct(int n)
        : length(n)          // length initialised first (matches declaration order)
        , data(new int[n])   // data initialised second; length is valid here
    {}
};
```

**Interview gotcha:** The question "does reordering the initializer list affect behaviour?" — the answer is no for the *order of initialisation* (that is fixed by declaration order), but yes for *which values are used* if initializers reference other members.

---

### Q4. What does the `explicit` keyword do and when should you use it?

**Answer:**

`explicit` prevents implicit conversions and copy-initialisation via a constructor (or conversion operator). Without it, single-argument constructors create implicit conversion paths that cause surprising behaviour.

```cpp
struct Implicit {
    int value;
    Implicit(int v) : value(v) {} // implicit conversion from int
};

struct Explicit {
    int value;
    explicit Explicit(int v) : value(v) {}
};

void f(Implicit i) {}
void g(Explicit e) {}

f(42);          // OK: 42 implicitly converted to Implicit(42)
// g(42);       // ERROR: explicit constructor not considered for implicit conversion
g(Explicit{42}); // OK: direct initialisation
g(static_cast<Explicit>(42)); // OK: explicit cast

// Copy vs direct initialisation
Implicit i1 = 42;  // OK: copy-init uses implicit constructor
// Explicit e1 = 42; // ERROR: copy-init blocked by explicit

// Multi-argument explicit (C++11)
struct Vec2 {
    explicit Vec2(double x, double y) : x(x), y(y) {}
    double x, y;
};
// Vec2 v = {1.0, 2.0}; // ERROR (explicit blocks aggregate-like brace-init for ctors)
Vec2 v{1.0, 2.0};       // OK: direct-list-initialisation
```

**Rule of thumb:** Make every single-argument constructor `explicit` unless implicit conversion is genuinely desirable and documented (e.g., `std::string` from `const char*` — but even that is debated).

---

### Q5. What is the difference between `= default` and `= delete`?

**Answer:**

`= default` asks the compiler to generate the function with its default implementation. `= delete` marks the function as deleted — calling it is a compile-time error.

```cpp
struct NoCopy {
    NoCopy() = default;                    // generate default constructor
    NoCopy(const NoCopy&) = delete;        // copy constructor deleted
    NoCopy& operator=(const NoCopy&) = delete; // copy assignment deleted
    NoCopy(NoCopy&&) = default;            // move constructor: default generated
};

NoCopy a;
// NoCopy b = a;   // ERROR: copy constructor is deleted
NoCopy c = std::move(a); // OK: move constructor works

// = delete also works for non-special functions to prevent certain overloads
struct OnlyInt {
    void process(int x) {}
    void process(double) = delete; // prevent implicit int->double conversion path
};

OnlyInt o;
o.process(42);    // OK
// o.process(3.14); // ERROR: deleted overload selected (double matches better)
```

**`= default` outside class definition:** Can be used in .cpp file to make the default implementation non-inline, reducing compilation dependencies. The function is still trivial only if declared `= default` in the class definition.

---

## Tier 2 — Intermediate

### Q6. Explain the Rule of Zero and when it supersedes the Rule of Five.

**Answer:**

**Rule of Zero:** If your class does not directly manage a resource (memory, file handle, socket, mutex), define none of the five special members. Let the compiler generate them, and rely on member types (smart pointers, RAII wrappers) to handle resource management.

```cpp
// Rule of Zero in action: no special members needed
class Configuration {
    std::string name;
    std::vector<std::string> options;
    std::unique_ptr<Logger> logger;

    // No destructor: unique_ptr destructs Logger
    // No copy constructor: unique_ptr is move-only => Configuration is move-only
    // No copy assignment: same
    // No move constructor: compiler generates correct one
    // No move assignment: compiler generates correct one
};

// Rule of Five: needed when class directly manages a resource
class Buffer {
    char* data;
    size_t size;

public:
    ~Buffer()                          { delete[] data; }
    Buffer(const Buffer& o)            : data(new char[o.size]), size(o.size)
                                       { std::memcpy(data, o.data, size); }
    Buffer& operator=(const Buffer& o) { Buffer tmp(o); swap(tmp); return *this; }
    Buffer(Buffer&& o) noexcept        : data(o.data), size(o.size)
                                       { o.data = nullptr; o.size = 0; }
    Buffer& operator=(Buffer&& o) noexcept {
        Buffer tmp(std::move(o)); swap(tmp); return *this;
    }
private:
    void swap(Buffer& o) noexcept {
        std::swap(data, o.data); std::swap(size, o.size);
    }
};
```

**Guidance:** Prefer the Rule of Zero. Wrap resources in RAII types (unique_ptr, shared_ptr, file wrappers) and let them handle the Rule of Five internally.

---

### Q7. What is a delegating constructor and what are its restrictions?

**Answer:**

A **delegating constructor** (C++11) initialises itself by calling another constructor of the same class. This eliminates code duplication in overloaded constructors.

```cpp
class Server {
    std::string host;
    int port;
    bool tls;

public:
    // Target constructor: does the real work
    Server(std::string h, int p, bool t)
        : host(std::move(h)), port(p), tls(t) {
        validate(); // called once
    }

    // Delegating constructors
    Server(std::string h, int p)
        : Server(std::move(h), p, false) {} // delegates to target

    Server()
        : Server("localhost", 8080) {} // chains through to target

private:
    void validate() {
        if (port < 0 || port > 65535) throw std::invalid_argument("bad port");
    }
};
```

**Restrictions:**
1. A delegating constructor's initializer list must contain exactly one element — the delegated-to constructor call.
2. You cannot add other member initializers: `Server() : Server("x", 80), extra(1) {}` — ERROR.
3. If the delegated-to constructor throws, the destructor of the delegating class is called (because the object was fully constructed by the delegated constructor).

---

### Q8. Explain aggregate initialisation and what makes a class an aggregate.

**Answer:**

An **aggregate** (C++20 definition) is a class with:
- No user-declared constructors (not just user-provided; `= default` is OK in C++20).
- No private or protected non-static data members.
- No virtual functions.
- No virtual, private, or protected base classes.

Aggregates support brace-initialisation without any constructor:

```cpp
struct Point {
    double x, y, z;
};

Point p = {1.0, 2.0, 3.0}; // aggregate init
Point p2{4.0, 5.0};        // z is zero-initialised

// C++17: aggregates with base classes
struct ColorPoint : Point {
    int color;
};
ColorPoint cp = {{1.0, 2.0, 3.0}, 0xFF0000}; // nested braces for base

// NOT an aggregate (user-provided constructor)
struct NotAggregate {
    int x;
    NotAggregate(int v) : x(v) {}
};
// NotAggregate na = {5}; // ERROR in C++20 (was OK in C++11/14 with a twist)
```

**Evolution note:** The definition of aggregate changed significantly between C++11, C++14, C++17, and C++20. C++20 prohibits user-declared constructors (even deleted ones) from making a class an aggregate.

---

### Q9. What is a POD type and how does it differ from a trivially copyable type?

**Answer:**

These are distinct (but related) concepts:

**Trivially copyable:** A type that can be safely copied with `memcpy`. Requires:
- No non-trivial copy/move constructors or assignment operators.
- No non-trivial destructor.
- Members themselves trivially copyable.

**Trivial type:** Trivially copyable AND has a trivial default constructor.

**Standard layout type:** Members all have same access control, no virtual functions/bases, no base class with the same type as first member, etc. Guarantees a predictable memory layout compatible with C.

**POD (Plain Old Data):** Both trivial AND standard layout. In C++20, the POD concept is deprecated; use the above more precise terms.

```cpp
#include <type_traits>

struct POD { int x; double y; };
static_assert(std::is_trivially_copyable_v<POD>);
static_assert(std::is_standard_layout_v<POD>);
// std::is_pod_v<POD> is deprecated in C++20

struct NotTrivial {
    std::string s; // string has non-trivial copy constructor
};
static_assert(!std::is_trivially_copyable_v<NotTrivial>);

struct VirtualFn {
    virtual void f();
};
static_assert(!std::is_standard_layout_v<VirtualFn>); // has vtable pointer
```

**Why it matters:** Trivially copyable types can be:
- Copied with `memcpy`/`memmove`.
- Sent over network/IPC without serialisation.
- Stored in shared memory.
- Optimised more aggressively by the compiler.

---

### Q10. What happens when an exception is thrown in a constructor? Is the destructor called?

**Answer:**

If a constructor throws, the object is considered **not fully constructed**, so its destructor is **not** called. However, destructors for all fully-constructed sub-objects (base classes and member objects) are called.

```cpp
struct Resource {
    Resource() { std::cout << "Resource()\n"; }
    ~Resource() { std::cout << "~Resource()\n"; }
};

struct Problematic {
    Resource r1;   // constructed first
    Resource r2;   // constructed second
    int* data;

    Problematic() : r1(), r2(), data(new int[100]) {
        throw std::runtime_error("oops"); // constructor throws after all members init
    }
    ~Problematic() {
        delete[] data; // THIS IS NOT CALLED if constructor threw
    }
};

// Output when constructing Problematic:
// Resource()   <- r1 constructed
// Resource()   <- r2 constructed
// ~Resource()  <- r2 destroyed (reverse order)
// ~Resource()  <- r1 destroyed
// data is LEAKED because ~Problematic() is not called!
```

**Solution:** Use smart pointers:
```cpp
struct Safe {
    Resource r1, r2;
    std::unique_ptr<int[]> data; // destructor called if Safe's ctor throws after this

    Safe() : r1(), r2(), data(std::make_unique<int[]>(100)) {
        throw std::runtime_error("oops"); // data's destructor is called — no leak
    }
};
```

This is the core motivation for RAII and the Rule of Zero.

---

### Q11. What is the copy-and-swap idiom and why is it used for copy assignment?

**Answer:**

The **copy-and-swap idiom** implements copy assignment using a copy constructor and a non-throwing swap, providing strong exception safety and eliminating self-assignment issues.

```cpp
class Buffer {
    char* data;
    size_t size;

    friend void swap(Buffer& a, Buffer& b) noexcept {
        using std::swap;
        swap(a.data, b.data);
        swap(a.size, b.size);
    }

public:
    Buffer(size_t n) : data(new char[n]), size(n) {}
    ~Buffer() { delete[] data; }

    // Copy constructor: may throw (allocation)
    Buffer(const Buffer& o) : data(new char[o.size]), size(o.size) {
        std::memcpy(data, o.data, size);
    }

    // Copy-and-swap: pass by value (uses copy constructor), then swap
    Buffer& operator=(Buffer o) noexcept { // o is a copy
        swap(*this, o);        // swap resources: o now holds our old data
        return *this;          // o's destructor releases old data
    }

    // Move assignment: same idiom (pass by value invokes move constructor)
    // operator=(Buffer o) handles both copy and move assignment!
};

Buffer b1(100), b2(200);
b1 = b2;            // copy: b2 is copied into o, then swapped
b1 = std::move(b2); // move: b2 is moved into o (cheap), then swapped
b1 = b1;            // self-assignment safe: copy of self, then swap
```

**Trade-off:** The unified `operator=(Buffer o)` makes an unconditional copy/move. For move assignment specifically, this is slightly less optimal than a direct in-place move (because it still allocates and destructs). Separate copy and move assignments can be slightly faster but require more code.

---

## Tier 3 — Advanced

### Q12. Explain the interaction between virtual functions and constructors/destructors.

**Answer:**

During construction and destruction, virtual dispatch is resolved to the **currently-being-constructed class**, not the most-derived class. This prevents the use of overridden functions before they are set up.

```cpp
struct Base {
    virtual void init() { std::cout << "Base::init\n"; }
    Base() { init(); } // calls Base::init, NOT Derived::init
};

struct Derived : Base {
    int value = 42;
    void init() override { std::cout << "Derived::init, value=" << value << "\n"; }
    // If Base() called Derived::init, 'value' would not yet be initialised!
};

Derived d;
// Output: Base::init
// NOT: Derived::init — virtual dispatch is "switched off" during Base's ctor
```

**Why this is the right behaviour:** `Derived::init` might access `Derived`'s members, which are not yet constructed when `Base`'s constructor runs (base is constructed before derived members). Allowing the override would lead to use of uninitialised data.

**Implication:** Do not call virtual functions in constructors/destructors. Use a two-phase initialisation pattern (factory function + `init()` call) when you need derived-class behaviour during initialisation:

```cpp
struct SafeBase {
    virtual void post_init() {}
    static auto create() {
        auto obj = std::make_unique<SafeDerived>();
        obj->post_init(); // called after full construction
        return obj;
    }
};
```

---

### Q13. What is the "most vexing parse" and how do you avoid it?

**Answer:**

The **most vexing parse** (coined by Scott Meyers) is when C++ parses what looks like an object definition as a function declaration because the grammar is ambiguous.

```cpp
// Intended: construct a Widget with a default-constructed Helper argument
Widget w(Helper()); // PARSED AS: function 'w' taking a function-ptr argument,
                     // returning Widget. NOT a Widget object!

// Similarly:
std::ifstream ifs(std::string("file.txt")); // Intended: construct ifstream
// May be parsed as a function declaration taking a std::string (*)() parameter

// Solutions:
Widget w1((Helper())); // extra parentheses force expression context
Widget w2{Helper{}};   // brace initialisation — always an object definition
Widget w3 = Widget(Helper()); // assignment syntax

// Modern C++ best practice: use brace init
Widget w4{};           // unambiguous: value-initialised Widget
```

**Brace initialisation gotcha:** `std::vector<int> v{10}` creates a vector with one element (10), not 10 elements. Prefer `std::vector<int>(10)` for size-based construction and `{...}` for element-list construction.

---

### Q14. How does NRVO (Named Return Value Optimisation) interact with constructors?

**Answer:**

**NRVO** allows the compiler to construct a local variable directly in the return slot (the caller's stack frame or output register), eliding the copy/move constructor entirely.

```cpp
Widget make_widget() {
    Widget w;          // may be constructed directly in caller's storage
    w.setup();
    return w;          // copy/move constructor may be elided
}

Widget x = make_widget(); // copy/move elision: Widget constructed exactly once
```

**Rules for NRVO eligibility:**
- The returned object must be a named local variable.
- All return paths must return the same object (or the compiler picks the one it can optimise).
- The return type must match (no implicit conversion).

**C++17 mandatory copy elision (RVO):** For unnamed temporaries (prvalues), copy elision is **mandatory**, not just permitted:
```cpp
Widget make() { return Widget{}; } // Widget{} is a prvalue: mandatory elision in C++17
Widget w = make(); // guaranteed: exactly one constructor call
```

**Impact:** Do not write `return std::move(w)` for a local variable — this **prevents** NRVO because it turns the lvalue `w` into an xvalue, losing the named-variable property. The compiler then uses the move constructor instead of eliding entirely.

---

### Q15. What is the difference between value initialisation, default initialisation, and zero initialisation?

**Answer:**

These initialisation modes have distinct rules and produce different results for built-in types:

**Zero initialisation:** Sets all bits to zero. Happens for static/thread-local objects, and as part of value initialisation for POD types.

**Default initialisation:** For class types, calls the default constructor. For built-in types (`int`, `double`, etc.), leaves the value **indeterminate** (garbage).

**Value initialisation:** For class types with a user-declared default constructor, calls it. For class types without one (aggregates), zero-initialises members. For built-in types, zero-initialises.

```cpp
int a;           // default init: indeterminate (UB to read before assigning)
int b{};         // value init: zero (0)
int c = int();   // value init: zero (0)

struct POD { int x; double y; };
POD p;           // default init: p.x and p.y are indeterminate
POD q{};         // value init: p.x = 0, p.y = 0.0
POD r = POD();   // value init: same as q

struct WithCtor {
    int x;
    WithCtor() : x(42) {}
};
WithCtor w;      // default init: calls constructor, x = 42
WithCtor v{};    // value init: also calls constructor, x = 42

// Static objects: always zero-initialised before any other initialisation
static int s;    // s == 0 guaranteed
```

**Key interview point:** `int x;` in a function body is default-initialised (indeterminate). `int x{};` or `int x = 0;` are value/direct initialised (zero). Reading from an uninitialised `int` is undefined behaviour.

---

### Q16. Explain how `std::initializer_list` constructors interact with regular constructors.

**Answer:**

When brace-init syntax `{}` is used and the class has a constructor taking `std::initializer_list`, that constructor is **strongly preferred** over other constructors, even if it requires narrowing conversions.

```cpp
struct Widget {
    Widget(int n)                          { std::cout << "int " << n << "\n"; }
    Widget(std::initializer_list<int> il)  { std::cout << "ilist size=" << il.size() << "\n"; }
};

Widget a(5);    // calls Widget(int 5)
Widget b{5};    // calls Widget(initializer_list<int>{5}) — ilist preferred!
Widget c{1,2,3}; // calls Widget(initializer_list<int>{1,2,3})

// std::vector demonstrates the classic problem:
std::vector<int> v1(10);    // 10 elements, all 0
std::vector<int> v2{10};    // 1 element with value 10
std::vector<int> v3{10, 20}; // 2 elements: 10, 20

// The ilist constructor wins even if a narrowing conversion occurs:
struct Narrowing {
    Narrowing(std::initializer_list<int> il) {}
    Narrowing(long l) {}
};
Narrowing n{5L}; // calls ilist ctor (5L narrowed to int — a warning, not error)
```

**Implication for generic code:** `T{args...}` and `T(args...)` behave differently when `T` has an initializer_list constructor. Prefer `T(args...)` in template code when you want to call specific constructors.

---

### Q17. What is an implicitly-defined move constructor and when is it generated vs deleted vs suppressed?

**Answer:**

The rules for implicit move constructor generation are more restrictive than for copy:

**Generated as `= default`** when all of:
- No user-declared copy constructor.
- No user-declared copy assignment.
- No user-declared move assignment.
- No user-declared destructor.

**Deleted** when:
- A member or base class has a deleted or inaccessible move constructor.
- A member or base class has a deleted or inaccessible destructor.

**Suppressed (not declared)** when:
- User declares a copy constructor, copy assignment, or destructor.

```cpp
struct A {
    std::string s;
    // Move constructor: generated (no user-declared specials)
    // A(A&&) = default; -- implicit
};

struct B {
    std::string s;
    ~B() {} // user-declared destructor
    // Move constructor: NOT generated (suppressed)
    // B(B&&) is not declared
    // B b2 = std::move(b1); uses copy constructor (falls back)
};

struct C {
    std::unique_ptr<int> p;
    // Move constructor: generated (unique_ptr is move-only, but that's OK)
    // unique_ptr's move ctor is not deleted
    // unique_ptr's copy ctor IS deleted => C's copy ctor is deleted too
};

// Check with type traits:
static_assert(std::is_move_constructible_v<A>);
static_assert(std::is_move_constructible_v<B>); // B IS move-constructible via copy!
static_assert(!std::is_copy_constructible_v<C>);
static_assert(std::is_move_constructible_v<C>);
```

---

### Q18. What is the role of `noexcept` on move constructors and why does it matter for `std::vector`?

**Answer:**

`std::vector` (and other containers) must provide the **strong exception guarantee** for operations like `push_back` and `resize`. When reallocating, they need to move elements from the old buffer to the new one. If the move constructor can throw, a partial move leaves the old buffer in an inconsistent state — the strong guarantee is violated.

Therefore, `std::vector` uses the move constructor **only if it is marked `noexcept`**. Otherwise, it falls back to the copy constructor.

```cpp
struct NoexceptMove {
    NoexceptMove(NoexceptMove&&) noexcept = default; // vector will move
};

struct ThrowableMove {
    ThrowableMove(ThrowableMove&&) {} // may throw: vector will COPY instead
};

std::vector<NoexceptMove> v1;
v1.push_back(NoexceptMove{}); // uses move constructor on realloc

std::vector<ThrowableMove> v2;
v2.push_back(ThrowableMove{}); // uses copy constructor on realloc — even if slower!

// Verify with type traits:
static_assert(std::is_nothrow_move_constructible_v<NoexceptMove>);
static_assert(!std::is_nothrow_move_constructible_v<ThrowableMove>);
```

**Best practice:** Always mark move constructors and move assignment operators `noexcept` if they cannot throw (which they almost never can — they just move pointers/handles). Use `= default` when possible, which automatically propagates `noexcept` from member moves.

---

### Q19. Explain `std::construct_at`, placement new, and manual object lifetime management.

**Answer:**

In low-level code (allocators, containers, `std::optional` internals), you may need to construct objects in pre-allocated memory:

```cpp
#include <memory>

// Placement new: constructs an object at a specified memory location
alignas(int) unsigned char buf[sizeof(int)];
int* p = new (buf) int(42); // constructs int at buf
std::cout << *p; // 42
p->~int();        // explicitly destroy (required before reusing the storage)

// std::construct_at (C++20): constexpr-friendly placement new wrapper
int* p2 = std::construct_at(reinterpret_cast<int*>(buf), 99);
std::destroy_at(p2); // equivalent to p2->~int()

// std::uninitialized_copy family for ranges:
std::vector<int> src = {1, 2, 3};
alignas(int) unsigned char dest[3 * sizeof(int)];
int* arr = reinterpret_cast<int*>(dest);
std::uninitialized_copy(src.begin(), src.end(), arr);
std::destroy(arr, arr + 3); // destroy range

// std::allocator_traits for generic allocator-aware construction:
std::allocator<int> alloc;
int* mem = alloc.allocate(1);
std::allocator_traits<std::allocator<int>>::construct(alloc, mem, 7);
std::allocator_traits<std::allocator<int>>::destroy(alloc, mem);
alloc.deallocate(mem, 1);
```

**Lifetime rules:**
- An object's lifetime begins when its storage is allocated AND its constructor completes (or for trivial types, when storage is obtained).
- Using a pointer to access an object before its lifetime begins or after it ends is UB.
- After destruction, the storage is still valid — you can construct a new object there.

---

### Q20. What are the differences between `struct` and `class` in C++, and what are the best practices?

**Answer:**

In C++, `struct` and `class` are identical except for two defaults:

| | `struct` | `class` |
|---|---|---|
| Default member access | `public` | `private` |
| Default base class access | `public` | `private` |

```cpp
struct S {
    int x; // public by default
};

class C {
    int x; // private by default
};

struct Base {};
struct DerivedS : Base {}; // public inheritance by default
class DerivedC : Base {};  // private inheritance by default!
```

**Idiomatic usage:**
- Use `struct` for passive data structures (aggregates, PODs, DTOs) with all-public members.
- Use `class` for types with invariants to maintain (private data, controlled access via methods).
- This is a convention; the compiler treats them the same.

```cpp
// Struct: data bundle, no invariants
struct Vertex {
    float x, y, z;
    float u, v;
};

// Class: encapsulated type with invariants
class BankAccount {
    double balance;           // private: invariant — balance >= 0
public:
    void deposit(double amt) {
        if (amt < 0) throw std::invalid_argument("negative deposit");
        balance += amt;
    }
    double get_balance() const { return balance; }
};
```

---

## Quick Reference Summary

| Concept | Key Rule |
|---|---|
| Member init list | Always use; mandatory for `const`/reference members and base classes |
| Init order | Always matches declaration order in class, not initializer list order |
| `explicit` | Apply to all single-argument constructors unless implicit conversion is intentional |
| Rule of Zero | Prefer; let member types manage resources |
| Rule of Five | When you manage a resource directly, declare all five |
| Copy-and-swap | Strong exception safety for copy assignment at cost of one extra move |
| `noexcept` move | Mark move constructor/assignment `noexcept`; enables vector optimisation |
| Delegating ctor | One init-list entry only — the delegation call |
| Aggregate | No user-declared ctors, no private members, no virtual functions |
| POD | Trivial + standard layout; deprecated term in C++20 |
