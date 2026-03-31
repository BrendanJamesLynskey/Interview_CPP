# Common C++ Idioms

## Overview

C++ idioms are recurring patterns that solve common design problems correctly and efficiently. Mastery of these patterns distinguishes senior engineers from intermediate ones and is heavily tested at top companies. This file covers RAII, pimpl, CRTP, tag dispatch, type erasure, copy-and-swap, the attorney-client idiom, Niebloids, and the rule of zero/three/five.

---

## Tier 1 — Fundamentals

### Q1. What is RAII and why is it the most important C++ idiom?

**Answer:**

**Resource Acquisition Is Initialisation (RAII)** ties a resource's lifetime to the lifetime of an object. When the object is constructed, the resource is acquired. When the object is destroyed (stack unwinds, scope exits, smart pointer goes out of scope), the destructor releases the resource automatically.

Without RAII, every early return, exception, or error path requires manual cleanup — a maintenance nightmare and a correctness hazard.

```cpp
#include <fstream>
#include <mutex>
#include <stdexcept>

// BAD: manual resource management
void process_bad(const std::string& path) {
    FILE* f = fopen(path.c_str(), "r");
    if (!f) return;

    if (some_condition()) {
        fclose(f);   // must remember to close on EVERY exit path
        return;
    }
    if (another_condition()) {
        throw std::runtime_error("error");  // leak! fclose not called
    }
    fclose(f);
}

// GOOD: RAII via std::fstream
void process_good(const std::string& path) {
    std::ifstream f(path);   // acquire: open file
    if (!f) return;

    if (some_condition()) return;    // file closed automatically
    if (another_condition()) throw std::runtime_error("error"); // still closed!
    // destructor of f closes the file when scope exits — no manual cleanup needed
}

// RAII for mutexes:
std::mutex mtx;
void safe_function() {
    std::lock_guard<std::mutex> guard(mtx);  // acquire lock
    // ... do work ...
    // lock released when guard goes out of scope — even if exception thrown
}

// Writing your own RAII wrapper:
class FileHandle {
public:
    explicit FileHandle(const char* path, const char* mode)
        : handle_(fopen(path, mode))
    {
        if (!handle_) throw std::runtime_error("Failed to open file");
    }

    ~FileHandle() { if (handle_) fclose(handle_); }

    // Non-copyable (resources are unique):
    FileHandle(const FileHandle&) = delete;
    FileHandle& operator=(const FileHandle&) = delete;

    // Movable:
    FileHandle(FileHandle&& other) noexcept : handle_(other.handle_) {
        other.handle_ = nullptr;   // source no longer owns the resource
    }

    FILE* get() const { return handle_; }

private:
    FILE* handle_;
};
```

**Why RAII is foundational:** Every other C++ resource management idiom (smart pointers, lock_guard, fstream) is an application of RAII. It makes exception safety automatic and eliminates an entire class of resource leaks.

---

### Q2. What is the rule of zero, rule of three, and rule of five?

**Answer:**

These rules govern when to define special member functions.

**Rule of Zero:** If your class manages no resources directly (uses smart pointers, containers, etc.), define none of the five special members. The compiler-generated defaults are correct.

```cpp
// Rule of Zero: compiler generates correct copy/move/destroy
class Employee {
    std::string name_;
    int id_;
    std::vector<std::string> skills_;
    // No destructor, no copy/move needed — members handle themselves
public:
    Employee(std::string name, int id) : name_(std::move(name)), id_(id) {}
};
```

**Rule of Three (pre-C++11):** If you define any of destructor, copy constructor, or copy assignment, define all three.

**Rule of Five (C++11+):** If you define any of the five special members (destructor, copy ctor, copy assignment, move ctor, move assignment), define all five.

```cpp
class Buffer {
public:
    explicit Buffer(std::size_t size)
        : size_(size), data_(new int[size]) {}

    // 1. Destructor
    ~Buffer() { delete[] data_; }

    // 2. Copy constructor
    Buffer(const Buffer& other)
        : size_(other.size_), data_(new int[other.size_]) {
        std::copy(other.data_, other.data_ + size_, data_);
    }

    // 3. Copy assignment (copy-and-swap idiom — see Q4)
    Buffer& operator=(Buffer other) {   // note: by value (copy already made)
        swap(*this, other);
        return *this;
    }

    // 4. Move constructor
    Buffer(Buffer&& other) noexcept
        : size_(other.size_), data_(other.data_) {
        other.size_ = 0;
        other.data_ = nullptr;   // source left in valid but empty state
    }

    // 5. Move assignment
    Buffer& operator=(Buffer&& other) noexcept {
        if (this != &other) {
            delete[] data_;
            data_ = other.data_;
            size_ = other.size_;
            other.data_ = nullptr;
            other.size_ = 0;
        }
        return *this;
    }

    friend void swap(Buffer& a, Buffer& b) noexcept {
        using std::swap;
        swap(a.size_, b.size_);
        swap(a.data_, b.data_);
    }

private:
    std::size_t size_;
    int* data_;
};
```

**Why defining the destructor suppresses move generation:** When you declare a destructor, the compiler assumes the class manages resources and stops generating move operations (to avoid double-delete). This is a common performance trap — always declare all five.

---

### Q3. What is the pimpl idiom and what problems does it solve?

**Answer:**

**Pointer to Implementation (pimpl)** hides a class's private implementation details behind a forward-declared pointer. This decouples the interface (header) from the implementation (source file).

```cpp
// widget.h — public header: clients include this
#pragma once
#include <memory>
#include <string>

class Widget {
public:
    explicit Widget(std::string name);
    ~Widget();

    Widget(Widget&&) noexcept;
    Widget& operator=(Widget&&) noexcept;

    // Non-copyable in this example:
    Widget(const Widget&) = delete;
    Widget& operator=(const Widget&) = delete;

    void render();
    int compute() const;

private:
    struct Impl;                    // Forward declaration only
    std::unique_ptr<Impl> pimpl_;   // Pointer to hidden implementation
};
```

```cpp
// widget.cpp — implementation: only this file includes heavy headers
#include "widget.h"
#include <vector>
#include <algorithm>
// Include heavy dependencies here — they do NOT bleed into widget.h

struct Widget::Impl {
    std::string name;
    std::vector<int> cache;    // Hidden from users of Widget
    int secret_state = 0;

    explicit Impl(std::string n) : name(std::move(n)) {}

    void render_impl() {
        // Complex rendering logic, depends on many internal headers
    }

    int compute_impl() const {
        return static_cast<int>(cache.size()) + secret_state;
    }
};

// Constructors must be in .cpp where Impl is complete:
Widget::Widget(std::string name)
    : pimpl_(std::make_unique<Impl>(std::move(name))) {}

Widget::~Widget() = default;  // Must be here: unique_ptr needs complete Impl

Widget::Widget(Widget&&) noexcept = default;
Widget& Widget::operator=(Widget&&) noexcept = default;

void Widget::render() { pimpl_->render_impl(); }
int Widget::compute() const { return pimpl_->compute_impl(); }
```

**Problems pimpl solves:**
1. **Compilation firewall:** Adding private members to `Widget` does not cause recompilation of every file that includes `widget.h`.
2. **Binary stability:** The size of `Widget` in the header is `sizeof(unique_ptr)` — stable across versions.
3. **Reduced header dependencies:** Heavy implementation headers stay in the `.cpp`.
4. **ABI stability:** Library vendors use pimpl to change internals without breaking the ABI.

**Costs:** One extra heap allocation per Widget, one indirection per member access.

---

### Q4. How does the copy-and-swap idiom work and why is it useful?

**Answer:**

Copy-and-swap provides a single implementation of `operator=` that is:
- **Exception safe** (strong guarantee)
- **Self-assignment safe** (no explicit check needed)
- **Correct for both copy and move assignment** (with one overload)

```cpp
class Matrix {
public:
    Matrix(int rows, int cols)
        : rows_(rows), cols_(cols),
          data_(new double[rows * cols]{}) {}

    ~Matrix() { delete[] data_; }

    // Copy constructor:
    Matrix(const Matrix& other)
        : rows_(other.rows_), cols_(other.cols_),
          data_(new double[other.rows_ * other.cols_]) {
        std::copy(other.data_, other.data_ + rows_ * cols_, data_);
    }

    // Move constructor:
    Matrix(Matrix&& other) noexcept
        : rows_(other.rows_), cols_(other.cols_), data_(other.data_) {
        other.rows_ = other.cols_ = 0;
        other.data_ = nullptr;
    }

    // COPY-AND-SWAP: unified assignment operator
    // Takes 'other' by VALUE — this invokes copy OR move construction
    // depending on whether caller passes an lvalue or rvalue.
    Matrix& operator=(Matrix other) noexcept {
        swap(*this, other);   // exchange internals; 'other' destructs old resources
        return *this;
    }

    friend void swap(Matrix& a, Matrix& b) noexcept {
        using std::swap;
        swap(a.rows_, b.rows_);
        swap(a.cols_, b.cols_);
        swap(a.data_, b.data_);
    }

private:
    int rows_, cols_;
    double* data_;
};

// How it works:
// Matrix a(3,3), b(4,4);
// a = b;
//   -> 'other' is copy-constructed from b (if b is lvalue)
//   -> swap(a, other): a now has b's data, other has a's old data
//   -> other's destructor frees a's old data
//
// a = std::move(b);
//   -> 'other' is move-constructed from b (no copy!)
//   -> swap(a, other)
//   -> other destructs b's old resources
```

**Why one `operator=(Matrix other)` replaces both copy and move assignment:**
- If called with an lvalue: `other` is copy-constructed (providing the copy assignment).
- If called with an rvalue: `other` is move-constructed (providing the move assignment).

**Trade-off:** There is always one extra swap compared to a hand-written move assignment. For performance-critical types, a hand-written move assignment may be preferred.

---

## Tier 2 — Intermediate

### Q5. What is CRTP (Curiously Recurring Template Pattern) and when do you use it?

**Answer:**

CRTP is a pattern where a base class template takes the derived class as a template argument. It provides **static polymorphism** — the base class can call derived class methods at compile time with no virtual dispatch overhead.

```cpp
// Static interface / mixin pattern using CRTP
template<typename Derived>
class Comparable {
public:
    // Define all comparison operators in terms of < (provided by Derived)
    bool operator>(const Derived& other) const {
        return other < static_cast<const Derived&>(*this);
    }
    bool operator<=(const Derived& other) const {
        return !(static_cast<const Derived&>(*this) > other);
    }
    bool operator>=(const Derived& other) const {
        return !(static_cast<const Derived&>(*this) < other);
    }
    bool operator==(const Derived& other) const {
        return !(static_cast<const Derived&>(*this) < other) &&
               !(other < static_cast<const Derived&>(*this));
    }
};

class Temperature : public Comparable<Temperature> {
public:
    explicit Temperature(double c) : celsius_(c) {}
    bool operator<(const Temperature& other) const {
        return celsius_ < other.celsius_;
    }
private:
    double celsius_;
};

// Temperature inherits >, <=, >=, == for free.
Temperature a{20.0}, b{30.0};
bool res = a < b;   // calls Temperature::operator<
bool res2 = a > b;  // calls Comparable's operator>, which calls Temperature::operator<
// No virtual dispatch — all resolved at compile time.

// CRTP for a counter mixin:
template<typename Derived>
class InstanceCounter {
public:
    static int count() { return count_; }
protected:
    InstanceCounter() { ++count_; }
    ~InstanceCounter() { --count_; }
private:
    static int count_;
};
template<typename D> int InstanceCounter<D>::count_ = 0;

class Widget : public InstanceCounter<Widget> {};
class Gadget : public InstanceCounter<Gadget> {};

Widget w1, w2;
Gadget g1;
Widget::count();  // 2 (separate counter from Gadget)
Gadget::count();  // 1
```

**CRTP vs virtual:** CRTP achieves zero-overhead polymorphism at the cost of compile-time binding (the type must be known at compile time). Virtual functions support runtime polymorphism but incur a vtable lookup per call.

---

### Q6. What is tag dispatch and how does it differ from `if constexpr`?

**Answer:**

**Tag dispatch** selects a function overload at compile time by passing a "tag" type as an argument. It predates `if constexpr` (C++17) and concepts (C++20).

```cpp
#include <iterator>
#include <type_traits>

// Tags are empty structs that identify iterator categories:
// struct input_iterator_tag {};
// struct random_access_iterator_tag : bidirectional_iterator_tag {};

// Tag dispatch implementation of advance:
namespace detail {
    template<typename Iter, typename Distance>
    void advance_impl(Iter& it, Distance n, std::input_iterator_tag) {
        // Only forward iteration available: O(n) steps
        for (; n > 0; --n) ++it;
    }

    template<typename Iter, typename Distance>
    void advance_impl(Iter& it, Distance n, std::random_access_iterator_tag) {
        // Direct arithmetic: O(1)
        it += n;
    }
}

template<typename Iter, typename Distance>
void my_advance(Iter& it, Distance n) {
    // Dispatch based on iterator category tag type:
    detail::advance_impl(it, n,
        typename std::iterator_traits<Iter>::iterator_category{});
}

// Modern equivalent using if constexpr (C++17):
template<typename Iter, typename Distance>
void my_advance_modern(Iter& it, Distance n) {
    if constexpr (std::is_base_of_v<
                      std::random_access_iterator_tag,
                      typename std::iterator_traits<Iter>::iterator_category>) {
        it += n;
    } else {
        for (; n > 0; --n) ++it;
    }
}

// Modern equivalent using concepts (C++20):
template<std::random_access_iterator Iter>
void advance_ra(Iter& it, std::ptrdiff_t n) { it += n; }

template<std::input_iterator Iter>  // fallback
void advance_ra(Iter& it, std::ptrdiff_t n) { for (; n > 0; --n) ++it; }
```

**Tag dispatch vs `if constexpr`:**
- Tag dispatch: works in C++11/14, enables separate function definitions, better for complex overload sets.
- `if constexpr`: cleaner syntax, single function body, better error messages, requires C++17.
- Concepts: cleanest, most readable, best error messages, requires C++20.

In new code (C++17+), prefer `if constexpr` or concepts. Understand tag dispatch to read and maintain existing code.

---

### Q7. What is type erasure and how do you implement it?

**Answer:**

**Type erasure** hides a concrete type behind a uniform interface without requiring a common base class. `std::function`, `std::any`, and `std::shared_ptr` all use type erasure.

```cpp
#include <memory>
#include <stdexcept>

// Problem: store and call any callable with signature void(int)
// without knowing the concrete type at the call site.

class AnyCallable {
public:
    // Type-erasing constructor: accepts any callable
    template<typename F>
    AnyCallable(F f)
        : pimpl_(std::make_unique<Model<F>>(std::move(f))) {}

    void operator()(int x) const { pimpl_->call(x); }

    // Copy support:
    AnyCallable(const AnyCallable& other) : pimpl_(other.pimpl_->clone()) {}
    AnyCallable& operator=(AnyCallable other) {
        pimpl_ = std::move(other.pimpl_);
        return *this;
    }
    AnyCallable(AnyCallable&&) noexcept = default;

private:
    // Abstract concept (the interface to erase behind):
    struct Concept {
        virtual ~Concept() = default;
        virtual void call(int) const = 0;
        virtual std::unique_ptr<Concept> clone() const = 0;
    };

    // Concrete model for each type F:
    template<typename F>
    struct Model : Concept {
        explicit Model(F f) : f_(std::move(f)) {}
        void call(int x) const override { f_(x); }
        std::unique_ptr<Concept> clone() const override {
            return std::make_unique<Model>(f_);
        }
        F f_;
    };

    std::unique_ptr<Concept> pimpl_;
};

// Usage — stores lambdas, function pointers, functors:
AnyCallable c1{[](int x){ std::cout << "lambda: " << x << '\n'; }};
AnyCallable c2{[](int x){ std::cout << "another: " << x * 2 << '\n'; }};

c1(42);   // "lambda: 42"
c2(10);   // "another: 20"

// This IS std::function — same pattern internally.
// std::function uses small buffer optimisation (SBO) to avoid heap allocation
// for small callables (typically <= 16 bytes).
```

**When to use type erasure:**
- You need a heterogeneous collection of objects with a common interface.
- The concrete types are unknown at compile time or need to change at runtime.
- You cannot (or choose not to) use inheritance (e.g., the types are third-party).

---

### Q8. What is the attorney-client idiom?

**Answer:**

The attorney-client idiom grants controlled, fine-grained access to private members of a class to a specific friend, without opening up all privates to that friend.

```cpp
class BankAccount;  // forward declaration

// Attorney: a proxy class that exposes only what 'Auditor' should see
class AccountAuditor {
    static double get_balance(const BankAccount& account);
    static int    get_transaction_count(const BankAccount& account);
    friend class Auditor;   // Only Auditor can use the attorney
};

class BankAccount {
public:
    BankAccount(double initial) : balance_(initial), tx_count_(0) {}

    void deposit(double amount) {
        balance_ += amount;
        ++tx_count_;
    }

private:
    double balance_;
    int    tx_count_;
    std::string secret_pin_;  // Auditor should NOT see this

    friend class AccountAuditor;  // Grant access to the attorney, not directly to Auditor
};

// Attorney implementation: only exposes what's appropriate
double AccountAuditor::get_balance(const BankAccount& acc) {
    return acc.balance_;  // OK: AccountAuditor is a friend of BankAccount
}
int AccountAuditor::get_transaction_count(const BankAccount& acc) {
    return acc.tx_count_;
}
// AccountAuditor does NOT expose secret_pin_ — the interface is limited.

class Auditor {
public:
    void audit(const BankAccount& account) {
        double bal   = AccountAuditor::get_balance(account);        // OK via attorney
        int    count = AccountAuditor::get_transaction_count(account); // OK
        // AccountAuditor::get_pin(account); // doesn't exist — correctly denied
    }
};
```

**Why not just `friend class Auditor`?** A direct friend relationship grants access to ALL private members. The attorney-client idiom lets you choose exactly which privates to expose, maintaining stronger encapsulation.

---

## Tier 3 — Advanced

### Q9. What is a Niebloid and why does the ranges library use them?

**Answer:**

A **Niebloid** (named after Eric Niebler) is a function object (callable struct) used instead of a regular function to prevent Argument-Dependent Lookup (ADL) from finding unintended overloads.

```cpp
// The problem with regular function templates and ADL:

namespace std {
    template<typename I, typename S>
    void sort(I first, S last);  // hypothetical
}

namespace mylib {
    struct MyIterator { /* ... */ };

    // User defines their own sort in mylib:
    void sort(MyIterator, MyIterator) { /* custom */ }
}

// When the compiler sees:
// std::ranges::sort(mylib_begin, mylib_end);
// ADL would also consider mylib::sort — unintended!

// Solution: make std::ranges::sort a Niebloid
namespace std::ranges {
    struct sort_fn {  // A struct, not a function
        template<std::random_access_iterator I, std::sentinel_for<I> S, ...>
        constexpr I operator()(I first, S last, ...) const;
        // ... overloads ...
    };

    // Inline variable of function object type — ADL does NOT apply to objects
    inline constexpr sort_fn sort{};
}

// Now std::ranges::sort(begin, end) calls sort_fn::operator()
// ADL finds no other 'sort' objects — only the single sort_fn instance.
```

**Properties of Niebloids:**
1. They are objects (structs with `operator()`), not functions.
2. ADL applies only to functions, not objects — so Niebloids are immune to ADL pollution.
3. They can be passed around as values, stored in variables, etc.
4. All `std::ranges::` algorithms are Niebloids: `std::ranges::find`, `std::ranges::sort`, etc.

```cpp
// Niebloids can be stored and passed around:
auto my_sort = std::ranges::sort;   // copy the Niebloid
std::vector<int> v{3,1,4,1,5};
my_sort(v);  // works — calls sort_fn::operator()(v)

// Regular function templates cannot be stored this way:
// auto my_std_sort = std::sort;  // ERROR: ambiguous — which instantiation?
```

---

### Q10. Explain `std::invoke`, the Callable concept, and how to write generic higher-order functions.

**Answer:**

`std::invoke` (C++17) calls a callable with arguments, handling all callable forms uniformly — including member function pointers and data member pointers.

```cpp
#include <functional>
#include <string>

struct Person {
    std::string name;
    int age;
    void greet() const { std::cout << "Hello, I'm " << name << '\n'; }
};

// std::invoke handles all callable forms:
auto greet = [](const std::string& s){ std::cout << s << '\n'; };
Person alice{"Alice", 30};

std::invoke(greet, "hello");             // regular function call
std::invoke(&Person::greet, alice);      // member function: alice.greet()
std::invoke(&Person::name, alice);       // data member access: alice.name
std::invoke(&Person::greet, &alice);     // through pointer: alice->greet()

// Generic higher-order function using std::invoke:
template<typename F, typename... Args>
auto call_and_log(F&& f, Args&&... args)
    -> std::invoke_result_t<F, Args...>  // correct return type
{
    std::cout << "[LOG] calling function\n";
    if constexpr (std::is_void_v<std::invoke_result_t<F, Args...>>) {
        std::invoke(std::forward<F>(f), std::forward<Args>(args)...);
    } else {
        auto result = std::invoke(std::forward<F>(f), std::forward<Args>(args)...);
        std::cout << "[LOG] done\n";
        return result;
    }
}

// Works with all callable forms:
call_and_log(greet, "hello world");
call_and_log(&Person::greet, alice);

// std::is_invocable and std::invocable concept:
static_assert(std::is_invocable_v<decltype(greet), std::string>);
static_assert(std::is_invocable_v<decltype(&Person::greet), Person>);

// C++20 Callable constraint:
template<std::invocable<int> F>
void apply_to_int(F f) { f(42); }
```

---

### Q11. What is the SFINAE-based detection idiom and how does `std::void_t` enable it?

**Answer:**

The detection idiom checks at compile time whether a type has a particular member, operator, or nested type. `std::void_t` (C++17) is the key enabler.

```cpp
#include <type_traits>

// std::void_t maps any valid type list to void:
// template<typename...> using void_t = void;

// Primary template: assumes type T has no serialize() member
template<typename T, typename = void>
struct has_serialize : std::false_type {};

// Partial specialisation: enabled only when T::serialize() is valid
template<typename T>
struct has_serialize<T,
    std::void_t<decltype(std::declval<T>().serialize())>>
    : std::true_type {};

struct Foo { std::string serialize() const { return "{}"; } };
struct Bar {};

static_assert( has_serialize<Foo>::value);
static_assert(!has_serialize<Bar>::value);

// Use in function template:
template<typename T>
void save(const T& obj) {
    if constexpr (has_serialize<T>::value) {
        std::cout << obj.serialize();
    } else {
        std::cout << "[no serialization]";
    }
}

// Modern C++20 equivalent using concepts (cleaner):
template<typename T>
concept Serializable = requires(const T& t) {
    { t.serialize() } -> std::convertible_to<std::string>;
};

template<Serializable T>
void save_modern(const T& obj) {
    std::cout << obj.serialize();
}

// Detecting operator<< :
template<typename T, typename = void>
struct is_streamable : std::false_type {};

template<typename T>
struct is_streamable<T,
    std::void_t<decltype(std::cout << std::declval<T>())>>
    : std::true_type {};
```

---

### Q12. What is the "small buffer optimisation" (SBO) and which standard types use it?

**Answer:**

Small Buffer Optimisation (SBO) avoids heap allocation for small objects by storing them inline in the object itself. If the stored object is small enough, no `new` is called.

```cpp
// SBO in std::function (conceptual implementation):
template<typename Sig>
class function {
    // Internal buffer of fixed size (e.g., 16 or 24 bytes):
    alignas(std::max_align_t) char buffer_[24];
    bool uses_heap_ = false;
    // vtable pointer for type erasure operations (call, copy, destroy)
    const VTable* vtable_ = nullptr;

    template<typename F>
    void store(F&& f) {
        if constexpr (sizeof(F) <= 24 && alignof(F) <= alignof(std::max_align_t)
                      && std::is_nothrow_move_constructible_v<F>) {
            // Store inline: no heap allocation
            new (buffer_) F(std::forward<F>(f));
            uses_heap_ = false;
        } else {
            // Fall back to heap:
            *reinterpret_cast<F**>(buffer_) = new F(std::forward<F>(f));
            uses_heap_ = true;
        }
    }
};

// std::string also uses SBO (SSO = Small String Optimisation):
// Typical implementation stores strings up to 15 chars inline.

#include <string>
std::string short_str = "hello";  // stored inline — NO heap allocation
std::string long_str(100, 'x');   // heap allocated

// Check: no way to query this directly, but you can observe allocation behaviour
// with a custom allocator or Address Sanitizer.

// std::any also uses SBO for small types:
#include <any>
std::any a = 42;             // int stored inline
std::any b = std::string(100, 'x');  // heap allocated

// Impact on performance:
// Capturing a small lambda in std::function: no heap allocation (SBO)
auto f = std::function<void()>{[]{ std::cout << "hello"; }};  // SBO
// Capturing a large struct: heap allocation
```

**Key insight:** Always prefer small, non-capturing or lightly-capturing lambdas with `std::function` to stay within SBO and avoid heap allocations in hot paths. For zero-overhead calling, use function pointers or templates instead.

---

### Q13. What is the "virtual constructor" idiom (clone pattern) and how is it implemented?

**Answer:**

C++ does not support virtual constructors. The **clone pattern** provides a virtual `clone()` method that acts as a virtual copy constructor.

```cpp
#include <memory>

// Abstract base with virtual clone:
class Shape {
public:
    virtual ~Shape() = default;
    virtual std::unique_ptr<Shape> clone() const = 0;
    virtual double area() const = 0;
};

class Circle : public Shape {
public:
    explicit Circle(double r) : radius_(r) {}

    std::unique_ptr<Shape> clone() const override {
        return std::make_unique<Circle>(*this);  // copy-construct
    }

    double area() const override {
        return 3.14159265358979 * radius_ * radius_;
    }
private:
    double radius_;
};

class Rectangle : public Shape {
public:
    Rectangle(double w, double h) : width_(w), height_(h) {}

    std::unique_ptr<Shape> clone() const override {
        return std::make_unique<Rectangle>(*this);
    }

    double area() const override { return width_ * height_; }
private:
    double width_, height_;
};

// Usage: deep copy a polymorphic object without knowing its concrete type
void duplicate_and_print(const Shape& shape) {
    auto copy = shape.clone();   // calls the correct clone via vtable
    std::cout << "Original area: " << shape.area() << '\n';
    std::cout << "Copy area:     " << copy->area() << '\n';
}

// CRTP-based mixin to avoid repeating clone() in every derived class:
template<typename Derived, typename Base>
class Cloneable : public Base {
public:
    std::unique_ptr<Base> clone() const override {
        return std::make_unique<Derived>(static_cast<const Derived&>(*this));
    }
};

// Derived class no longer needs to write clone():
class Triangle : public Cloneable<Triangle, Shape> {
public:
    explicit Triangle(double base, double height)
        : base_(base), height_(height) {}
    double area() const override { return 0.5 * base_ * height_; }
private:
    double base_, height_;
};
```

---

### Q14. What is the "policy-based design" pattern (modern alternative to inheritance)?

**Answer:**

Policy-based design composes behaviour from orthogonal, interchangeable policy classes, providing static polymorphism with zero overhead.

```cpp
#include <iostream>
#include <fstream>
#include <mutex>
#include <string>

// Policies: separate concerns into interchangeable types

// Logging policy:
struct ConsoleLogger {
    static void log(const std::string& msg) {
        std::cout << "[LOG] " << msg << '\n';
    }
};

struct NoLogger {
    static void log(const std::string&) {}  // no-op: optimised away
};

// Locking policy:
struct MutexLock {
    std::mutex mtx;
    void lock()   { mtx.lock(); }
    void unlock() { mtx.unlock(); }
};

struct NoLock {
    void lock()   {}  // no-op
    void unlock() {}
};

// Policy-based cache: Logger and LockPolicy are compile-time choices
template<
    typename Logger  = ConsoleLogger,
    typename Locking = NoLock>
class Cache {
public:
    void put(int key, int value) {
        locking_.lock();
        Logger::log("Inserting key=" + std::to_string(key));
        data_[key] = value;
        locking_.unlock();
    }

    int get(int key) const {
        Logger::log("Getting key=" + std::to_string(key));
        auto it = data_.find(key);
        return it != data_.end() ? it->second : -1;
    }

private:
    std::unordered_map<int, int> data_;
    Locking locking_;
};

// Zero-overhead debug build:
Cache<ConsoleLogger, NoLock> dev_cache;

// Thread-safe production build with no logging overhead:
Cache<NoLogger, MutexLock> prod_cache;

// Both are different types — selected at compile time, no virtual dispatch.
dev_cache.put(1, 100);    // logs to console
prod_cache.put(1, 100);   // no logging, no overhead
```

**Policy-based design vs inheritance:**
- Policies: zero runtime overhead, fully inlined, multiple orthogonal dimensions of variation.
- Inheritance: runtime polymorphism, single dimension of variation per hierarchy.

---

### Q15. How is `std::variant` used to implement type-safe unions and the visitor pattern?

**Answer:**

`std::variant` (C++17) is a type-safe tagged union. Combined with `std::visit` and `std::overloaded`, it enables exhaustive pattern matching without inheritance.

```cpp
#include <variant>
#include <string>
#include <iostream>

// Closed set of types (no inheritance required):
using JsonValue = std::variant<
    std::nullptr_t,
    bool,
    int,
    double,
    std::string
>;

// Helper: overloaded lambdas (common pattern, often in standard library itself)
template<typename... Ts>
struct overloaded : Ts... { using Ts::operator()...; };
template<typename... Ts>
overloaded(Ts...) -> overloaded<Ts...>;  // deduction guide

void print_json(const JsonValue& v) {
    std::visit(overloaded{
        [](std::nullptr_t)         { std::cout << "null"; },
        [](bool b)                 { std::cout << (b ? "true" : "false"); },
        [](int i)                  { std::cout << i; },
        [](double d)               { std::cout << d; },
        [](const std::string& s)   { std::cout << '"' << s << '"'; }
    }, v);
}

// std::visit with variant of shapes (no base class needed):
struct Circle    { double radius; };
struct Rectangle { double w, h; };
struct Triangle  { double base, height; };

using Shape = std::variant<Circle, Rectangle, Triangle>;

double area(const Shape& s) {
    return std::visit(overloaded{
        [](const Circle& c)    { return 3.14159 * c.radius * c.radius; },
        [](const Rectangle& r) { return r.w * r.h; },
        [](const Triangle& t)  { return 0.5 * t.base * t.height; }
    }, s);
}

// Adding a new operation (e.g., perimeter) does NOT require modifying Shape types:
double perimeter(const Shape& s) {
    return std::visit(overloaded{
        [](const Circle& c)    { return 2 * 3.14159 * c.radius; },
        [](const Rectangle& r) { return 2 * (r.w + r.h); },
        [](const Triangle& t)  { return t.base + 2 * t.height; }  // simplified
    }, s);
}

// Safe access:
Shape s = Circle{5.0};
if (auto* c = std::get_if<Circle>(&s)) {
    std::cout << "Radius: " << c->radius;
}

// Index-based access:
std::cout << s.index();  // 0 for Circle

// std::variant never holds an invalid state (unlike raw union)
// Access to wrong type throws std::bad_variant_access:
try {
    auto r = std::get<Rectangle>(s);  // throws: s holds Circle
} catch (const std::bad_variant_access&) {}
```

---

## Summary Reference

| Idiom | Problem Solved | Key Mechanism |
|---|---|---|
| RAII | Automatic resource cleanup | Constructor acquires, destructor releases |
| Rule of Zero | No manual special members needed | Delegate to smart pointers / containers |
| Rule of Five | Custom resource management | Define all 5 special members |
| Pimpl | Compile-time decoupling, ABI stability | `unique_ptr` to forward-declared `Impl` |
| Copy-and-Swap | Exception-safe assignment | By-value parameter + `swap` |
| CRTP | Static polymorphism, mixins | Base<Derived> calls Derived methods |
| Tag Dispatch | Compile-time algorithm selection | Overload on tag struct type |
| Type Erasure | Heterogeneous polymorphism without base class | Concept + Model + `unique_ptr` |
| Attorney-Client | Fine-grained friend access | Proxy friend class |
| Niebloid | ADL-immune function objects | Inline constexpr function object |
| Policy-Based Design | Composable compile-time variation | Template parameters as behaviour policies |
| Clone Pattern | Virtual copy construction | Virtual `clone()` returning `unique_ptr<Base>` |

**Golden rules:**
1. Prefer rule of zero — use smart pointers and containers so you need no special members.
2. If you write a destructor, write all five special members.
3. RAII is not optional — every resource must have an owner.
4. Use pimpl when header stability and compile times matter.
5. CRTP adds zero runtime cost; prefer it over virtual when the type is always known at compile time.
6. Type erasure via concept+model is how `std::function` and `std::any` work internally.
