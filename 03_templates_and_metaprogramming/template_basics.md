# Template Basics

## Overview

Templates are C++'s mechanism for generic programming. A template generates code at compile time, parameterised by types, values, or other templates. Mastering function templates, class templates, specialisation, ADL, and dependent name lookup is essential for writing reusable library-quality code.

---

## Tier 1 — Fundamentals

### Q1. What is a function template and how does type deduction work?

**Answer:**

A function template defines a family of functions parameterised by one or more types or values:

```cpp
template<typename T>
T max_val(T a, T b) {
    return a > b ? a : b;
}

max_val(3, 5);        // T deduced as int
max_val(3.0, 5.0);    // T deduced as double
max_val<float>(3, 5); // T explicitly specified as float
```

**Deduction rules:**
- Each parameter is independently deduced; both must agree.
- `max_val(3, 5.0)` fails: `T` would be `int` from first arg, `double` from second.
- Fix: `max_val<double>(3, 5.0)` — explicit template argument.
- Or: `template<typename T, typename U> auto max_val(T a, U b)` — separate parameters.

Template deduction follows the same rules as `auto` deduction (references stripped, arrays decay to pointers, etc.).

---

### Q2. What is a class template and how do you instantiate it?

**Answer:**

```cpp
template<typename T, std::size_t N>
class Array {
public:
    T& operator[](std::size_t i)       { return data_[i]; }
    const T& operator[](std::size_t i) const { return data_[i]; }
    std::size_t size() const noexcept  { return N; }
    T* begin() noexcept { return data_; }
    T* end()   noexcept { return data_ + N; }

private:
    T data_[N];
};

// Explicit instantiation:
Array<int, 5>    ints;   // N = 5, T = int
Array<double, 3> dbls;
ints[0] = 42;
```

Member functions of a class template are themselves function templates and are only **instantiated on use** (not when the class is instantiated). This allows class templates to have member functions that only compile when called with compatible types.

---

### Q3. What is the difference between full specialisation and partial specialisation?

**Answer:**

**Full specialisation:** A completely custom implementation for a specific set of template arguments. No template parameters remain.

```cpp
// Primary template
template<typename T>
struct Serialiser {
    static std::string serialise(const T& v) {
        return std::to_string(v);
    }
};

// Full specialisation for bool
template<>
struct Serialiser<bool> {
    static std::string serialise(bool v) {
        return v ? "true" : "false";
    }
};
```

**Partial specialisation:** A custom implementation for a subset of template arguments. Some parameters remain generic. Only class templates (not function templates) support partial specialisation.

```cpp
// Partial specialisation for pointer types
template<typename T>
struct Serialiser<T*> {
    static std::string serialise(T* p) {
        return p ? Serialiser<T>::serialise(*p) : "null";
    }
};

// Partial specialisation for std::vector
template<typename T>
struct Serialiser<std::vector<T>> {
    static std::string serialise(const std::vector<T>& v) {
        std::string r = "[";
        for (auto& x : v) r += Serialiser<T>::serialise(x) + ",";
        return r += "]";
    }
};
```

---

### Q4. What are non-type template parameters?

**Answer:**

Non-type template parameters hold compile-time constant values (integers, pointers, enum values, floating-point since C++20):

```cpp
template<typename T, std::size_t N>
class StaticStack {
    T data_[N];
    std::size_t top_ = 0;
public:
    void push(const T& v) { data_[top_++] = v; }
    T pop() { return data_[--top_]; }
    bool empty() const { return top_ == 0; }
    bool full()  const { return top_ == N; }
};

StaticStack<int, 10> stack;

// C++17: auto non-type parameters
template<auto Value>
struct Constant {
    using type = decltype(Value);
    static constexpr type value = Value;
};
Constant<42>    int_const;   // type = int,  value = 42
Constant<3.14>  fp_const;    // C++20: type = double, value = 3.14
```

Non-type parameters are useful for fixed-size buffers, policy values, and dimension-parameterised types.

---

### Q5. What are template template parameters?

**Answer:**

A template can accept another template (not an instantiation, but the template itself) as a parameter:

```cpp
// Takes a container template and an element type
template<typename T, template<typename> class Container>
class Stack {
    Container<T> data_;
public:
    void push(T val) { data_.push_back(std::move(val)); }
    T    pop()       { T v = data_.back(); data_.pop_back(); return v; }
};

// Usage
Stack<int, std::vector> sv;    // Container = std::vector
Stack<int, std::deque>  sd;    // Container = std::deque
```

Since C++17, the inner template can use `typename` instead of `class` in the template template parameter:

```cpp
template<typename T, template<typename...> typename Container>
class GenericStack { /* ... */ };
// The variadic typename... makes it compatible with containers
// that have additional defaulted params (like std::vector's allocator)
```

---

## Tier 2 — Intermediate

### Q6. What is two-phase name lookup and why does it matter?

**Answer:**

Template definitions are parsed in two phases:

**Phase 1 (definition time):** Non-dependent names are looked up immediately. The compiler checks syntax and resolves names that do not depend on template parameters.

**Phase 2 (instantiation time):** Dependent names (those that depend on `T`) are looked up in the context of the instantiation.

```cpp
void foo() { std::cout << "global\n"; }

template<typename T>
struct Base {
    void foo() { std::cout << "Base\n"; }
};

template<typename T>
struct Derived : Base<T> {
    void test() {
        foo();          // Phase 1: finds global foo() — NOT Base<T>::foo()
        this->foo();    // Phase 2: finds Base<T>::foo() — correct
        Base<T>::foo(); // Phase 2: explicit qualification
    }
};
```

**Rule:** In a template, member names of dependent base classes must be accessed via `this->` or explicit qualification. Without it, the compiler finds non-dependent (global/enclosing scope) names instead.

---

### Q7. What are dependent names and when do you need the `typename` and `template` keywords?

**Answer:**

A **dependent name** depends on a template parameter. When a dependent name refers to a type, you must use `typename` to tell the compiler it is a type (not a value):

```cpp
template<typename T>
void process(T& container) {
    typename T::iterator it = container.begin();  // typename required
    // Without typename: compiler might parse T::iterator as a static member
}
```

When a dependent name is a template (member template accessed via `::` or `->`), you need the `template` keyword:

```cpp
template<typename T>
void func(T& obj) {
    obj.template func<int>();    // template keyword: func is a dependent template
    T::template nested<float>(); // template keyword: nested is a dependent template
}
```

The rules:
- `typename` is required before a **qualified dependent type name**.
- `template` is required before a **qualified dependent template name** used as a template.

---

### Q8. Explain Argument Dependent Lookup (ADL).

**Answer:**

ADL (also called Koenig lookup) allows functions to be found in the namespaces of their argument types, even without explicit qualification:

```cpp
namespace math {
    struct Vec { double x, y; };
    Vec operator+(Vec a, Vec b) { return {a.x+b.x, a.y+b.y}; }
    void swap(Vec& a, Vec& b) { std::swap(a.x, b.x); std::swap(a.y, b.y); }
}

math::Vec a{1,0}, b{0,1};
auto c = a + b;     // ADL finds math::operator+ — no qualification needed
swap(a, b);         // ADL finds math::swap
```

**Why it matters for templates:**

```cpp
template<typename T>
void sort_range(T& container) {
    using std::swap;             // fallback
    swap(container[0], container[1]);  // ADL: finds T's swap if it exists
}
```

This is the idiomatic swap pattern: `using std::swap; swap(a, b);` — ADL picks a user-defined `swap` if available; falls back to `std::swap`.

---

### Q9. What are default template arguments?

**Answer:**

Templates can have default arguments for any parameter (type, non-type, or template):

```cpp
template<typename T,
         typename Allocator = std::allocator<T>,
         std::size_t InitCap = 8>
class Buffer {
    // ...
};

Buffer<int>                  b1;   // Allocator=std::allocator<int>, InitCap=8
Buffer<double, MyAllocator>  b2;   // custom allocator, InitCap=8
Buffer<char, std::allocator<char>, 64> b3;  // fully specified
```

In function templates, default arguments enable optional specialisation:

```cpp
template<typename T, typename Comparator = std::less<T>>
T find_min(const std::vector<T>& v, Comparator cmp = Comparator{}) {
    return *std::min_element(v.begin(), v.end(), cmp);
}

find_min({3,1,4,1,5});                           // uses std::less<int>
find_min({3,1,4,1,5}, std::greater<int>{});      // reverse order
```

---

### Q10. What is explicit instantiation and when do you use it?

**Answer:**

Normally templates are instantiated implicitly at each point of use. **Explicit instantiation** forces the compiler to generate a specific instantiation in one translation unit, reducing compile times and code size:

```cpp
// In a .h header — declare (extern) to suppress implicit instantiation elsewhere
extern template class std::vector<MyClass>;       // declaration
extern template void my_sort<int>(int*, int*);    // declaration

// In one .cpp file — define the instantiation
template class std::vector<MyClass>;              // definition
template void my_sort<int>(int*, int*);           // definition
```

Without `extern template`, every TU that includes the header and uses `std::vector<MyClass>` would independently compile the template, leading to duplicated code in many object files. The linker deduplicates, but compile times suffer.

---

### Q11. How do member function templates differ from regular member functions?

**Answer:**

A class can have member function templates — these are separately parameterised from the class:

```cpp
template<typename T>
class Container {
public:
    // Member function template: parameter U independent of T
    template<typename U>
    void fill(U value) {
        for (auto& elem : data_)
            elem = static_cast<T>(value);
    }

    // Templated constructor enabling conversion from Container<U>
    template<typename U>
    Container(const Container<U>& other) {
        for (const auto& v : other)
            data_.push_back(static_cast<T>(v));
    }

private:
    std::vector<T> data_;
};

Container<int>    ci;
Container<double> cd(ci);  // uses templated ctor Container<double>(const Container<int>&)
ci.fill(3.14);             // fill<double>(3.14) — U=double, T=int, truncates
```

Member function templates cannot be virtual.

---

## Tier 3 — Advanced

### Q12. What is the SFINAE rule and how do function template overloads interact?

**Answer:**

When a function template specialisation is formed, substituting the template arguments might produce an invalid type or expression. Rather than a hard error, this causes the specialisation to be silently discarded from the overload set — this is **SFINAE** (Substitution Failure Is Not An Error).

```cpp
#include <type_traits>

// Overload A: only for integral types
template<typename T>
std::enable_if_t<std::is_integral_v<T>, T> absolute(T x) {
    return x < 0 ? -x : x;
}

// Overload B: only for floating-point types
template<typename T>
std::enable_if_t<std::is_floating_point_v<T>, T> absolute(T x) {
    return std::abs(x);
}

absolute(-3);     // selects A (int → integral)
absolute(-3.14);  // selects B (double → floating-point)
// absolute("hi"); // error: neither constraint satisfied
```

Overload resolution proceeds by:
1. Forming candidate specialisations.
2. Discarding those that fail substitution (SFINAE).
3. Selecting the best remaining candidate.

---

### Q13. What are template aliases (`using` declarations) and how do they compare to `typedef`?

**Answer:**

Template aliases (C++11) allow templated `using` declarations:

```cpp
// typedef cannot be templated
// typedef std::vector<T> Vec<T>; // ERROR

// Template alias: can be parameterised
template<typename T>
using Vec = std::vector<T>;

template<typename K, typename V>
using Map = std::unordered_map<K, V>;

Vec<int> v;       // std::vector<int>
Map<std::string, int> m;

// With constraints (C++20):
template<std::integral T>
using IntVec = std::vector<T>;
IntVec<int>   ok;
// IntVec<double> bad;  // fails constraint
```

Template aliases are transparent — `Vec<int>` and `std::vector<int>` are exactly the same type (unlike `typedef`, which can create opaque type names in some metaprogramming scenarios).

---

### Q14. What is the difference between a template and a concept (C++20)?

**Answer:**

A template is a generic entity; a **concept** is a compile-time predicate that constrains template parameters:

```cpp
// Without concept: any T, but may fail deep inside with unclear errors
template<typename T>
T sum(const std::vector<T>& v) {
    return std::accumulate(v.begin(), v.end(), T{});
}

// With concept: clear constraint, better errors, enables overloading
template<typename T>
concept Summable = requires(T a, T b) {
    { a + b } -> std::convertible_to<T>;
    T{};  // default-constructible
};

template<Summable T>
T sum(const std::vector<T>& v) {
    return std::accumulate(v.begin(), v.end(), T{});
}

sum(std::vector<std::string>{"a","b"});  // now gives clear error: std::string not Summable
```

Concepts also enable overloading based on constraints (concept subsumption — see `sfinae_and_concepts.md`).

---

### Q15. What does "template instantiation depth" mean and how do you diagnose it?

**Answer:**

Each time a template is instantiated with a new set of arguments, the compiler may recursively instantiate other templates. The depth limit (typically 900 in GCC, 256 in Clang) prevents infinite recursion in broken template programs.

```cpp
// Infinite template recursion (no base case)
template<int N>
struct Recurse {
    using type = typename Recurse<N+1>::type;  // infinite depth
};
```

Fix: provide a base case (specialisation):

```cpp
template<int N>
struct Recurse {
    using type = typename Recurse<N-1>::type;
};
template<>
struct Recurse<0> {         // base case
    using type = void;
};
```

Diagnose with: `g++ -ftemplate-depth=1024` or look at the error stack — GCC/Clang show the chain of instantiations.

---

### Q16. How does `if constexpr` (C++17) improve on old-style tag dispatch?

**Answer:**

Before C++17, selecting behaviour based on type properties required tag dispatch or SFINAE:

```cpp
// Tag dispatch style (C++11/14)
template<typename T>
void process_impl(T& v, std::true_type)  { /* integral path */ }
template<typename T>
void process_impl(T& v, std::false_type) { /* non-integral path */ }

template<typename T>
void process(T& v) {
    process_impl(v, std::is_integral<T>{});
}
```

`if constexpr` (C++17) allows conditional compilation inside a single function body:

```cpp
template<typename T>
void process(T& v) {
    if constexpr (std::is_integral_v<T>) {
        // Only compiled when T is integral
        v += 1;
    } else if constexpr (std::is_floating_point_v<T>) {
        v = std::round(v);
    } else {
        v.update();   // only compiled for other types — no error if T lacks this
    }
}
```

The discarded branch is not instantiated, so it may contain code that would be ill-formed for other types — provided the code is syntactically valid (not token-soup).

---

### Q17. What is the Curiously Recurring Template Pattern (CRTP)?

**Answer:**

CRTP passes the derived class as a template argument to its own base class, enabling static (compile-time) polymorphism without virtual functions:

```cpp
template<typename Derived>
struct Comparable {
    bool operator<(const Derived& other) const {
        return static_cast<const Derived*>(this)->less_than(other);
    }
    bool operator>(const Derived& other)  const { return other < *static_cast<const Derived*>(this); }
    bool operator==(const Derived& other) const { return !(*static_cast<const Derived*>(this) < other) &&
                                                         !(other < *static_cast<const Derived*>(this)); }
    bool operator!=(const Derived& other) const { return !(*this == other); }
    bool operator<=(const Derived& other) const { return !(*this > other); }
    bool operator>=(const Derived& other) const { return !(*this < other); }
};

struct Point : Comparable<Point> {
    int x, y;
    bool less_than(const Point& o) const { return x < o.x || (x == o.x && y < o.y); }
};

Point a{1,2}, b{1,3};
assert(a < b);
assert(b > a);
```

Benefits over virtual:
- No vtable overhead.
- The derived type is known at compile time — operations can be inlined.
- Works with value types (not just pointers).

Limitation: the base class cannot hold a heterogeneous collection of derived objects without pointers/type erasure.

---

### Q18. What is template argument deduction for class templates (CTAD) and deduction guides?

**Answer:**

C++17 allows class templates to deduce their arguments from constructor calls, using implicit or explicit deduction guides:

```cpp
// std::pair — implicit guide from constructor
std::pair p{1, "hello"};  // deduces pair<int, const char*>

// Custom class with explicit deduction guide
template<typename T>
class Wrapper {
    T value_;
public:
    Wrapper(T v) : value_(std::move(v)) {}
};
// Implicit guide: Wrapper(T) -> Wrapper<T>
Wrapper w{42};  // Wrapper<int>

// Explicit guide for non-trivial deduction
template<typename Iter>
class IterRange {
public:
    IterRange(Iter b, Iter e);
};
// Without guide: cannot deduce T from two iterators
template<typename Iter>
IterRange(Iter, Iter) -> IterRange<Iter>;

std::vector<int> v;
IterRange r(v.begin(), v.end());  // IterRange<std::vector<int>::iterator>
```

---

## Summary Reference

| Concept | Key Point |
|---|---|
| Function template | Arguments deduced from call; can be explicit |
| Class template | All arguments explicit (CTAD in C++17 allows deduction) |
| Full specialisation | `template<>` — specific types, no remaining params |
| Partial specialisation | Class only — some params still generic |
| Non-type params | Compile-time values (int, pointer, float in C++20) |
| Template template params | Accept a template as a parameter |
| Two-phase lookup | Non-dependent names: phase 1; dependent: phase 2 |
| `typename`/`template` | Required before dependent type/template names |
| ADL | Functions found via argument type's namespace |
| SFINAE | Substitution failures discarded, not errors |
| `if constexpr` | Compile-time branch selection, replaces tag dispatch |
| CRTP | Base receives Derived as template arg — static polymorphism |
