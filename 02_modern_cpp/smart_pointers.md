# Smart Pointers

## Overview

Smart pointers are the primary mechanism for safe, explicit ownership management in modern C++. Raw `new`/`delete` is a code smell in new code. This file covers `unique_ptr`, `shared_ptr`, `weak_ptr`, custom deleters, `enable_shared_from_this`, and the pitfalls that appear in senior-level interviews.

---

## Tier 1 — Fundamentals

### Q1. What problem do smart pointers solve, and what are the three standard smart pointer types?

**Answer:**

Raw `new`/`delete` causes resource leaks when:
- An exception is thrown before `delete` is reached.
- Code paths (early returns, multiple exit points) skip `delete`.
- Ownership rules are unclear, leading to double-free or use-after-free bugs.

Smart pointers apply **RAII** (Resource Acquisition Is Initialization): the destructor automatically releases the resource when the owning object goes out of scope.

| Type | Ownership | Copy | Move |
|---|---|---|---|
| `std::unique_ptr<T>` | Exclusive | Deleted | Yes (O(1)) |
| `std::shared_ptr<T>` | Shared (ref-counted) | Yes (increments count) | Yes |
| `std::weak_ptr<T>` | Non-owning observer | Yes | Yes |

---

### Q2. When should you use `unique_ptr` vs `shared_ptr`?

**Answer:**

**Default to `unique_ptr`.** Shared ownership is a design smell that can hide ownership ambiguity. Use `shared_ptr` only when multiple independent owners genuinely exist with no clear lifetime hierarchy.

Use `unique_ptr` for:
- Factory functions that transfer ownership to the caller.
- PIMPL idiom (unique ownership of the implementation object).
- Managing single-owner resources (file handles, sockets).

Use `shared_ptr` for:
- Caches where multiple users refer to the same object.
- Observer-style graphs where the graph owns its nodes.
- Sharing across threads where the lifetime is unpredictable.

```cpp
// unique_ptr: factory returning sole ownership
std::unique_ptr<Widget> make_widget(int id) {
    return std::make_unique<Widget>(id);
}

// shared_ptr: cache entry shared by multiple lookups
std::shared_ptr<Config> global_config = std::make_shared<Config>();
void init(std::shared_ptr<Config> cfg);   // each holder extends lifetime
```

---

### Q3. What is `make_unique` and `make_shared`, and why should you prefer them over `new`?

**Answer:**

`make_unique<T>(args...)` and `make_shared<T>(args...)` construct the managed object in a single call:

```cpp
// Prefer
auto p = std::make_unique<Widget>(42);
auto s = std::make_shared<Widget>(42);

// Avoid (raw new)
std::unique_ptr<Widget> p(new Widget(42));
std::shared_ptr<Widget> s(new Widget(42));
```

Reasons to prefer `make_*`:

1. **Exception safety.** In `f(shared_ptr<T>(new T), g())`, the order of `new T`, `g()`, and the `shared_ptr` constructor is unsequenced in C++14 and earlier. If `g()` throws after `new T` but before `shared_ptr` captures the pointer, you leak. `make_shared` is atomic with respect to the allocation.

2. **Single allocation (`make_shared` only).** `make_shared` allocates the control block and the `T` together in one block. `shared_ptr<T>(new T)` uses two allocations (one for `T`, one for the control block).

3. **Clarity.** No explicit `new`; the type is stated once.

Limitation: `make_shared` with a custom deleter is not possible (there is no `make_shared(deleter)`). Use the constructor in that case.

---

### Q4. How does `shared_ptr` reference counting work?

**Answer:**

`shared_ptr<T>` contains two pointers:
1. A pointer to the managed `T` object.
2. A pointer to a **control block** that holds:
   - Strong reference count (number of `shared_ptr` instances).
   - Weak reference count (number of `weak_ptr` instances + 1 for the strong group).
   - The deleter.
   - The allocator (if custom).

When a `shared_ptr` is copied, the strong count is incremented. When it is destroyed, the strong count is decremented. When the strong count reaches 0, the managed object is destroyed. When the weak count also reaches 0, the control block is freed.

```cpp
auto sp1 = std::make_shared<int>(42);   // strong=1, weak=1
auto sp2 = sp1;                          // strong=2, weak=1
{
    std::weak_ptr<int> wp = sp1;         // strong=2, weak=2
}                                        // wp dtor: strong=2, weak=1
sp1.reset();                             // strong=1, weak=1
sp2.reset();                             // strong=0 → object destroyed
                                         // weak=0   → control block freed
```

---

### Q5. What is `weak_ptr` and why is it needed?

**Answer:**

`weak_ptr<T>` is a non-owning reference to a `shared_ptr`-managed object. It does not increment the strong reference count, so it cannot prevent the object from being destroyed.

To use the object, call `lock()` which returns a `shared_ptr<T>`. If the object has already been destroyed, `lock()` returns an empty `shared_ptr`.

```cpp
std::shared_ptr<int> sp = std::make_shared<int>(10);
std::weak_ptr<int>   wp = sp;

sp.reset();   // object destroyed

if (auto locked = wp.lock()) {
    std::cout << *locked;   // not reached
} else {
    std::cout << "expired\n";   // this runs
}
```

Primary uses:
1. **Breaking circular references** (the main use case — see Q8).
2. **Caches** that observe shared objects without extending their lifetime.
3. **Observer pattern** where the observer should not keep the subject alive.

---

## Tier 2 — Intermediate

### Q6. What are custom deleters and when would you use one?

**Answer:**

A deleter is a callable invoked when the managed object's reference count drops to zero. By default it calls `delete` (or `delete[]` for arrays). Custom deleters allow `unique_ptr` and `shared_ptr` to manage any resource that follows an acquire/release pattern.

```cpp
// unique_ptr: deleter is part of the type
auto file_close = [](FILE* f) { if (f) fclose(f); };
using FilePtr = std::unique_ptr<FILE, decltype(file_close)>;

FilePtr fp(fopen("data.txt", "r"), file_close);

// shared_ptr: deleter is type-erased (stored in control block)
std::shared_ptr<FILE> sfp(fopen("data.txt", "r"),
                           [](FILE* f){ if(f) fclose(f); });

// Useful for C API resources
std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)>
    win(SDL_CreateWindow(...), SDL_DestroyWindow);
```

**Key difference:** `unique_ptr`'s deleter is part of the type and is stored inline (zero overhead for stateless deleters). `shared_ptr`'s deleter is type-erased and stored in the control block (no type penalty on `shared_ptr<T>` itself).

---

### Q7. What is `enable_shared_from_this` and when do you need it?

**Answer:**

If a member function needs to return a `shared_ptr` to itself (`this`), creating `shared_ptr<T>(this)` is **wrong** — it creates a new, independent control block, leading to double-free.

Inheriting from `std::enable_shared_from_this<T>` allows calling `shared_from_this()` inside a member function to return a `shared_ptr` that shares ownership with the existing `shared_ptr`.

```cpp
#include <memory>

class Node : public std::enable_shared_from_this<Node> {
public:
    std::shared_ptr<Node> get_self() {
        return shared_from_this();   // correct: same control block
    }
};

auto n = std::make_shared<Node>();
auto n2 = n->get_self();
std::cout << n.use_count();   // 2 — both share the same object

// WRONG — do not do this:
Node raw;
// raw.get_self();   // undefined behaviour: no owning shared_ptr exists
```

**Precondition:** `shared_from_this()` may only be called if the object is already managed by at least one `shared_ptr`. Calling it on a raw or stack-allocated object is undefined behaviour (throws `std::bad_weak_ptr` since C++17 when the weak_this is expired).

---

### Q8. Show a circular reference with `shared_ptr` and explain how to fix it.

**Answer:**

```cpp
#include <memory>
#include <iostream>

struct Node {
    int val;
    std::shared_ptr<Node> next;   // strong reference
    ~Node() { std::cout << "~Node(" << val << ")\n"; }
};

void bad_cycle() {
    auto a = std::make_shared<Node>(Node{1, nullptr});
    auto b = std::make_shared<Node>(Node{2, nullptr});
    a->next = b;
    b->next = a;   // cycle: a → b → a
    // When function ends:
    // a ref count: 2 (from `a` and `b->next`) → decremented to 1 — NOT zero
    // b ref count: 2 (from `b` and `a->next`) → decremented to 1 — NOT zero
    // Neither destructor is called — MEMORY LEAK
}
```

Fix: break the cycle with `weak_ptr`:

```cpp
struct NodeFixed {
    int val;
    std::shared_ptr<NodeFixed> next;   // strong: owns child
    std::weak_ptr<NodeFixed>   prev;   // weak: back-reference, no ownership
    ~NodeFixed() { std::cout << "~NodeFixed(" << val << ")\n"; }
};

void good_cycle() {
    auto a = std::make_shared<NodeFixed>(NodeFixed{1, nullptr});
    auto b = std::make_shared<NodeFixed>(NodeFixed{2, nullptr});
    a->next = b;      // strong: a → b
    b->prev = a;      // weak:   b ⇢ a (no count)
    // When function ends:
    // a ref count: 1 (from `a`) → decremented to 0 → ~NodeFixed(1) called
    // b ref count: 2 (from `b` and `a->next`) → 1 → 0 → ~NodeFixed(2) called
}
```

---

### Q9. How thread-safe is `shared_ptr`?

**Answer:**

The **reference count** operations (increment/decrement) are **atomic** — it is safe to copy, destroy, or move `shared_ptr` instances from multiple threads simultaneously, even if they point to the same object.

However, **accessing the pointed-to object** through `shared_ptr` is **not** thread-safe. You need separate synchronisation (mutex, atomic member) to protect the object's data.

```cpp
// Thread-safe: sp1 and sp2 are different shared_ptr objects sharing the same object
std::shared_ptr<int> sp1 = std::make_shared<int>(0);
std::shared_ptr<int> sp2 = sp1;  // atomic ref-count increment

// Thread A               // Thread B
sp1.reset();              sp2.reset();   // safe: ref count ops are atomic

// NOT thread-safe: reading/writing *sp1 concurrently needs a mutex
// Thread A              // Thread B
*sp1 = 42;               int v = *sp1;  // data race!
```

`std::atomic<std::shared_ptr<T>>` (C++20) provides fully atomic load/store/exchange of the `shared_ptr` itself, enabling lock-free sharing of the pointer.

---

### Q10. What is the difference between `shared_ptr<T>(new T)` and `make_shared<T>()`?

**Answer:**

| Property | `shared_ptr<T>(new T(args))` | `make_shared<T>(args)` |
|---|---|---|
| Allocations | 2 (object + control block) | 1 (combined) |
| Cache locality | Poor (two separate blocks) | Good (one block) |
| Custom deleter | Supported | Not supported |
| Exception safety | Risk in multi-arg calls | Always safe |
| Memory release | Object and control block freed separately | Control block freed only after all weak_ptrs die |

The last point means `make_shared` can delay freeing the object's memory until all `weak_ptr` instances expire (because the object is part of the combined block). With two allocations, the object's memory is freed when strong count reaches 0, independent of weak_ptr lifetimes.

---

### Q11. Can `unique_ptr` be converted to `shared_ptr`?

**Answer:**

Yes. `shared_ptr<T>` has a constructor that accepts `unique_ptr<T, D>&&`. This moves ownership from `unique_ptr` to `shared_ptr` — the `unique_ptr` becomes empty and the `shared_ptr` becomes the sole owner (count = 1).

```cpp
std::unique_ptr<Widget> uptr = std::make_unique<Widget>(42);
std::shared_ptr<Widget> sptr = std::move(uptr);  // uptr is now null
// sptr.use_count() == 1
```

The reverse conversion — `shared_ptr` to `unique_ptr` — is **not possible**, because the resource may have multiple shared owners.

This one-way conversion enables a useful factory pattern:

```cpp
// Factory always returns unique_ptr (explicit sole ownership)
std::unique_ptr<Base> create(int id) {
    if (id == 0) return std::make_unique<DerivedA>();
    return std::make_unique<DerivedB>();
}

// Caller can promote to shared_ptr if sharing is needed
std::shared_ptr<Base> shared = create(1);
```

---

### Q12. What is `std::make_unique` doing under the hood?

**Answer:**

```cpp
// Standard library implementation (simplified)
template<typename T, typename... Args>
std::unique_ptr<T> make_unique(Args&&... args) {
    return std::unique_ptr<T>(new T(std::forward<Args>(args)...));
}
```

For array types:
```cpp
template<typename T>
std::unique_ptr<T[]> make_unique(std::size_t n) {
    return std::unique_ptr<T[]>(new T[n]());
}
```

`make_unique` was not in C++11 — it was added in C++14. The C++11 workaround was `unique_ptr<T>(new T(args...))`.

---

## Tier 3 — Advanced

### Q13. Implement a thread-safe `shared_ptr` cache using `weak_ptr`.

**Answer:**

A weak-ptr cache lets multiple callers share live objects without preventing destruction when no one needs them:

```cpp
#include <memory>
#include <unordered_map>
#include <mutex>
#include <string>

class TextureCache {
public:
    std::shared_ptr<Texture> get(const std::string& path) {
        std::lock_guard lock(mutex_);
        auto it = cache_.find(path);
        if (it != cache_.end()) {
            if (auto sp = it->second.lock()) {
                return sp;   // still alive: return shared reference
            }
        }
        // Load fresh; weak_ptr will expire when all callers are done
        auto sp = std::make_shared<Texture>(path);
        cache_[path] = sp;
        return sp;
    }

    void purge_expired() {
        std::lock_guard lock(mutex_);
        for (auto it = cache_.begin(); it != cache_.end(); ) {
            if (it->second.expired()) it = cache_.erase(it);
            else ++it;
        }
    }

private:
    std::mutex mutex_;
    std::unordered_map<std::string, std::weak_ptr<Texture>> cache_;
};
```

---

### Q14. Explain `shared_ptr` aliasing constructor.

**Answer:**

`shared_ptr<T>(const shared_ptr<U>& owner, T* ptr)` creates a `shared_ptr<T>` that:
- **Controls** the lifetime of `owner`'s object (shares the control block).
- **Points to** `ptr` (which may be a member of `owner`'s object, or anything else).

This is useful for pointing into a subobject while keeping the parent alive:

```cpp
struct Config {
    int   version;
    float timeout;
};

auto cfg = std::make_shared<Config>(Config{2, 30.0f});

// Alias: points to cfg->timeout but keeps the whole Config alive
std::shared_ptr<float> timeout_ptr(cfg, &cfg->timeout);

cfg.reset();   // strong count still 1 (timeout_ptr holds it)
std::cout << *timeout_ptr;  // safe: Config is still alive
```

The aliasing constructor does not allocate. Both `shared_ptr` instances share the same control block.

---

### Q15. What are the ownership anti-patterns with `shared_ptr`?

**Answer:**

1. **Passing `shared_ptr` by value when only observation is needed.**
   Prefer `const T&` or `T*` for parameters that do not need to participate in ownership.

2. **Creating `shared_ptr` from a raw `this` without `enable_shared_from_this`.**
   Results in two independent control blocks and double-free.

3. **Circular references without `weak_ptr`.**
   Objects are never destroyed; use `weak_ptr` for back-references.

4. **Copying `shared_ptr` in a hot loop.**
   Each copy is an atomic increment/decrement. In high-throughput code, pass by `const shared_ptr<T>&` or cache locally.

5. **Using `shared_ptr` when `unique_ptr` suffices.**
   `unique_ptr` has zero overhead over a raw pointer. `shared_ptr` adds control block allocation and atomic ref-count operations.

6. **Storing `shared_ptr` in containers that are frequently copied.**
   Each container copy is O(n) atomic operations. Consider `vector<unique_ptr<T>>` or `vector<T>` depending on the use case.

---

### Q16. How do you safely pass `shared_ptr` across DLL/library boundaries?

**Answer:**

Each `.dll` or `.so` may have its own heap. Raw pointers across boundaries risk double-free if the allocator differs. `shared_ptr` mitigates this by:
- Bundling the deleter with the control block. As long as the deleter (which is code in the correct module) performs the `delete`, the pointer is freed by the right heap.

```cpp
// library.h — exported factory (allocates in library's heap)
extern "C" void* create_widget();

// Wrap raw pointer with a deleter that calls the library's destructor
void destroy_widget_lib(Widget* w);

std::shared_ptr<Widget> wrap_from_lib() {
    return std::shared_ptr<Widget>(
        static_cast<Widget*>(create_widget()),
        destroy_widget_lib   // deleter lives in the library module
    );
}
```

The caller's code never calls `delete`; the library's deleter does. This is safe even if the executable and library use different CRTs on Windows.

---

### Q17. What does `std::owner_before` do and when would you use it?

**Answer:**

`sp1.owner_before(sp2)` provides a strict weak ordering based on the **control block** address, not the managed pointer address. This allows using `shared_ptr` in ordered containers (`std::set`, `std::map`) where you want aliased pointers (same control block, different managed pointers) to compare as equal-ranked.

```cpp
#include <set>
#include <memory>

struct OwnerLess {
    template<typename T>
    bool operator()(const std::shared_ptr<T>& a,
                    const std::shared_ptr<T>& b) const noexcept {
        return a.owner_before(b);
    }
};

std::set<std::shared_ptr<int>, OwnerLess> s;
```

`std::owner_less<shared_ptr<T>>` in the standard library provides exactly this comparator.

---

### Q18. Compare `unique_ptr` performance to a raw pointer.

**Answer:**

A `unique_ptr` with a default deleter (`std::default_delete<T>`) has:
- **Size:** exactly the same as a raw pointer (one pointer). Zero overhead.
- **Dereference:** same as raw pointer — no indirection, no count.
- **Destruction:** one call to `delete`; compiler inlines `std::default_delete`.
- **Move:** two pointer copies (old and new) + null-assignment of source.

```cpp
static_assert(sizeof(std::unique_ptr<int>) == sizeof(int*));
```

With a **stateful custom deleter**, the `unique_ptr` is larger (pointer + deleter):

```cpp
auto lam = [captured = 42](int* p){ delete p; };
std::unique_ptr<int, decltype(lam)> up(new int, lam);
// sizeof(up) > sizeof(int*) — lam's captured state is stored inline
```

Stateless deleters (function pointers, empty lambda) are zero-size due to empty-base optimisation.

---

### Q19. What is `std::weak_ptr::lock` vs `std::shared_ptr` constructor from `weak_ptr`?

**Answer:**

| | `wp.lock()` | `shared_ptr<T>(wp)` |
|---|---|---|
| Expired behaviour | Returns empty `shared_ptr` | Throws `std::bad_weak_ptr` |
| Use case | Conditional access (check before use) | Required access (failure is exceptional) |

```cpp
std::weak_ptr<int> wp = make_shared_and_expire();

// Pattern 1: optional access
if (auto sp = wp.lock()) {
    use(*sp);
}

// Pattern 2: mandatory access (throws if expired)
try {
    std::shared_ptr<int> sp(wp);
    use(*sp);
} catch (const std::bad_weak_ptr&) {
    handle_expired();
}
```

Prefer `lock()` in code paths where expiry is normal (caches, observers). Prefer the throwing constructor where the contract requires the object to still be alive.

---

### Q20. What is `std::unique_ptr<T[]>` and when should you use it instead of `std::vector<T>`?

**Answer:**

`std::unique_ptr<T[]>` manages a heap-allocated array via `delete[]`:

```cpp
auto arr = std::make_unique<int[]>(100);
arr[0] = 42;   // operator[] provided for array specialisation
// No operator* or operator->
```

Use it over `std::vector<T>` when:
- You need to interface with C APIs that allocate arrays.
- The array size is fixed at construction and you do not need `push_back`, `resize`, etc.
- You want guaranteed contiguous storage with no bookkeeping overhead (no stored size/capacity members — just one pointer).

In most cases, `std::vector<T>` is preferable: it tracks its own size, is moveable, and provides richer interface. `unique_ptr<T[]>` is essentially `delete[]` RAII with array-subscript access.

```cpp
// Wrapping a C API buffer
extern "C" char* allocate_c_buffer(int n);  // caller must free with free()
std::unique_ptr<char, decltype(&free)> buf(allocate_c_buffer(256), free);
```

---

## Summary Reference

| Smart pointer | Ownership | Overhead | Key use |
|---|---|---|---|
| `unique_ptr<T>` | Exclusive | Zero (default deleter) | Factory, PIMPL, sole owner |
| `shared_ptr<T>` | Shared | Control block + atomic ref count | Shared caches, shared graphs |
| `weak_ptr<T>` | None (observer) | Minimal | Break cycles, optional observer |
| `shared_ptr<T>` aliasing | Shared (parent) | Zero extra | Point to member, keep parent alive |

**Golden rules:**
1. Prefer `unique_ptr` as the default.
2. Always use `make_unique` / `make_shared`.
3. Use `weak_ptr` to break cycles and implement optional observers.
4. Mark move constructors `noexcept` so containers prefer moves.
5. Inherit `enable_shared_from_this` when a class needs to produce `shared_ptr<this>`.
