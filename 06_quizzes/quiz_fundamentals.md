# Quiz: C++ Fundamentals — 25 MCQ

Test your understanding of C++ fundamentals: pointers, references, classes, constructors, inheritance, polymorphism, and operator overloading. Each question has one correct answer.

---

## Instructions

For each question, select the single best answer. After attempting all questions, read the detailed explanations in the Answer Key section. Pay particular attention to the explanations for questions you answered incorrectly.

---

## Questions

**Q1.** What is the output of the following code?

```cpp
int x = 10;
int& r = x;
int* p = &r;
*p = 20;
std::cout << x;
```

A) `10`
B) `20`
C) Undefined behaviour
D) Compilation error

---

**Q2.** Which of the following statements about references is true?

A) A reference can be reseated to refer to a different object after initialisation.
B) A reference can be null if explicitly set using `nullptr`.
C) A reference must be initialised when declared.
D) `sizeof(reference)` is always 8 bytes.

---

**Q3.** What does `const` mean in each of the following declarations?

```cpp
const int* p;    // (1)
int* const p;    // (2)
const int* const p;  // (3)
```

A) (1) pointer is const; (2) pointee is const; (3) both are const.
B) (1) pointee is const; (2) pointer is const; (3) both are const.
C) All three are identical.
D) (1) and (2) are the same; (3) adds nothing.

---

**Q4.** A class has the following constructor:

```cpp
class Pair {
    int a_, b_;
public:
    Pair(int a, int b) : b_(b), a_(a) {}
};
```

In what order are `a_` and `b_` initialised?

A) `b_` then `a_` (order of the initialiser list).
B) `a_` then `b_` (order of declaration in the class body).
C) The order is unspecified and implementation-defined.
D) `a_` then `b_` (alphabetical order).

---

**Q5.** What is the effect of marking a constructor `explicit`?

A) The constructor can only be called with `new`.
B) Implicit conversion and copy-initialisation using that constructor are disabled.
C) The constructor runs at compile time.
D) The constructor cannot have default arguments.

---

**Q6.** What is the output?

```cpp
struct A {
    A()  { std::cout << "A"; }
    ~A() { std::cout << "~A"; }
};

int main() {
    A a1;
    {
        A a2;
    }
    std::cout << "X";
}
```

A) `AA~A~AX`
B) `AAX~A~A`
C) `AA~AX~A`
D) `AA~A~AX` with `X` before `~A`

---

**Q7.** Which virtual dispatch mechanism does C++ use?

A) A jump table indexed by the type name string at runtime.
B) A vtable (virtual dispatch table) per class, with a vptr per object pointing to it.
C) A global map from type to function pointer, looked up at runtime.
D) Template instantiation — virtual functions are resolved at compile time.

---

**Q8.** What happens if a base class has a non-virtual destructor and you delete a derived object through a base pointer?

```cpp
struct Base { ~Base() {} };
struct Derived : Base { ~Derived() {} };
Base* p = new Derived;
delete p;
```

A) Both `~Derived` and `~Base` are called (C++ guarantees this).
B) Only `~Base` is called — `~Derived` is not called. This is undefined behaviour.
C) A compilation error occurs.
D) The runtime detects the error and calls both destructors.

---

**Q9.** What is the diamond problem?

A) A performance issue caused by virtual function calls through multiple inheritance.
B) Ambiguity and duplicate base class subobjects arising from multiple inheritance where two paths lead to the same base.
C) A linker error when the same symbol is defined in two translation units.
D) A situation where a class has too many virtual functions.

---

**Q10.** How does `virtual` inheritance solve the diamond problem?

A) It makes the base class destructor virtual automatically.
B) It ensures only one shared subobject of the virtual base exists in the most-derived object.
C) It prohibits calling functions on the ambiguous base.
D) It copies the base class data into each derived class.

---

**Q11.** What is the difference between a pure virtual function and a regular virtual function?

A) A pure virtual function has no definition and makes the class abstract; a regular virtual function has a definition and the class can be instantiated.
B) Pure virtual functions are faster because they skip the vtable.
C) Pure virtual functions can only be overridden once.
D) A regular virtual function cannot be overridden; a pure virtual function must be.

---

**Q12.** Which operators CANNOT be overloaded in C++?

A) `[]`, `()`, `->`, `*`
B) `::`, `.`, `.*`, `?:`
C) `++`, `--`, `<<`, `>>`
D) `+`, `-`, `*`, `/`

---

**Q13.** What is the canonical signature for the prefix `operator++` and postfix `operator++`?

A) Both: `T& operator++()`
B) Prefix: `T& operator++()`, Postfix: `T operator++(int)`
C) Prefix: `T operator++()`, Postfix: `T& operator++(int)`
D) Both: `T operator++(int)`

---

**Q14.** What is the output?

```cpp
class Widget {
    int val_;
public:
    Widget(int v) : val_(v) {}
    operator int() const { return val_; }
};

Widget w(42);
int x = w;       // (1)
int y = w + 1;   // (2)
std::cout << x << " " << y;
```

A) Compilation error — no implicit conversion.
B) `42 43`
C) `42 42`
D) `0 1`

---

**Q15.** Which of the following correctly implements `operator=` using copy-and-swap?

```cpp
class Foo {
    int* data_;
    // ...
};
```

A)
```cpp
Foo& operator=(const Foo& other) {
    if (this == &other) return *this;
    delete data_;
    data_ = new int(*other.data_);
    return *this;
}
```
B)
```cpp
Foo& operator=(Foo other) {   // by value
    swap(*this, other);
    return *this;
}
```
C)
```cpp
Foo& operator=(Foo& other) {  // by non-const reference
    swap(*this, other);
    return *this;
}
```
D)
```cpp
Foo operator=(const Foo& other) {
    return Foo(other);
}
```

---

**Q16.** What does `mutable` do on a class member?

A) Makes the member accessible from outside the class without `public`.
B) Allows the member to be modified in a `const` member function.
C) Makes the member's value persist between function calls.
D) Prevents the member from being copied.

---

**Q17.** What is the default access specifier for members of a `struct` vs a `class`?

A) `struct`: `private`; `class`: `public`.
B) `struct`: `protected`; `class`: `private`.
C) `struct`: `public`; `class`: `private`.
D) Both default to `public`.

---

**Q18.** What does `static` mean when applied to a member variable of a class?

A) The variable is stored on the stack instead of the heap.
B) There is exactly one instance of the variable shared across all objects of the class.
C) The variable is initialised to zero by default.
D) The variable cannot be modified after class construction.

---

**Q19.** What is the output?

```cpp
struct Base {
    virtual void foo() { std::cout << "Base"; }
};
struct Derived : Base {
    void foo() { std::cout << "Derived"; }
};

void bar(Base b) { b.foo(); }  // pass by value

Base* p = new Derived;
p->foo();     // (1)
bar(*p);      // (2)
```

A) (1) `Derived`, (2) `Derived`
B) (1) `Derived`, (2) `Base`
C) (1) `Base`,    (2) `Base`
D) (1) `Base`,    (2) `Derived`

---

**Q20.** What is object slicing?

A) Dividing a large object into smaller cache-line-sized pieces.
B) The loss of derived-class data when a derived object is copied into a base-class value.
C) Accessing a sub-range of a vector using iterators.
D) Splitting a virtual function into multiple overloads.

---

**Q21.** Which of the following is true about `friend` functions?

A) Friend functions become members of the class.
B) A friend function can access private and protected members of the class that granted it friendship.
C) Friendship is transitive: if A is a friend of B, and B is a friend of C, then A is a friend of C.
D) Friend functions can only be declared, not defined, inside the class body.

---

**Q22.** What is the output?

```cpp
int a = 1, b = 2;
int* p = &a;
p = &b;
*p = 10;
std::cout << a << " " << b;
```

A) `10 2`
B) `1 10`
C) `10 10`
D) Undefined behaviour

---

**Q23.** In what order are class members destroyed?

A) In the same order they were declared.
B) In the reverse order they were declared.
C) In the reverse order of the constructor's initialiser list.
D) In alphabetical order.

---

**Q24.** What is the result of calling `sizeof` on a reference?

```cpp
int x = 5;
int& r = x;
std::cout << sizeof(r);
```

A) Size of the reference itself (typically 8 bytes on 64-bit).
B) Size of the referenced type (`sizeof(int)` = 4).
C) Compilation error.
D) Always 0.

---

**Q25.** Which of the following correctly calls a base class constructor from a derived class?

```cpp
struct Base {
    Base(int x) {}
};
struct Derived : Base {
    // Which is correct?
};
```

A)
```cpp
Derived(int x) { Base(x); }   // option A
```
B)
```cpp
Derived(int x) : Base(x) {}   // option B
```
C)
```cpp
Derived(int x) { Base::Base(x); }   // option C
```
D)
```cpp
Derived(int x) { super(x); }   // option D
```

---

## Answer Key

---

**A1. B — `20`**

`r` is a reference to `x`. `p = &r` takes the address of the referenced object (i.e., `p = &x`). `*p = 20` sets `x` to 20. References are aliases; `&r` and `&x` are the same address.

*Why A is wrong:* `x` is modified through `*p`.
*Why C is wrong:* This is entirely well-defined.

---

**A2. C — A reference must be initialised when declared.**

You cannot declare a reference and bind it later (unlike pointers). You cannot reseat a reference after binding — `r = other_object` copies the value, not the reference. A reference cannot be null — binding to a null pointer dereference is undefined behaviour. `sizeof(reference)` yields the size of the referenced type, not a pointer size.

---

**A3. B — (1) pointee is const; (2) pointer is const; (3) both are const.**

Read the declaration right-to-left:
- `const int* p`: p is a pointer to (const int) — the int is const.
- `int* const p`: p is a (const pointer) to int — the pointer is const.
- `const int* const p`: p is a (const pointer) to (const int) — both are const.

---

**A4. B — `a_` then `b_` (order of declaration).**

C++ initialises member variables in the order they are **declared in the class body**, regardless of the order they appear in the initialiser list. This is a common pitfall: the initialiser list order `b_(b), a_(a)` looks like `b` first, but `a_` is declared before `b_`, so `a_` is initialised first. Compilers like GCC will warn about this (`-Wreorder`).

---

**A5. B — Implicit conversion and copy-initialisation are disabled.**

`explicit` prevents the compiler from using a constructor as an implicit conversion. Without `explicit`:
```cpp
void f(MyClass);
f(42);  // allowed: constructs MyClass(42) implicitly
```
With `explicit`:
```cpp
f(42);             // error
f(MyClass{42});    // OK: direct initialisation
```
It has no effect on calls to new, does not force compile-time execution, and does not restrict default arguments.

---

**A6. C — `AA~AX~A`**

- `a1` constructed: prints `A`.
- Inner block: `a2` constructed: prints `A`.
- Inner block ends: `a2` destroyed: prints `~A`.
- `X` is printed.
- `main` ends: `a1` destroyed: prints `~A`.

Final output: `AA~AX~A`

*Why B is wrong:* The inner block destroys `a2` before `X` is printed.

---

**A7. B — A vtable per class with a vptr per object.**

Each class with virtual functions has a vtable: an array of function pointers to the most-overriding version of each virtual function. Each object that has virtual functions stores a hidden vptr (virtual pointer) pointing to its class's vtable. A virtual call `p->foo()` becomes: load vptr from `*p`, index into the vtable, call the function.

---

**A8. B — Only `~Base` is called. This is undefined behaviour.**

When a virtual destructor is absent, `delete p` calls `~Base` but not `~Derived`. Any resources owned by `Derived` (heap memory, file handles, etc.) are leaked. The standard says this is **undefined behaviour** — the derived part is not properly destroyed. Always declare destructors `virtual` in polymorphic base classes.

---

**A9. B — Ambiguity and duplicate base class subobjects.**

In the diamond:
```
     A
    / \
   B   C
    \ /
     D
```
Without virtual inheritance, `D` contains two copies of `A`: one via `B` and one via `C`. Accessing `A`'s members from `D` is ambiguous. With `virtual` inheritance, there is exactly one shared `A` subobject.

---

**A10. B — Only one shared subobject of the virtual base exists.**

`class B : virtual public A` and `class C : virtual public A` instruct the compiler that any most-derived class combining `B` and `C` should contain only one `A` subobject. The most-derived class (`D`) is responsible for constructing `A`.

---

**A11. A — A pure virtual function has no definition and makes the class abstract.**

```cpp
virtual void foo() = 0;  // pure virtual
```
A class with any pure virtual function is abstract — it cannot be instantiated. Derived classes must override all pure virtual functions to become concrete. A pure virtual function CAN have a definition (called explicitly), but this is unusual. Regular virtual functions have definitions and the class can be instantiated normally.

---

**A12. B — `::`, `.`, `.*`, `?:` cannot be overloaded.**

These four operators are not overloadable:
- `::` — scope resolution
- `.` — member access
- `.*` — pointer-to-member access
- `?:` — conditional (ternary) operator

All the operators in options A, C, and D are overloadable.

---

**A13. B — Prefix: `T& operator++()`, Postfix: `T operator++(int)`**

The `int` parameter in the postfix version is a dummy — it exists only to distinguish the signature. Prefix returns a reference (efficient — no copy). Postfix must return the old value by value (a copy made before incrementing). The `int` argument is never used.

---

**A14. B — `42 43`**

`Widget` defines `operator int() const` — a conversion operator. In `int x = w`, the conversion operator is called, giving `x = 42`. In `w + 1`, the compiler converts `w` to `int` (using `operator int()`), then adds 1, giving `43`. So the output is `42 43`.

---

**A15. B — By-value parameter + `swap`.**

Option B is the copy-and-swap idiom:
- `other` is passed by value: the copy constructor runs, creating a temporary.
- `swap(*this, other)` exchanges this object's internals with the temporary.
- The temporary (which now holds `this`'s old data) is destroyed at the end of the function.

This is exception-safe (strong guarantee), self-assignment safe, and handles both copy and move assignment with one function.

Option A has a bug: if `new int(*other.data_)` throws, `data_` has already been deleted — resource lost.
Option C requires a non-const reference — cannot bind to rvalues.
Option D returns by value — incorrect signature for `operator=`.

---

**A16. B — Allows modification in a `const` member function.**

`mutable` exempts a member from the const-ness of a member function. Classic uses: mutex in a const-correct class, lazy caching (memoisation), debug counters.
```cpp
mutable std::mutex mtx_;
void get() const { std::lock_guard lock(mtx_); /* ... */ }
```
It has nothing to do with visibility, lifetime, or copy behaviour.

---

**A17. C — `struct`: `public`; `class`: `private`.**

This is the only difference between `struct` and `class` in C++. Inheritance default also differs: `struct` defaults to `public` inheritance; `class` defaults to `private` inheritance.

---

**A18. B — One instance shared across all objects of the class.**

`static` member variables are not per-object — they are per-class. There is one copy regardless of how many objects are created. They must be defined outside the class body (in a `.cpp` file, in C++17 they can be `inline`). They exist even if no object is created.

---

**A19. B — (1) `Derived`, (2) `Base`**

(1) `p->foo()`: virtual dispatch through a pointer — calls `Derived::foo()`. Prints `Derived`.
(2) `bar(*p)`: `bar` takes `Base` **by value**. `*p` (a `Derived`) is **sliced** when copied into `b`. `b` is a `Base` object — its vptr points to `Base`'s vtable. `b.foo()` calls `Base::foo()`. Prints `Base`.

This is the **object slicing** problem in action.

---

**A20. B — Loss of derived-class data when a derived object is copied into a base-class value.**

When `Derived` is assigned to a `Base` (by value), only the `Base` portion is copied; the `Derived`-specific members are lost ("sliced off"). This is almost always a bug. To avoid it, use pointers or references to the base class rather than values.

---

**A21. B — A friend function can access private and protected members.**

- Friend functions are NOT members — they don't appear in the class's scope or require an object to be called.
- Friendship is NOT inherited: if `A` is a friend of `B`, `A` is not automatically a friend of classes derived from `B`.
- Friendship is NOT transitive: `A` friend of `B`, `B` friend of `C` does NOT make `A` a friend of `C`.
- Friend functions CAN be defined inside the class body (inline friend definitions).

---

**A22. B — `1 10`**

- `p = &a`: p points to a.
- `p = &b`: p is re-pointed to b (pointer reassignment — valid).
- `*p = 10`: b is set to 10.
- `a` is still 1, `b` is now 10.

Output: `1 10`. (If `p` were a reference rather than a pointer, `p = &b` would assign `&b` into `a`, not re-seat the reference.)

---

**A23. B — Reverse order of declaration.**

Members are destroyed in the reverse order they are declared. This mirrors RAII stack semantics: things created last are destroyed first. The fact that the initialiser list may list them in a different order is irrelevant — the standard mandates declaration order for construction and reverse-declaration order for destruction.

---

**A24. B — `sizeof(int)` = 4.**

`sizeof` applied to a reference yields the size of the referenced type, not the size of the reference itself (references do not necessarily have an address or size at the language level). `sizeof(r)` is equivalent to `sizeof(int)` = 4 on most platforms.

---

**A25. B — `: Base(x)` in the member initialiser list.**

The correct way to call a base class constructor is through the member initialiser list (MIL):
```cpp
Derived(int x) : Base(x) {}
```
Option A: `Base(x)` in the body constructs a temporary `Base` object and immediately destroys it — it does NOT initialise the base subobject.
Option C: `Base::Base(x)` is not valid syntax in a constructor body for this purpose.
Option D: `super` is not a keyword in C++ (it exists in Java and Swift, not C++).

---

## See Also

- `01_fundamentals/references_and_pointers.md`
- `01_fundamentals/classes_and_constructors.md`
- `01_fundamentals/inheritance_and_polymorphism.md`
- `01_fundamentals/operator_overloading.md`
