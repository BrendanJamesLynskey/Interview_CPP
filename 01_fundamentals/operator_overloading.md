# Operator Overloading

## Overview

Operator overloading allows user-defined types to use built-in operator syntax, making code more expressive and natural. This file covers member vs non-member overloads, the friend mechanism, stream operators, comparison operators (including C++20's spaceship operator), increment/decrement, function call and subscript operators, and conversion operators. Questions are organised into three difficulty tiers.

---

## Tier 1 — Fundamentals

### Q1. Which operators can be overloaded in C++ and which cannot?

**Answer:**

Most operators can be overloaded. The non-overloadable operators are:
- `::` (scope resolution)
- `.` (member access)
- `.*` (pointer-to-member dereference)
- `?:` (ternary conditional)
- `sizeof`, `typeid`, `alignof`, `noexcept` (compile-time operators)
- `#`, `##` (preprocessor)

```cpp
// Common overloadable operators and their typical forms:
struct Vector2 {
    double x, y;

    // Arithmetic
    Vector2 operator+(const Vector2& rhs) const { return {x+rhs.x, y+rhs.y}; }
    Vector2 operator-(const Vector2& rhs) const { return {x-rhs.x, y-rhs.y}; }
    Vector2 operator*(double scalar)      const { return {x*scalar, y*scalar}; }
    Vector2& operator+=(const Vector2& rhs) { x+=rhs.x; y+=rhs.y; return *this; }

    // Comparison (pre-C++20)
    bool operator==(const Vector2& rhs) const { return x==rhs.x && y==rhs.y; }
    bool operator!=(const Vector2& rhs) const { return !(*this == rhs); }

    // Subscript
    double& operator[](int i) { return i == 0 ? x : y; }
    const double& operator[](int i) const { return i == 0 ? x : y; }

    // Unary minus
    Vector2 operator-() const { return {-x, -y}; }
};

// Non-member for symmetric operations
Vector2 operator*(double scalar, const Vector2& v) { return v * scalar; }
```

---

### Q2. When should an operator be a member function vs a non-member function?

**Answer:**

**Rules:**
- **Must be member:** `=`, `()`, `[]`, `->`, `->*`, `new`, `delete` (language requirement).
- **Should be non-member:** `<<`, `>>` (stream operators — `ostream` is the left operand, not your class). Also operators where the left operand may need implicit conversion.
- **Prefer non-member (or friend):** Binary arithmetic operators (`+`, `-`, `*`, `/`) where commutativity of conversions is desired.
- **Should be member:** Compound assignment operators (`+=`, `-=`, etc.) because they modify `*this`.

```cpp
class Fraction {
    int num, den;
public:
    Fraction(int n, int d=1) : num(n), den(d) {}

    // Compound assignment: must be member (modifies *this)
    Fraction& operator+=(const Fraction& rhs) {
        num = num * rhs.den + rhs.num * den;
        den = den * rhs.den;
        return *this;
    }

    // Binary addition: prefer non-member so both operands can undergo conversions
    friend Fraction operator+(Fraction lhs, const Fraction& rhs) {
        lhs += rhs;  // reuse += (copy lhs by value, modify, return)
        return lhs;
    }

    // Equality: often made non-member or member — convention varies
    bool operator==(const Fraction& rhs) const {
        return num * rhs.den == rhs.num * den;
    }

    // Stream output: non-member (ostream is left operand)
    friend std::ostream& operator<<(std::ostream& os, const Fraction& f) {
        return os << f.num << "/" << f.den;
    }
};

Fraction a(1, 2), b(1, 3);
Fraction c = a + b;          // calls operator+(a, b)
Fraction d = 1 + b;          // calls operator+(Fraction(1), b) — implicit conversion works!
// Fraction e = a + 1 also works: Fraction(1) for rhs
std::cout << c;              // calls operator<<(cout, c)
```

**The idiom:** Implement `+=` as a member, then implement `+` as a non-member (friend or free function) in terms of `+=`:
```cpp
friend T operator+(T lhs, const T& rhs) { lhs += rhs; return lhs; }
```
This avoids duplication and works correctly with copy elision.

---

### Q3. How do you overload `<<` and `>>` for stream I/O?

**Answer:**

Stream operators must be non-member functions because the stream (`std::ostream`, `std::istream`) is the left operand, and you cannot add member functions to it. They are typically `friend` functions to access private members.

```cpp
#include <iostream>
#include <string>

class Point {
    double x, y;
public:
    Point(double x, double y) : x(x), y(y) {}

    // Output operator: takes ostream by reference, returns it for chaining
    friend std::ostream& operator<<(std::ostream& os, const Point& p) {
        return os << "(" << p.x << ", " << p.y << ")";
    }

    // Input operator: reads from stream, modifies p, returns stream
    friend std::istream& operator>>(std::istream& is, Point& p) {
        char ch; // to consume '(', ',', ')'
        is >> ch >> p.x >> ch >> p.y >> ch;
        if (!is) p = Point{0, 0}; // restore to valid state on failure
        return is;
    }
};

Point p{3.0, 4.0};
std::cout << p << "\n";     // (3, 4)

Point q{0, 0};
std::cin >> q;               // reads "(x, y)" format

// Chaining works because we return the stream reference:
std::cout << p << " and " << q << "\n";
```

**Key points:**
- Return `std::ostream&` (not by value) to support chaining: `cout << a << b`.
- Mark the `Point` parameter as `const` in `<<` (output does not modify).
- For `>>`, handle stream failure gracefully.
- Use `friend` inside the class to access private members, or provide a public interface.

---

### Q4. How do you overload prefix and postfix increment/decrement?

**Answer:**

The language distinguishes prefix and postfix via a dummy `int` parameter for the postfix version:

```cpp
class Counter {
    int count = 0;
public:
    // Prefix ++counter: modify and return reference to *this
    Counter& operator++() {
        ++count;
        return *this;
    }

    // Postfix counter++: save old value, increment, return old value by value
    Counter operator++(int) {     // dummy int parameter distinguishes postfix
        Counter old = *this;      // save current state
        ++(*this);                // reuse prefix ++ (calls operator++())
        return old;               // return saved (old) state
    }

    // Similarly for --
    Counter& operator--() { --count; return *this; }
    Counter operator--(int) { Counter old = *this; --(*this); return old; }

    int value() const { return count; }
};

Counter c;
Counter a = ++c;  // c=1, a=1 (prefix returns incremented value)
Counter b = c++;  // c=2, b=1 (postfix returns pre-increment value)
std::cout << a.value() << " " << b.value() << " " << c.value(); // 1 1 2
```

**Performance note:** Postfix returns by value (cannot return by reference since `old` is a local), which requires a copy. For expensive types, prefer prefix increment. For iterators, this is why `++it` is preferred over `it++` in loop conditions.

---

### Q5. What is the function call operator `operator()` and what is a functor?

**Answer:**

`operator()` allows objects to be called like functions. An object with `operator()` is called a **functor** or **function object**.

```cpp
// Functor for comparison with state
struct AbsLess {
    bool operator()(int a, int b) const {
        return std::abs(a) < std::abs(b);
    }
};

std::vector<int> v = {-3, 1, -5, 2, -1};
std::sort(v.begin(), v.end(), AbsLess{}); // sort by absolute value

// Functor with state: multiplier
class Multiplier {
    int factor;
public:
    explicit Multiplier(int f) : factor(f) {}
    int operator()(int x) const { return x * factor; }
};

Multiplier triple(3);
std::cout << triple(5);  // 15
std::transform(v.begin(), v.end(), v.begin(), Multiplier{2});

// Modern C++: lambdas generate anonymous functors
auto double_it = [](int x) { return x * 2; };
std::transform(v.begin(), v.end(), v.begin(), double_it);
```

**Advantages over function pointers:**
- Can hold state.
- Inline-able by the compiler (no indirect call through pointer).
- Composable.
- Work with generic algorithms via templates.

---

## Tier 2 — Intermediate

### Q6. How do you implement the subscript operator `[]` with correct const overloads?

**Answer:**

The subscript operator should have two versions: one non-const (returns mutable reference) and one const (returns const reference). They must behave identically in terms of indexing logic.

```cpp
class SparseArray {
    std::unordered_map<int, double> data;
    int size_;
public:
    explicit SparseArray(int n) : size_(n) {}

    // Non-const: allows modification (returns reference to map value)
    double& operator[](int i) {
        if (i < 0 || i >= size_) throw std::out_of_range("index out of range");
        return data[i]; // creates entry if missing (default: 0.0)
    }

    // Const: read-only access
    double operator[](int i) const {
        if (i < 0 || i >= size_) throw std::out_of_range("index out of range");
        auto it = data.find(i);
        return it != data.end() ? it->second : 0.0; // no modification allowed
    }
};

SparseArray arr(10);
arr[3] = 5.5;         // calls non-const []
const SparseArray& ref = arr;
double val = ref[3];  // calls const [] => 5.5
double def = ref[7];  // calls const [] => 0.0 (not in map)

// Avoiding code duplication via const_cast trick (Scott Meyers):
double& operator[](int i) {
    return const_cast<double&>(
        static_cast<const SparseArray&>(*this)[i]
    );
}
```

**C++23 multidimensional subscript:** C++23 allows `operator[]` with multiple parameters, enabling `matrix[i, j]` syntax without proxy objects.

---

### Q7. What is a conversion operator and when should it be explicit?

**Answer:**

A conversion operator defines an implicit or explicit conversion from the class type to another type.

```cpp
class Duration {
    int seconds;
public:
    explicit Duration(int s) : seconds(s) {}

    // Implicit conversion to int — DANGEROUS: leads to unexpected behaviour
    operator int() const { return seconds; }

    // Explicit conversion to double
    explicit operator double() const { return static_cast<double>(seconds); }

    // explicit operator bool — common pattern for "safe bool"
    explicit operator bool() const { return seconds > 0; }
};

Duration d(90);

int s = d;             // OK: implicit conversion to int (might be a surprise)
double ds = d;         // ERROR: explicit — must cast explicitly
double ds2 = static_cast<double>(d); // OK

if (d) { /* d is positive */ }        // OK: explicit bool conversion in boolean context
// bool b = d; // ERROR: explicit bool not used in copy-init context
// std::cout << d + 1; // might compile via implicit int conversion — probably a bug

// The explicit bool pattern is used in smart pointers:
std::unique_ptr<int> p = std::make_unique<int>(5);
if (p) { /* p is not null */ }        // explicit operator bool
// int n = p; // ERROR: explicit prevents this nonsense
```

**Rule:** Make all conversion operators `explicit` unless implicit conversion is obviously correct and safe. The only common exception is `operator bool` where the explicit version is the right choice (it converts in `if`, `while`, `&&`, `||`, `!` contexts but not in arithmetic).

---

### Q8. How do you implement a full set of comparison operators efficiently?

**Answer:**

**Pre-C++20 approach:** Implement `==` and `<`, then derive all others:

```cpp
class Version {
    int major, minor, patch;
public:
    Version(int maj, int min, int pat) : major(maj), minor(min), patch(pat) {}

    bool operator==(const Version& rhs) const {
        return major == rhs.major && minor == rhs.minor && patch == rhs.patch;
    }
    bool operator!=(const Version& rhs) const { return !(*this == rhs); }
    bool operator< (const Version& rhs) const {
        if (major != rhs.major) return major < rhs.major;
        if (minor != rhs.minor) return minor < rhs.minor;
        return patch < rhs.patch;
    }
    bool operator> (const Version& rhs) const { return rhs < *this; }
    bool operator<=(const Version& rhs) const { return !(rhs < *this); }
    bool operator>=(const Version& rhs) const { return !(*this < rhs); }
};
```

**C++20 approach with the spaceship operator (`<=>`):**

```cpp
#include <compare>

class Version {
    int major, minor, patch;
public:
    Version(int maj, int min, int pat) : major(maj), minor(min), patch(pat) {}

    // Single operator generates all six comparison operators
    auto operator<=>(const Version& rhs) const {
        if (auto cmp = major <=> rhs.major; cmp != 0) return cmp;
        if (auto cmp = minor <=> rhs.minor; cmp != 0) return cmp;
        return patch <=> rhs.patch;
    }

    // operator== must still be declared explicitly (or = default if member-wise == is fine)
    bool operator==(const Version& rhs) const = default;
    // Or: bool operator==(const Version&) const = default; // uses <=>
};

Version v1{1, 2, 3}, v2{1, 3, 0};
std::cout << (v1 < v2);  // true
std::cout << (v1 > v2);  // false
std::cout << (v1 == v2); // false
// <, >, <=, >=, ==, != all automatically generated from <=> and ==
```

**Return types for `<=>`:**
- `std::strong_ordering`: total order, substitutability (e.g., int).
- `std::weak_ordering`: total order, no substitutability (e.g., case-insensitive string).
- `std::partial_ordering`: partial order, some values unordered (e.g., float: NaN).

---

### Q9. How do you implement `operator->` and `operator*` for a smart pointer-like class?

**Answer:**

`operator->` must return either a raw pointer or another object that has `operator->`. The compiler repeatedly applies `->` until a raw pointer is returned.

```cpp
template<typename T>
class SmartRef {
    T* ptr;
public:
    explicit SmartRef(T* p) : ptr(p) {}

    // operator* returns reference to the pointed-to object
    T& operator*() const {
        if (!ptr) throw std::runtime_error("null dereference");
        return *ptr;
    }

    // operator-> returns raw pointer; compiler applies -> on it
    T* operator->() const {
        if (!ptr) throw std::runtime_error("null dereference");
        return ptr;
    }

    explicit operator bool() const { return ptr != nullptr; }
};

struct Widget {
    void draw() const { std::cout << "drawing\n"; }
    int value = 42;
};

Widget w;
SmartRef<Widget> ref(&w);

ref->draw();          // calls SmartRef::operator->() -> returns Widget* -> Widget::draw()
(*ref).value = 99;    // calls SmartRef::operator*() -> Widget& -> .value
std::cout << ref->value; // 99

// Proxy pattern: return object with its own operator->
class Proxy {
    Widget* w;
public:
    explicit Proxy(Widget* p) : w(p) {}
    Widget* operator->() { return w; } // chain of ->
};

class Container {
    Widget w;
public:
    Proxy operator->() { return Proxy(&w); }
    // Calling: container->draw() => Container::operator->() => Proxy::operator->() => Widget*
};
```

---

### Q10. What is a proxy object and when would you use one with `operator[]`?

**Answer:**

A **proxy object** is a temporary returned by `operator[]` that defers an action (e.g., distinguishing read from write). Classic example: a bitset where individual bits cannot be referenced as `bool&`.

```cpp
class Bitset {
    std::vector<uint8_t> data;
    int size_;

    struct BitRef {
        uint8_t& byte;
        int bit;

        // Assigned to: write the bit
        BitRef& operator=(bool val) {
            if (val) byte |= (1u << bit);
            else     byte &= ~(1u << bit);
            return *this;
        }

        // Read: convert to bool
        operator bool() const { return (byte >> bit) & 1u; }

        // BitRef &= BitRef: for compound assignments
        BitRef& operator=(const BitRef& other) {
            return *this = static_cast<bool>(other);
        }
    };

public:
    explicit Bitset(int n) : data((n + 7) / 8, 0), size_(n) {}

    // Returns proxy, not bool& (bool& is impossible for packed bits)
    BitRef operator[](int i) {
        return {data[i / 8], i % 8};
    }

    bool operator[](int i) const {
        return (data[i / 8] >> (i % 8)) & 1u;
    }
};

Bitset bs(16);
bs[3] = true;         // calls BitRef::operator=(bool)
bool b = bs[3];       // calls BitRef::operator bool()
bs[5] = bs[3];        // proxy-to-proxy assignment
std::cout << b;       // 1
```

**Other uses of proxy objects:** `std::vector<bool>` uses this exact pattern (and is famously the "odd one out" among containers — `operator[]` returns a proxy, not `bool&`).

---

## Tier 3 — Advanced

### Q11. Explain how the spaceship operator interacts with heterogeneous comparisons.

**Answer:**

In C++20, when you define `operator<=>` and `operator==`, the compiler synthesises all six comparisons. For heterogeneous types, this requires care:

```cpp
#include <compare>

struct Miles {
    double value;
    explicit Miles(double v) : value(v) {}

    // Homogeneous comparison
    auto operator<=>(const Miles& rhs) const {
        return value <=> rhs.value;
    }
    bool operator==(const Miles&) const = default;

    // Heterogeneous: allow comparison with double (raw miles)
    std::partial_ordering operator<=>(double rhs) const {
        return value <=> rhs; // partial because double has NaN
    }
    bool operator==(double rhs) const { return value == rhs; }
};

Miles a{5.0}, b{3.0};
std::cout << (a > b);     // true: uses Miles <=> Miles
std::cout << (a > 4.0);   // true: uses Miles <=> double

// Reverse direction: synthesised automatically in C++20
// 4.0 < a  => compiler tries: (a <=> 4.0) > 0 => uses Miles<=>double synthesised reversed
std::cout << (4.0 < a);   // true: compiler synthesises this
```

**Synthesis rules:**
- `a < b` is synthesised as `(a <=> b) < 0` if `operator<=>` is available.
- `b > a` is synthesised from `(b <=> a) > 0` or as `(a <=> b) < 0` (rewritten).
- `b < a` can be synthesised as `0 < (a <=> b)` (reversed order).

**Partial vs strong ordering for floats:** Always use `std::partial_ordering` when one operand is `float`/`double` because NaN compares unequal to itself and is incomparable.

---

### Q12. What is the hidden `this` parameter in operator overloads, and how does it affect type deduction in templates?

**Answer:**

Every non-static member function, including member operator overloads, has an implicit first parameter: `this`. This affects how the function participates in ADL and template argument deduction.

```cpp
struct Matrix {
    // Member version: this is the left operand
    Matrix operator*(const Matrix& rhs) const { /* ... */ return {}; }
    // Full signature: operator*(const Matrix* this, const Matrix& rhs) conceptually
};

// Non-member version: both operands are explicit
Matrix operator*(const Matrix& lhs, const Matrix& rhs) { return {}; }

// In a template context, member operators can cause surprises:
template<typename T>
struct Wrapper {
    T value;
    // This compiles but is rarely what you want for symmetric operators:
    bool operator==(const Wrapper& rhs) const { return value == rhs.value; }
};

// Non-member friend in template class for symmetric conversions:
template<typename T>
struct Wrapper2 {
    T value;
    friend bool operator==(const Wrapper2& lhs, const Wrapper2& rhs) {
        return lhs.value == rhs.value;
    }
};

// With C++20 <=> as a member, reversed comparisons work:
template<typename T>
struct Sortable {
    T val;
    auto operator<=>(const Sortable& rhs) const { return val <=> rhs.val; }
    bool operator==(const Sortable& rhs) const = default;
};

// Sortable<int>{3} < Sortable<int>{5}: uses operator<=>
// Sortable<int>{5} > Sortable<int>{3}: synthesised via rewrite
```

---

### Q13. How do you overload `new` and `delete` operators for a class?

**Answer:**

Overloading `new`/`delete` for a class provides custom allocation for objects of that class. They are implicitly `static` (they run before the object exists).

```cpp
#include <cstdlib>
#include <iostream>

class PoolAllocated {
    static std::byte pool[1024];
    static std::size_t pool_used;

public:
    // Class-specific new
    void* operator new(std::size_t size) {
        std::cout << "custom new, size=" << size << "\n";
        if (pool_used + size > sizeof(pool))
            throw std::bad_alloc{};
        void* ptr = pool + pool_used;
        pool_used += size;
        return ptr;
    }

    // Class-specific delete
    void operator delete(void* ptr) noexcept {
        std::cout << "custom delete\n";
        // For a simple bump allocator: no actual freeing per-object
        // Real pool would track free blocks
    }

    // Placement new (always forwards to global placement new):
    void* operator new(std::size_t size, void* placement) noexcept {
        return placement; // just return the given address
    }
    void operator delete(void* ptr, void* placement) noexcept {} // matching delete

    int data;
    PoolAllocated(int d) : data(d) {}
};

std::byte PoolAllocated::pool[1024];
std::size_t PoolAllocated::pool_used = 0;

PoolAllocated* p = new PoolAllocated(42);  // uses class operator new
delete p;                                    // uses class operator delete

// Array forms
// void* operator new[](std::size_t) and void operator delete[](void*) for new[]
```

**Use cases:**
- Memory pools for small, frequently-allocated objects (cache-friendly, no fragmentation).
- Debugging allocators that track allocations/deallocations.
- Shared-memory allocators.
- Embedded systems with constrained memory.

---

### Q14. What are the rules for `operator=` (copy/move assignment) and how should it handle self-assignment?

**Answer:**

Assignment operators must handle self-assignment correctly (`a = a`) and provide exception safety.

```cpp
class Buffer {
    char* data;
    size_t size;
public:
    Buffer(size_t n) : data(new char[n]()), size(n) {}
    ~Buffer() { delete[] data; }

    // Copy assignment — WRONG: fails on self-assignment
    Buffer& operator=(const Buffer& rhs) {
        delete[] data;          // if rhs == *this, we just deleted our data!
        data = new char[rhs.size];
        size = rhs.size;
        std::memcpy(data, rhs.data, size); // rhs.data is now dangling!
        return *this;
    }

    // Copy assignment — CORRECT: self-assignment check
    Buffer& operator=(const Buffer& rhs) {
        if (this == &rhs) return *this;  // self-assignment guard
        delete[] data;
        data = new char[rhs.size];
        size = rhs.size;
        std::memcpy(data, rhs.data, size);
        return *this;
    }

    // Copy assignment — BEST: copy-and-swap (automatically handles self-assignment)
    Buffer& operator=(Buffer rhs) {  // rhs is a copy (might throw in copy ctor)
        std::swap(data, rhs.data);   // now swap: safe, noexcept
        std::swap(size, rhs.size);
        return *this;               // rhs (with our old data) is destroyed
    }

    // Move assignment — simple version
    Buffer& operator=(Buffer&& rhs) noexcept {
        if (this != &rhs) {
            delete[] data;
            data = rhs.data;
            size = rhs.size;
            rhs.data = nullptr;
            rhs.size = 0;
        }
        return *this;
    }
};
```

**Exception safety of copy-and-swap:**
- If the copy constructor throws: `rhs` is never created; `*this` is unchanged. Strong guarantee.
- The swap is `noexcept`: cannot throw.
- Net effect: either the assignment succeeds fully, or `*this` is unchanged.

---

### Q15. How does the "named requirement" `LessThanComparable` relate to operator overloading for STL compatibility?

**Answer:**

Many STL algorithms and containers require types to satisfy named requirements via operator overloading:

```cpp
#include <algorithm>
#include <map>
#include <set>

struct Employee {
    std::string name;
    int id;

    // LessThanComparable: required for std::sort, std::set, std::map (as key)
    bool operator<(const Employee& rhs) const {
        return id < rhs.id; // or: name < rhs.name for name-based ordering
    }

    // EqualityComparable: required for std::find, std::unordered_map (equality)
    bool operator==(const Employee& rhs) const {
        return id == rhs.id;
    }
};

// For std::unordered_map/set: also need std::hash specialisation
namespace std {
    template<>
    struct hash<Employee> {
        size_t operator()(const Employee& e) const {
            return hash<int>{}(e.id);
        }
    };
}

std::vector<Employee> emps = {{"Bob", 3}, {"Alice", 1}, {"Carol", 2}};
std::sort(emps.begin(), emps.end());  // uses operator<

std::set<Employee> emp_set(emps.begin(), emps.end()); // uses operator<
std::map<Employee, std::string> role_map;             // uses operator<

// C++20 concept:
// std::totally_ordered<Employee> is satisfied if all 6 comparison operators work
static_assert(std::totally_ordered<Employee>); // fails: only < and == defined
// To satisfy, add >, >=, <= (or use C++20 <=>)
```

**Complete comparator set via C++20:**
```cpp
struct Employee {
    std::string name;
    int id;
    auto operator<=>(const Employee& rhs) const { return id <=> rhs.id; }
    bool operator==(const Employee& rhs) const = default;
};
static_assert(std::totally_ordered<Employee>); // passes
```

---

### Q16. What is an iterator and how do you implement one with operator overloading?

**Answer:**

An iterator is a type that models pointer-like behaviour through operator overloading. A complete bidirectional iterator requires `*`, `->`, `++`, `--`, `==`, `!=`.

```cpp
template<typename T>
class RingBuffer {
    std::vector<T> buf;
    int head = 0, tail = 0, count = 0;

public:
    explicit RingBuffer(int cap) : buf(cap) {}
    void push(T val) { buf[tail % buf.size()] = std::move(val); ++tail; ++count; }

    struct Iterator {
        using value_type        = T;
        using difference_type   = std::ptrdiff_t;
        using pointer           = T*;
        using reference         = T&;
        using iterator_category = std::forward_iterator_tag;

        RingBuffer* ring;
        int index;

        T& operator*()  const { return ring->buf[index % ring->buf.size()]; }
        T* operator->() const { return &(**this); }

        Iterator& operator++() { ++index; return *this; }
        Iterator operator++(int) { Iterator old = *this; ++*this; return old; }

        bool operator==(const Iterator& rhs) const { return index == rhs.index; }
        bool operator!=(const Iterator& rhs) const { return !(*this == rhs); }
    };

    Iterator begin() { return {this, head}; }
    Iterator end()   { return {this, head + count}; }
};

RingBuffer<int> rb(5);
rb.push(10); rb.push(20); rb.push(30);

for (int x : rb) std::cout << x << " "; // 10 20 30
```

**Iterator types and required operators:**

| Category | Required Operators |
|---|---|
| Input | `*`, `++`, `==`, `!=` |
| Forward | Input + copyable + multi-pass |
| Bidirectional | Forward + `--` |
| Random Access | Bidirectional + `+`, `-`, `[]`, `<`, `>`, etc. |
| Contiguous | Random Access + guaranteed contiguous memory |

---

### Q17. What is the "attorney-client" idiom as it relates to friend functions and operator overloading?

**Answer:**

The **attorney-client idiom** controls which parts of a class's private interface are exposed to specific external classes or functions. It is relevant when a class has `friend` declarations for operators but wants to limit what those friends can access.

```cpp
class Client {
    int secret;
    double sensitive_data;
    friend class ClientAttorney; // only expose through the attorney
};

class ClientAttorney {
    // The attorney selectively exposes parts of Client's private interface
    static int get_secret(const Client& c) { return c.secret; }
    // Does NOT expose sensitive_data

    // Grant access only to specific functions
    friend std::ostream& operator<<(std::ostream& os, const Client& c);
};

// The operator only gets what the attorney provides
std::ostream& operator<<(std::ostream& os, const Client& c) {
    return os << "Client{" << ClientAttorney::get_secret(c) << "}";
    // Cannot access c.sensitive_data — not exposed by attorney
}
```

**More practical use:** Making `operator<<` a friend directly exposes all private members to the translation unit containing the operator definition. The attorney-client pattern limits this exposure.

---

### Q18. How do user-defined literals work and how do you define them?

**Answer:**

User-defined literals (C++11) allow `operator""` to create values from literal suffixes.

```cpp
#include <chrono>

// User-defined literal for Duration
struct Seconds { double value; };
struct Milliseconds { double value; };

// Literal operator: must be non-member, takes specific types
Seconds operator""_s(long double val) { return {static_cast<double>(val)}; }
Milliseconds operator""_ms(long double val) { return {static_cast<double>(val)}; }
Seconds operator""_s(unsigned long long val) { return {static_cast<double>(val)}; }

auto t1 = 5.0_s;    // Seconds{5.0}
auto t2 = 500_ms;   // Milliseconds{500.0}
auto t3 = 3_s;      // Seconds{3.0}

// String literal operator
struct CaseInsensitiveString {
    std::string data;
    bool operator==(const CaseInsensitiveString& rhs) const {
        return std::equal(data.begin(), data.end(), rhs.data.begin(), rhs.data.end(),
                          [](char a, char b) { return std::tolower(a) == std::tolower(b); });
    }
};

CaseInsensitiveString operator""_ci(const char* s, std::size_t len) {
    return {std::string(s, len)};
}

auto hello = "Hello"_ci;
auto world = "hello"_ci;
std::cout << (hello == world); // true
```

**Standard library examples:**
- `1s` — `std::chrono::seconds(1)` (`using namespace std::chrono_literals;`)
- `"hello"s` — `std::string("hello")` (`using namespace std::string_literals;`)
- `1.0f` — float literal (built-in, not user-defined)

**Restrictions:** Literal operators take only specific parameter types: `unsigned long long`, `long double`, `char*`+`size_t`, `char`, `wchar_t*`+`size_t`, etc.

---

## Quick Reference Summary

| Operator | Must be member? | Typical form |
|---|---|---|
| `=`, `[]`, `()`, `->` | Yes | Member |
| `<<`, `>>` | No | Non-member friend |
| `+`, `-`, `*`, `/` | No | Non-member (implement via `+=` etc.) |
| `+=`, `-=`, `*=` | Preferred member | Modifies `*this`, returns `*this&` |
| `++` prefix | Preferred member | Returns `*this&` |
| `++` postfix | Preferred member | Takes dummy `int`, returns by value |
| `==`, `<=>` | No (C++20 recommends member) | C++20: single `<=>` generates all 6 |
| `new`/`delete` | Implicitly static member | Custom allocation |
| `""` (literal) | No (non-member only) | `operator""_suffix` |
| `explicit operator T` | Yes (member only) | Mark `explicit` unless implicit is clearly safe |
