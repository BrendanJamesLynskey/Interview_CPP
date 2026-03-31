# Inheritance and Polymorphism

## Overview

Inheritance and polymorphism are central to object-oriented design in C++ and are tested heavily in systems and application interviews. This file covers access specifiers for inheritance, virtual dispatch mechanics, abstract classes, the override/final specifiers, virtual destructors, diamond inheritance with virtual bases, RTTI, and object slicing. Questions are organised into three difficulty tiers.

---

## Tier 1 — Fundamentals

### Q1. What is the difference between public, protected, and private inheritance?

**Answer:**

Inheritance access specifiers control how base class members are accessible in the derived class and further derived classes — they do not affect what the derived class can access internally; they affect what the *outside world* sees.

```cpp
struct Base {
    int pub;
protected:
    int prot;
private:
    int priv; // never accessible in derived (regardless of inheritance type)
};

struct PublicDerived : public Base {
    // pub  -> public    (same as in Base)
    // prot -> protected (same as in Base)
    // priv -> inaccessible
    void f() { pub = 1; prot = 2; } // OK
};

struct ProtectedDerived : protected Base {
    // pub  -> protected (downgraded)
    // prot -> protected
    void f() { pub = 1; prot = 2; } // OK inside class
};
// ProtectedDerived pd; pd.pub; // ERROR: pub is protected in ProtectedDerived

struct PrivateDerived : private Base {
    // pub  -> private (downgraded)
    // prot -> private
    void f() { pub = 1; prot = 2; } // OK inside class
};
// PrivateDerived pd; pd.pub; // ERROR: pub is private in PrivateDerived

// Use case for non-public inheritance:
// private/protected inheritance models "implemented-in-terms-of" (not IS-A)
// PublicDerived IS-A Base (substitutability)
// PrivateDerived USES Base's implementation
```

**Key interview point:** Public inheritance expresses an IS-A relationship and preserves Liskov Substitutability. Private/protected inheritance expresses implementation reuse without IS-A.

---

### Q2. What is a virtual function and how does it enable runtime polymorphism?

**Answer:**

A `virtual` function is resolved at runtime based on the actual (dynamic) type of the object, not the static type of the pointer/reference used to call it.

```cpp
struct Animal {
    virtual std::string speak() const { return "..."; }
    virtual ~Animal() = default;
};

struct Dog : Animal {
    std::string speak() const override { return "Woof"; }
};

struct Cat : Animal {
    std::string speak() const override { return "Meow"; }
};

void make_speak(const Animal& a) {
    std::cout << a.speak() << "\n"; // virtual dispatch: resolved at runtime
}

Dog d;
Cat c;
make_speak(d); // "Woof"
make_speak(c); // "Meow"

// Without virtual (non-virtual function):
struct Base2 {
    std::string name() const { return "Base2"; }
};
struct Derived2 : Base2 {
    std::string name() const { return "Derived2"; } // hides, does not override
};

Base2* p = new Derived2();
p->name(); // "Base2" — static dispatch based on pointer type
```

---

### Q3. What is a pure virtual function and an abstract class?

**Answer:**

A **pure virtual function** is declared with `= 0`. A class with at least one pure virtual function is an **abstract class** — it cannot be instantiated.

```cpp
struct Shape {
    virtual double area() const = 0;      // pure virtual
    virtual double perimeter() const = 0; // pure virtual
    virtual void draw() const {}          // non-pure virtual: has default impl
    virtual ~Shape() = default;
};

// Shape s;   // ERROR: cannot instantiate abstract class

struct Circle : Shape {
    double radius;
    explicit Circle(double r) : radius(r) {}
    double area() const override { return 3.14159 * radius * radius; }
    double perimeter() const override { return 2 * 3.14159 * radius; }
};

Circle c(5.0);
Shape* s = &c; // OK: pointer to abstract class
s->area();     // 78.54... (Circle::area via virtual dispatch)
```

**Pure virtual with a body:** A pure virtual function *can* have an implementation (defined outside the class). Derived classes can call it explicitly via `Shape::draw()`, but the function is still pure — derived classes must override it.

```cpp
void Shape::draw() const { std::cout << "[default draw]\n"; }

struct Rect : Shape {
    double w, h;
    Rect(double w, double h) : w(w), h(h) {}
    double area() const override { return w * h; }
    double perimeter() const override { return 2*(w+h); }
    void draw() const override {
        Shape::draw(); // explicitly call the pure virtual's body
        std::cout << "Rect\n";
    }
};
```

---

### Q4. What are `override` and `final` and why should you use them?

**Answer:**

`override` (C++11) tells the compiler that the function is intended to override a virtual function in a base class. The compiler issues an error if no such virtual function exists in a base class.

`final` prevents further overriding of a virtual function, or prevents a class from being inherited from.

```cpp
struct Base {
    virtual void f(int x) const {}
    virtual void g() {}
};

struct Derived : Base {
    // Without override: silently hides or fails to override
    void f(int x) {}        // WRONG: missing const — hides, does not override!
    void f(double x) const {} // WRONG: different signature — does not override!

    // With override: compiler catches the mistakes
    void f(int x) override {}       // ERROR: Base::f is const, this is not
    void f(int x) const override {} // OK: correct override

    void g() override {}    // OK
    void g() final {}       // final: no further class can override g()
};

struct Final final : Base { // class is final: cannot be inherited from
    void g() override {}
};

// struct Bad : Final {}; // ERROR: Final is final
```

**Best practice:** Mark every intended override with `override`. It catches signature mismatches, const mismatches, and typos at compile time rather than at runtime (when the wrong function silently executes).

---

### Q5. Why must the destructor be virtual in a polymorphic base class?

**Answer:**

Without a virtual destructor, deleting a derived object through a base pointer calls only the base class destructor — the derived class destructor is skipped, causing resource leaks.

```cpp
struct Base {
    ~Base() { std::cout << "~Base\n"; }   // non-virtual!
};

struct Derived : Base {
    int* data;
    Derived() : data(new int[100]) {}
    ~Derived() { delete[] data; std::cout << "~Derived\n"; } // never called!
};

Base* p = new Derived();
delete p; // calls ~Base only — ~Derived is skipped — MEMORY LEAK + UB

// Fix: make destructor virtual
struct SafeBase {
    virtual ~SafeBase() { std::cout << "~SafeBase\n"; }
};

struct SafeDerived : SafeBase {
    int* data = new int[100];
    ~SafeDerived() { delete[] data; std::cout << "~SafeDerived\n"; }
};

SafeBase* p2 = new SafeDerived();
delete p2;
// Output: ~SafeDerived\n~SafeBase\n (correct order)
```

**Rule:** If a class has any virtual function, give it a virtual destructor. If you don't intend the class to be a polymorphic base (no virtual functions), keep the destructor non-virtual and document it with a comment.

**Exception:** If a class is designed to be non-polymorphically inherited from (e.g., empty base class optimisation), a non-virtual destructor is intentional. Mark the class `final` to prevent accidental polymorphic use.

---

## Tier 2 — Intermediate

### Q6. Explain the vtable mechanism. How is virtual dispatch implemented?

**Answer:**

The vtable (virtual function table) is the standard (though not mandated by the standard) implementation mechanism for virtual dispatch:

1. Each **class** with virtual functions has a **vtable**: an array of function pointers, one per virtual function.
2. Each **object** of such a class has a hidden **vptr** (virtual pointer) as its first member (typically), pointing to the class's vtable.
3. A virtual call through a pointer dereferences the vptr, looks up the function at the correct slot offset, and calls it.

```
Memory layout of a Derived object:
+----------+
| vptr     | ---> Derived's vtable: [&Derived::f, &Derived::g, ...]
+----------+
| Base members                      |
+----------+
| Derived members                   |
+----------+

Call: ptr->f()  becomes:
  load vptr from *ptr
  load function pointer from vtable[slot_of_f]
  call the function
```

```cpp
struct B {
    virtual void f() { std::cout << "B::f\n"; }
    virtual void g() { std::cout << "B::g\n"; }
};

struct D : B {
    void f() override { std::cout << "D::f\n"; }
    // g() not overridden: D's vtable slot for g still points to B::g
};

B* p = new D;
p->f(); // D::f  — vtable lookup: slot 0 => &D::f
p->g(); // B::g  — vtable lookup: slot 1 => &B::g (unchanged)

// Cost of virtual call vs direct call:
// 1. Load vptr from object (~1 cache miss if not in L1)
// 2. Index into vtable (array access)
// 3. Indirect function call (branch predictor may or may not predict correctly)
// Total: 1-5 nanoseconds extra on modern hardware; usually not a bottleneck
```

**sizeof impact:** Each object with virtual functions carries a vptr (8 bytes on 64-bit). `sizeof(int)` = 4, but `sizeof(B)` = 8 (just the vptr, no data).

---

### Q7. What is object slicing and how do you prevent it?

**Answer:**

**Object slicing** occurs when a derived object is copied or assigned to a base class object (not a pointer or reference). The derived-class-specific data and vtable are discarded ("sliced off").

```cpp
struct Base {
    int x = 1;
    virtual void identify() const { std::cout << "Base, x=" << x << "\n"; }
};

struct Derived : Base {
    int y = 2;
    void identify() const override { std::cout << "Derived, x=" << x << ", y=" << y << "\n"; }
};

Derived d;
d.identify();       // "Derived, x=1, y=2"

Base b = d;         // SLICING: Derived part is discarded, b is a Base object
b.identify();       // "Base, x=1" — virtual dispatch calls Base::identify

Base& ref = d;      // OK: reference, no slicing
ref.identify();     // "Derived, x=1, y=2" — correct virtual dispatch

Base* ptr = &d;     // OK: pointer, no slicing
ptr->identify();    // "Derived, x=1, y=2" — correct

// Common slicing bug in containers:
std::vector<Base> vec;
vec.push_back(d);   // copies a Base out of d — sliced!
vec[0].identify();  // "Base, x=1"

// Fix: use pointer/smart pointer containers
std::vector<std::unique_ptr<Base>> ptrs;
ptrs.push_back(std::make_unique<Derived>());
ptrs[0]->identify(); // "Derived, x=1, y=2"
```

**Prevention:**
- Never pass polymorphic objects by value; use references or pointers.
- Mark base class copy constructor/assignment protected or deleted to prevent accidental slicing.
- Store polymorphic objects in containers of smart pointers.

---

### Q8. Explain diamond inheritance and the problem it causes without virtual inheritance.

**Answer:**

Diamond inheritance occurs when a class derives from two classes that share a common base:

```cpp
struct Animal    { std::string name = "animal"; };
struct Dog       : Animal { void bark() {} };
struct Guide     : Animal { void guide() {} };
struct GuideDog  : Dog, Guide {
    // Has TWO Animal subobjects: one from Dog, one from Guide
    void f() {
        // name; // ERROR: ambiguous — which Animal::name?
        Dog::name;   // OK: explicitly disambiguate
        Guide::name; // OK: the other Animal::name
    }
};

GuideDog gd;
// sizeof(GuideDog) includes two copies of Animal!
```

**Solution: virtual inheritance**

```cpp
struct Animal  { std::string name = "animal"; };
struct Dog     : virtual Animal { void bark() {} };
struct Guide   : virtual Animal { void guide() {} };
struct GuideDog : Dog, Guide {
    void f() {
        name;         // OK: only ONE Animal subobject — no ambiguity
        name = "Rex"; // modifies the single shared Animal::name
    }
};
```

**Virtual inheritance mechanics:**
- A single shared `Animal` subobject is placed in the most-derived class.
- `Dog` and `Guide` access it via a hidden pointer/offset (vbase offset).
- The constructor of `Animal` is called by the most-derived class (`GuideDog`), not by `Dog` or `Guide`.
- This adds complexity: virtual base offset lookups, modified construction order.

```cpp
// Construction order with virtual inheritance:
// 1. Virtual base(s): Animal
// 2. Non-virtual bases in declaration order: Dog, Guide
// 3. Derived class body: GuideDog
GuideDog gd; // constructs: Animal, Dog, Guide, GuideDog
```

---

### Q9. What is RTTI (Run-Time Type Information) and when would you use `dynamic_cast` vs `static_cast`?

**Answer:**

**RTTI** is the mechanism that allows a program to determine the dynamic type of an object at runtime. It is enabled by default and powers `dynamic_cast` and `typeid`.

**`static_cast`**: compile-time cast along a known inheritance hierarchy. No runtime check. Undefined behaviour if the actual type is wrong.

**`dynamic_cast`**: runtime-checked downcast or cross-cast. Returns `nullptr` (for pointers) or throws `std::bad_cast` (for references) if the cast is invalid. Requires the base class to have at least one virtual function.

```cpp
struct Base { virtual ~Base() = default; };
struct Derived : Base { void special() {} };
struct Other : Base {};

Base* b = new Derived();

// static_cast — no check, dangerous if type is wrong
Derived* d_static = static_cast<Derived*>(b); // OK here, UB if b pointed to Other

// dynamic_cast — safe downcast
Derived* d_dyn = dynamic_cast<Derived*>(b);
if (d_dyn) {
    d_dyn->special(); // safe
}

Other* o = dynamic_cast<Other*>(b); // returns nullptr: b is Derived, not Other

// dynamic_cast with references throws on failure
try {
    Derived& d_ref = dynamic_cast<Derived&>(*b); // OK
    Other& o_ref = dynamic_cast<Other&>(*b);     // throws std::bad_cast
} catch (const std::bad_cast& e) { std::cerr << e.what(); }

// typeid: exact type comparison
std::cout << typeid(*b).name(); // prints something like "7Derived"
std::cout << (typeid(*b) == typeid(Derived)); // true
```

**Design guidance:** Frequent use of `dynamic_cast` is a code smell — it often means the virtual interface is insufficient. Prefer virtual functions. Use `dynamic_cast` in:
- Visitor-like patterns where you need to know the concrete type.
- Framework code integrating with external APIs.
- Recovery paths in exception handling.

---

### Q10. What is the NVI (Non-Virtual Interface) pattern?

**Answer:**

The **Non-Virtual Interface** pattern (a.k.a. Template Method in GoF) makes public interface functions non-virtual and provides virtual customisation points as protected or private functions.

```cpp
class DataProcessor {
public:
    // Non-virtual public interface — defines the algorithm skeleton
    void process(const Data& d) {
        validate(d);       // always called
        auto r = do_work(d); // virtual customisation point
        log(r);            // always called
    }

private:
    virtual Result do_work(const Data& d) = 0; // pure virtual customisation

    void validate(const Data& d) { /* common validation */ }
    void log(const Result& r)    { /* common logging */ }
};

class FastProcessor : public DataProcessor {
    Result do_work(const Data& d) override {
        // Only override the varying part; pre/post hooks run automatically
        return fast_algo(d);
    }
};
```

**Benefits:**
- Base class controls the algorithm structure (preconditions, logging, locking).
- Derived classes only customise the varying parts.
- The interface contract (what `process` does) is enforced by the base class.
- Avoids derived classes forgetting to call base class validation/logging.

---

## Tier 3 — Advanced

### Q11. How does virtual dispatch work with multiple inheritance?

**Answer:**

With multiple inheritance, an object may have multiple vtable pointers — one per base class that has virtual functions. The object's layout contains a sub-object for each base.

```cpp
struct A { virtual void f(); int a; };
struct B { virtual void g(); int b; };
struct C : A, B { void f() override; void g() override; int c; };

// Layout of C:
// [vptr_A | a | vptr_B | b | c]
// vptr_A points to C's vtable (A section)
// vptr_B points to C's vtable (B section), which may be at a different offset

C obj;
A* pa = &obj;          // pa points to A subobject of C (offset 0)
B* pb = &obj;          // pb points to B subobject of C (offset of B in C's layout)
// pa != pb numerically, even though both point "into" the same C object!

// When calling through pb, the 'this' pointer must be adjusted:
// The thunk adjusts the pointer from B* to C* before calling C::g
```

**Pointer adjustment:** When upcasting `C*` to `B*`, the compiler adjusts the pointer value by the offset of `B` within `C`. When the virtual call is made through `B*`, a thunk adjusts the pointer back to `C*` before entering `C::g`.

This means `(void*)pa != (void*)pb` even for the same `C` object — a subtle trap when comparing pointers of different types.

---

### Q12. Explain `std::variant` as an alternative to virtual dispatch (sum types/open unions).

**Answer:**

`std::variant` (C++17) provides a type-safe union that enables a form of polymorphism without virtual functions, vtables, or heap allocation.

```cpp
#include <variant>

struct Circle   { double radius; double area() const { return 3.14 * radius * radius; } };
struct Rect     { double w, h;   double area() const { return w * h; } };
struct Triangle { double b, h;   double area() const { return 0.5 * b * h; } };

using Shape = std::variant<Circle, Rect, Triangle>;

// Open dispatch with std::visit
auto get_area = [](const Shape& s) {
    return std::visit([](const auto& shape) { return shape.area(); }, s);
};

Shape s1 = Circle{5.0};
Shape s2 = Rect{3.0, 4.0};
std::cout << get_area(s1); // 78.5
std::cout << get_area(s2); // 12.0

// Overloaded visitor pattern (C++17):
template<class... Ts> struct overloaded : Ts... { using Ts::operator()...; };
template<class... Ts> overloaded(Ts...) -> overloaded<Ts...>;

std::visit(overloaded{
    [](const Circle& c)   { std::cout << "circle r=" << c.radius; },
    [](const Rect& r)     { std::cout << "rect " << r.w << "x" << r.h; },
    [](const Triangle& t) { std::cout << "triangle"; }
}, s1);
```

**Comparison:**

| | Virtual dispatch | `std::variant` |
|---|---|---|
| Open/closed extension | Open (add subclasses without modifying base) | Closed (adding types requires modifying variant) |
| Heap allocation | Yes (usually) | No (value semantics) |
| Dispatch cost | vtable lookup (indirect call) | Switch on index (direct calls) |
| Null state | Possible (null pointer) | No null (always holds one alternative) |
| Pattern matching | `dynamic_cast` | `std::visit` / `std::get_if` |

---

### Q13. What is the covariant return type rule and how does it interact with smart pointers?

**Answer:**

A virtual function in a derived class may have a **covariant return type**: the return type may be a pointer or reference to a derived class rather than the base class, provided the relationship is the same (i.e., `Derived*` where base returns `Base*`).

```cpp
struct Animal {
    virtual Animal* clone() const { return new Animal(*this); }
    virtual ~Animal() = default;
};

struct Dog : Animal {
    Dog* clone() const override { return new Dog(*this); } // covariant: Dog* is-a Animal*
};

Animal* a = new Dog();
Animal* cloned_a = a->clone(); // returns Dog* (via covariant), stored in Animal*
Dog* cloned_d = static_cast<Dog*>(a->clone()); // downcast needed to use as Dog*
```

**Problem with smart pointers:** Covariant return types require raw pointer returns. `std::unique_ptr<Dog>` is NOT covariant with `std::unique_ptr<Animal>` because `unique_ptr` is not a pointer type in the C++ covariance sense.

**Workaround using the NVI pattern:**

```cpp
struct Animal {
    std::unique_ptr<Animal> clone() const {
        return do_clone(); // calls virtual, wraps in unique_ptr
    }
    virtual ~Animal() = default;
private:
    virtual Animal* do_clone() const { return new Animal(*this); }
};

struct Dog : Animal {
private:
    Dog* do_clone() const override { return new Dog(*this); } // covariant internal
};

std::unique_ptr<Animal> a = std::make_unique<Dog>();
std::unique_ptr<Animal> copy = a->clone(); // returns unique_ptr<Animal> wrapping a Dog
```

---

### Q14. What is the Liskov Substitution Principle and how do C++ virtual functions support or violate it?

**Answer:**

**LSP (Liskov Substitution Principle):** Objects of a derived class must be substitutable for objects of the base class without altering the correctness of the program.

In C++ terms: wherever a `Base*` is used, a `Derived*` must work correctly.

**C++ virtual functions support LSP** by ensuring that `Base*->f()` calls the correct overridden implementation regardless of the actual type. But the language does not *enforce* LSP — a derived class can override a function in a way that violates it.

```cpp
struct Rectangle {
    virtual void set_width(int w)  { width = w; }
    virtual void set_height(int h) { height = h; }
    int area() const { return width * height; }
protected:
    int width = 0, height = 0;
};

// LSP VIOLATION: Square is not a substitutable Rectangle
struct Square : Rectangle {
    void set_width(int w)  override { width = height = w; } // maintains square invariant
    void set_height(int h) override { width = height = h; }
};

void test(Rectangle& r) {
    r.set_width(5);
    r.set_height(3);
    assert(r.area() == 15); // fails for Square! set_height(3) also sets width=3
}

Rectangle rect;
test(rect);   // OK

Square sq;
test(sq);     // FAILS: area() returns 9, not 15
```

**LSP-safe designs:**
- Prefer composition over inheritance for IS-IMPLEMENTED-IN-TERMS-OF relationships.
- Make the base class interface abstract and minimal.
- Use `final` on concrete classes to prevent further inheritance that could break LSP.

---

### Q15. What is virtual inheritance construction order and the most-derived class responsibility?

**Answer:**

With virtual inheritance, the **most-derived class** is responsible for constructing virtual base classes, even though intermediate classes also list the virtual base in their initializer lists.

```cpp
struct V {
    int val;
    V(int v) : val(v) { std::cout << "V(" << v << ")\n"; }
};

struct A : virtual V {
    A() : V(1) { std::cout << "A()\n"; } // V(1) used if A is most-derived
};

struct B : virtual V {
    B() : V(2) { std::cout << "B()\n"; } // V(2) used if B is most-derived
};

struct C : A, B {
    C() : V(3), A(), B() { std::cout << "C()\n"; }
    // V(3) in C's init list wins: C is most-derived
    // A() and B()'s V(...) calls are IGNORED (they are not most-derived)
};

C c;
// Output:
// V(3)  <- only once; C's initializer wins
// A()
// B()
// C()
std::cout << c.val; // 3
```

**Construction order with virtual bases:**
1. Virtual bases (in depth-first, left-to-right order of the inheritance DAG).
2. Non-virtual bases (in declaration order in the most-derived class).
3. Members of the most-derived class.

**Practical warning:** If `A()` is constructed as a standalone object (not as a base), then `A`'s `V(1)` initializer is used. The behaviour differs depending on what the most-derived class is. This is a source of subtle bugs when mixing virtual and non-virtual inheritance.

---

### Q16. How do you call a specific base class version of a virtual function?

**Answer:**

Using the scope-resolution operator bypasses virtual dispatch and calls the specified class's implementation directly:

```cpp
struct Base {
    virtual void log() const { std::cout << "Base::log\n"; }
};

struct Mid : Base {
    void log() const override {
        Base::log();             // explicitly call base version
        std::cout << "Mid::log\n";
    }
};

struct Top : Mid {
    void log() const override {
        Mid::log();              // calls Mid::log (which also calls Base::log)
        std::cout << "Top::log\n";
    }
};

Top t;
t.log();
// Base::log
// Mid::log
// Top::log

// Direct call to specific version:
Base* p = &t;
p->Base::log(); // Base::log only — skips virtual dispatch entirely
p->log();       // Top::log — virtual dispatch
```

**Use cases:**
- Calling base class implementation from an override (template method extension, not replacement).
- Testing base class behaviour in isolation.
- Avoiding virtual dispatch overhead in performance-critical paths when type is statically known.

**Warning:** Calling a pure virtual function directly (without an overriding body) is undefined behaviour, even through the scope-resolution operator.

---

### Q17. Explain the interaction between `final`, devirtualisation, and compiler optimisations.

**Answer:**

`final` on a class or virtual function allows the compiler to perform **devirtualisation** — resolving a virtual call at compile time when the static type is the final class.

```cpp
struct Widget final {        // no class can inherit from Widget
    virtual void draw() const { /* ... */ }
};

void render(const Widget& w) {
    w.draw(); // compiler KNOWS w cannot be a derived type
              // => devirtualised to direct call: Widget::draw()
}

// Also: virtual function marked final enables devirtualisation
// even without the class being final
struct Base {
    virtual void f() {}
    virtual void g() final { /* ... */ } // g cannot be overridden
};
struct D : Base {
    void f() override {} // f can still be further overridden
    // void g() override {} // ERROR: g is final
};

void call_g(Base& b) {
    b.g(); // g is final => devirtualised even with Base& (if the compiler can prove
           // g's body doesn't call f() or similar) — depends on compiler sophistication
}
```

**Profile-guided devirtualisation:** Modern compilers (GCC, Clang) can devirtualise calls based on profiling data — if 99% of calls go to `Widget::draw()`, the compiler emits a speculative direct call guarded by a type check, with the slow virtual path as a fallback.

**Practical guidance:** Mark final all classes not intended for subclassing. This documents intent AND enables optimisations. Use `[[clang::noinline]]` and profiling tools to verify when virtual call overhead matters.

---

### Q18. What is the "virtual constructor" pattern?

**Answer:**

C++ does not allow constructors to be virtual (you cannot create a derived object without knowing its type at construction time). The "virtual constructor" is a design pattern that provides dynamic creation of the correct derived type.

```cpp
struct Animal {
    // Factory method: "virtual constructor"
    virtual std::unique_ptr<Animal> create() const = 0;
    virtual std::unique_ptr<Animal> clone()  const = 0;
    virtual ~Animal() = default;
};

struct Dog : Animal {
    std::string name;
    explicit Dog(std::string n) : name(std::move(n)) {}

    std::unique_ptr<Animal> create() const override {
        return std::make_unique<Dog>(""); // default-created Dog
    }
    std::unique_ptr<Animal> clone() const override {
        return std::make_unique<Dog>(*this); // copy of this Dog
    }
};

// Factory registry pattern:
class AnimalFactory {
    std::map<std::string, std::unique_ptr<Animal>> prototypes;
public:
    void register_type(const std::string& name, std::unique_ptr<Animal> proto) {
        prototypes[name] = std::move(proto);
    }
    std::unique_ptr<Animal> create(const std::string& name) const {
        auto it = prototypes.find(name);
        if (it == prototypes.end()) return nullptr;
        return it->second->create();
    }
};
```

---

### Q19. What is the "interface segregation" approach in C++ and how do multiple pure-virtual base classes achieve it?

**Answer:**

Interface segregation means splitting large interfaces into smaller, focused ones so clients only depend on what they use. In C++, multiple inheritance of pure-virtual base classes (interfaces) achieves this:

```cpp
struct Drawable  { virtual void draw()  = 0; virtual ~Drawable() = default; };
struct Saveable  { virtual void save()  = 0; virtual ~Saveable() = default; };
struct Resizable { virtual void resize(int w, int h) = 0; virtual ~Resizable() = default; };

// A full-featured widget implements all interfaces
struct ImageWidget : Drawable, Saveable, Resizable {
    void draw() override   { /* ... */ }
    void save() override   { /* ... */ }
    void resize(int w, int h) override { /* ... */ }
};

// A simple widget only implements what it supports
struct LabelWidget : Drawable {
    void draw() override { /* ... */ }
};

// Functions depend only on the interface they need
void render_all(std::vector<Drawable*>& items) {
    for (auto* d : items) d->draw();
}
void save_all(std::vector<Saveable*>& items) {
    for (auto* s : items) s->save();
}

ImageWidget iw;
LabelWidget lw;
std::vector<Drawable*> drawables = {&iw, &lw}; // both are Drawable
std::vector<Saveable*> saveables = {&iw};        // only ImageWidget
```

**C++ implementation details:**
- Each pure-virtual base class adds a vptr to the object (unless the compiler merges them, which it cannot for separate hierarchies).
- `dynamic_cast` works across all base interfaces because RTTI tracks the full type.
- This pattern is common in plugin architectures, COM/DCOM, and cross-platform SDKs.

---

### Q20. Explain how `typeid` and `dynamic_cast` interact with virtual inheritance.

**Answer:**

With virtual inheritance, `typeid` and `dynamic_cast` correctly identify the most-derived type and handle cross-casts through the virtual base.

```cpp
struct V { virtual ~V() = default; };
struct A : virtual V {};
struct B : virtual V {};
struct C : A, B {};

C c;
A* a = &c;
B* b = &c;
V* v = &c;

// typeid gives the most-derived type regardless of which base pointer is used
std::cout << (typeid(*a) == typeid(C)); // true
std::cout << (typeid(*b) == typeid(C)); // true
std::cout << (typeid(*v) == typeid(C)); // true

// dynamic_cast cross-casts through virtual base
B* b_from_a = dynamic_cast<B*>(a); // OK: A -> virtual V -> B (cross-cast)
// Without virtual V: this cross-cast would fail (return nullptr)
// because A and B don't share a common virtual base

C* c_from_v = dynamic_cast<C*>(v); // downcast through virtual base: OK
```

**Key insight:** Virtual inheritance is required for `dynamic_cast` cross-casts to work. With non-virtual multiple inheritance, cross-casting between sibling bases returns `nullptr` because there is no shared base that the RTTI machinery can use to navigate.

---

## Quick Reference Summary

| Concept | Key Rule |
|---|---|
| Public inheritance | IS-A relationship; preserves Liskov substitutability |
| Virtual function | Resolved at runtime based on dynamic type |
| Pure virtual | = 0; makes class abstract; cannot instantiate |
| `override` | Compiler validates the override — always use it |
| `final` | Prevents subclassing or further overriding; enables devirtualisation |
| Virtual destructor | Required in every polymorphic base class |
| Object slicing | Avoid passing derived objects by value to base type |
| Diamond problem | Solved by virtual inheritance; most-derived constructs virtual base |
| `dynamic_cast` | Runtime-safe downcast; returns nullptr on failure for pointers |
| NVI pattern | Public non-virtual calls private/protected virtual hook |
| vtable | One per class; one vptr per object; enables O(1) dispatch |
