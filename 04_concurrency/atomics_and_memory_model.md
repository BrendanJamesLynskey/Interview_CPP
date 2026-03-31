# Atomics and the C++ Memory Model

## Overview

The C++ memory model defines the rules for how threads observe each other's memory writes. `std::atomic` provides lock-free, race-free access to individual variables. Understanding memory orderings (`relaxed`, `acquire`, `release`, `seq_cst`) and the happens-before relationship is one of the most challenging areas tested in senior C++ interviews.

---

## Tier 1 — Fundamentals

### Q1. What is a data race and why is it undefined behaviour?

**Answer:**

A **data race** occurs when:
1. Two or more threads access the same memory location concurrently.
2. At least one access is a write.
3. The accesses are not synchronised.

Data races are **undefined behaviour** in C++. The compiler and CPU assume no data races exist and make optimisations (reordering, caching in registers, eliminating reads) that are invalid in the presence of races:

```cpp
int x = 0;

// Thread A:        // Thread B:
x = 1;             int y = x;   // data race: UB
```

Consequences:
- The compiler may hoist `x` into a register and never re-read it.
- The CPU may reorder the write past subsequent operations.
- The result is completely unpredictable.

Fix: use `std::atomic<int>` or protect both accesses with the same mutex.

---

### Q2. What is `std::atomic<T>` and what operations does it provide?

**Answer:**

`std::atomic<T>` wraps a type `T` and makes read/write/modify operations atomically visible across threads:

```cpp
#include <atomic>

std::atomic<int>  counter{0};
std::atomic<bool> flag{false};

// Load (read)
int val = counter.load();               // or: int val = counter;

// Store (write)
counter.store(42);                       // or: counter = 42;

// Exchange: store new value, return old
int old = counter.exchange(10);

// Compare-and-swap (weak/strong)
int expected = 0;
bool swapped = counter.compare_exchange_strong(expected, 1);
// If counter == expected: sets counter=1, returns true
// Otherwise: sets expected=actual_value, returns false

// Arithmetic (for integral types)
counter++;                   // post-increment
++counter;                   // pre-increment
counter += 5;
counter.fetch_add(5);        // returns old value
counter.fetch_sub(3);
counter.fetch_and(0xFF);     // bitwise AND
counter.fetch_or(0x01);
counter.fetch_xor(0x10);
```

All these operations are atomic — they appear indivisible to other threads.

---

### Q3. What are the six memory orderings and what do they mean?

**Answer:**

| Memory order | Meaning |
|---|---|
| `memory_order_relaxed` | No synchronisation or ordering constraints; only atomicity |
| `memory_order_consume` | Deprecated in practice; data dependency ordering (avoid) |
| `memory_order_acquire` | Prevents later memory accesses from moving before this load |
| `memory_order_release` | Prevents earlier memory accesses from moving after this store |
| `memory_order_acq_rel` | Combine acquire + release (used for read-modify-write) |
| `memory_order_seq_cst` | Sequential consistency: total global order (default) |

```cpp
std::atomic<int> x{0};
std::atomic<bool> ready{false};
int data = 0;

// Producer
data = 42;                                       // (1)
ready.store(true, std::memory_order_release);    // (2) — (1) happens before (2)

// Consumer
while (!ready.load(std::memory_order_acquire)) {} // (3) — (2) synchronises-with (3)
assert(data == 42);                              // (4) — sees data=42 (guaranteed)
```

The `release` store synchronises-with the `acquire` load. This creates a **happens-before** relationship: everything before the release is visible after the acquire.

---

### Q4. What is the default memory ordering and when is it safe to use a weaker one?

**Answer:**

The default for all atomic operations is `memory_order_seq_cst` — the strongest and safest ordering. It provides a single total order over all `seq_cst` operations visible to all threads.

**When to use weaker orderings:**

- `memory_order_relaxed`: Only need atomicity, no ordering. Example: a counter that is only summed at the end of a program. All increments are atomic, but their relative order does not matter.

- `memory_order_release` / `acquire`: When one thread publishes data for another thread to consume. Cheaper than `seq_cst` on x86 (no `MFENCE`/`SFENCE` needed), significant on ARM/POWER.

- `memory_order_acq_rel`: For atomic read-modify-write operations (e.g., `compare_exchange`) that need both sides of a synchronisation point.

```cpp
// Relaxed: counter only ever read after all threads join
std::atomic<int> total{0};
// Thread workers:
total.fetch_add(1, std::memory_order_relaxed);

// Release/acquire: flag-based publication
// (safer than seq_cst, often zero extra cost on x86)
flag.store(true, std::memory_order_release);
```

**Rule:** Start with `seq_cst`. Only weaken after profiling demonstrates a bottleneck, and only if you can formally verify the happens-before chain is preserved.

---

### Q5. What is `compare_exchange_strong` vs `compare_exchange_weak`?

**Answer:**

Both perform: "if `*this == expected`, store `desired` and return `true`; else set `expected = *this` and return `false`."

- `compare_exchange_strong`: Never fails spuriously. Use when the CAS must succeed if the value truly equals expected (e.g., in a loop-free path).
- `compare_exchange_weak`: May fail spuriously (returns `false` even when the value matches). Faster on some architectures (especially LL/SC based ones like ARM). Use in a retry loop.

```cpp
// compare_exchange_weak in a lock-free increment loop:
std::atomic<int> counter{0};

void safe_increment() {
    int expected = counter.load(std::memory_order_relaxed);
    while (!counter.compare_exchange_weak(
                expected, expected + 1,
                std::memory_order_release,  // success ordering
                std::memory_order_relaxed)) // failure ordering
        ; // retry: expected is updated to actual value on failure
}
```

Use `weak` in retry loops (where spurious failure is acceptable), `strong` in single-shot contexts.

---

## Tier 2 — Intermediate

### Q6. Explain happens-before and synchronises-with.

**Answer:**

**Happens-before** is the fundamental ordering relation. If A happens-before B, then B observes all side effects of A.

**Synchronises-with** is the mechanism that establishes happens-before across threads:
- A `release` store on atomic X **synchronises-with** an `acquire` load on the same X that observes the stored value.
- `mutex::unlock()` synchronises-with `mutex::lock()`.
- Thread creation synchronises-with the start of the new thread.
- `thread::join()` is synchronised-with the end of the joined thread.

```
Thread 1: data = 42; flag.store(true, release);
                                      ^
                                      | synchronises-with
                                      v
Thread 2:            while(!flag.load(acquire)); assert(data==42);
```

The happens-before chain:
- `data = 42` happens-before `flag.store` (sequenced-before in Thread 1)
- `flag.store` synchronises-with `flag.load` (release-acquire pair)
- `flag.load` happens-before `assert(data==42)` (sequenced-before in Thread 2)
- Therefore: `data = 42` happens-before `assert(data==42)` — the assertion holds.

---

### Q7. What are memory fences (`std::atomic_thread_fence`) and when do you use them?

**Answer:**

A fence is a standalone synchronisation instruction that establishes ordering without being attached to a specific atomic variable:

```cpp
// Release fence: all stores before the fence are not reordered past it
std::atomic_thread_fence(std::memory_order_release);

// Acquire fence: all loads after the fence are not reordered before it
std::atomic_thread_fence(std::memory_order_acquire);

// Fences are useful when you need to synchronise a batch of non-atomic stores/loads:
int a = 1, b = 2;
std::atomic<bool> published{false};

// Thread A:
a = 10; b = 20;
std::atomic_thread_fence(std::memory_order_release);
published.store(true, std::memory_order_relaxed);

// Thread B:
while (!published.load(std::memory_order_relaxed));
std::atomic_thread_fence(std::memory_order_acquire);
// Now safe to read a and b
assert(a == 10 && b == 20);
```

Fences are more general than per-operation ordering but also harder to reason about. In practice, prefer per-operation ordering (release/acquire on the atomic itself).

---

### Q8. What is sequential consistency and when is it too strong?

**Answer:**

`memory_order_seq_cst` provides a **total global order** of all `seq_cst` operations. Every thread agrees on the order. This is the strongest guarantee and maps to the intuitive "all threads see the same interleaving."

```cpp
std::atomic<int> x{0}, y{0};

// Thread A:             Thread B:
x.store(1);             y.store(1);
int ry = y.load();      int rx = x.load();

// With seq_cst: impossible for both rx==0 and ry==0 simultaneously.
// With relaxed: both could see 0.
```

On x86, `seq_cst` stores compile to `MFENCE` + `MOV` or `XCHG`, which flushes the store buffer. On ARM, additional `DMB` barriers are needed. This overhead is measurable in high-throughput lock-free code.

Use weaker orderings (release/acquire) when:
- You only need a producer-consumer relationship (not global order).
- The critical path is in a tight loop.
- Profiling confirms `seq_cst` overhead.

---

### Q9. How do you implement a spin-lock using `std::atomic_flag`?

**Answer:**

`std::atomic_flag` is the only type guaranteed to be lock-free on all platforms. It has two states: set and clear.

```cpp
#include <atomic>

class SpinLock {
public:
    void lock() {
        // test_and_set returns the previous value
        // Loop until we successfully set it to true (was false = unlocked)
        while (flag_.test_and_set(std::memory_order_acquire))
            ; // spin (optionally: add _mm_pause() on x86)
    }

    void unlock() {
        flag_.clear(std::memory_order_release);
    }

    // RAII wrapper
    class Guard {
    public:
        explicit Guard(SpinLock& sl) : sl_(sl) { sl_.lock(); }
        ~Guard() { sl_.unlock(); }
        Guard(const Guard&) = delete;
        Guard& operator=(const Guard&) = delete;
    private:
        SpinLock& sl_;
    };

private:
    std::atomic_flag flag_ = ATOMIC_FLAG_INIT;
};
```

**Limitations of spin-locks:**
- Burn CPU while spinning — only suitable for very short critical sections.
- No starvation guarantees.
- May perform poorly under contention compared to `std::mutex` (which yields to the OS scheduler).
- Use CPU hints (`std::this_thread::yield()` or `_mm_pause()` on x86) to reduce contention.

---

### Q10. What is the ABA problem and how do you solve it?

**Answer:**

In a lock-free algorithm using CAS:
1. Thread 1 reads value A from node X.
2. Thread 2 pops A, processes it, then pushes a new node that happens to have the same address (A) — perhaps because the memory was reused.
3. Thread 1 performs CAS: "if X == A, set X = B". The CAS succeeds — but the node A is now a different, reused object. Thread 1 corrupts the structure.

**Solutions:**

1. **Tagged pointer (ABA counter):** Attach a version counter to the pointer. Both the pointer and counter are updated together (requires 128-bit CAS or packed into 64 bits on 64-bit platforms using tag bits in the low bits of aligned pointers).

```cpp
struct TaggedPtr {
    T*       ptr;
    uint64_t tag;
};
std::atomic<TaggedPtr> head;

// CAS: match both ptr and tag
TaggedPtr expected = head.load();
TaggedPtr desired  = {new_node, expected.tag + 1};
head.compare_exchange_strong(expected, desired);
```

2. **Hazard pointers:** Track which nodes are currently being accessed and prevent reclamation until they are released.

3. **Epoch-based reclamation:** Nodes are freed only after all threads have passed through a "safe point."

4. **Use a lock:** Mutex-protected structures are immune to ABA by construction.

---

## Tier 3 — Advanced

### Q11. How does `std::atomic<T>` work for non-trivially-copyable types?

**Answer:**

`std::atomic<T>` requires `T` to be **trivially copyable** (C++ standard requirement). For non-trivial types, atomic operations cannot be lock-free — but the standard allows `std::atomic<T>` to use an internal lock:

```cpp
// Check at compile time:
static_assert(std::atomic<int>::is_always_lock_free);        // true on all x86
static_assert(std::atomic<double>::is_always_lock_free);      // true on x86-64
static_assert(std::atomic<std::string>::is_always_lock_free); // false — uses lock

// Runtime check:
std::atomic<SomeStruct> a;
bool lf = a.is_lock_free();  // may vary by alignment/size
```

For custom types up to the platform's native atomic size (typically 8 bytes on 64-bit), a `struct` may be lock-free:

```cpp
struct Pair { int x, y; };   // 8 bytes
std::atomic<Pair> ap;
// May or may not be lock-free (128-bit CAS on x86: compiler-dependent)
```

For larger types, `std::atomic<T>` uses a hidden mutex. Prefer dedicated atomic types for performance-critical code.

---

### Q12. Explain the implementation of the Double-Checked Locking Pattern using atomics.

**Answer:**

Correct DCLP using `std::atomic` (see also `threads_and_mutexes.md` Q12):

```cpp
class Singleton {
public:
    static Singleton* get() {
        Singleton* p = instance_.load(std::memory_order_acquire);
        if (!p) {
            std::lock_guard lock(mtx_);
            p = instance_.load(std::memory_order_relaxed);
            if (!p) {
                p = new Singleton();
                instance_.store(p, std::memory_order_release);
            }
        }
        return p;
    }

private:
    static std::atomic<Singleton*> instance_;
    static std::mutex mtx_;
};
```

The acquire load ensures that if we see a non-null pointer, we see the fully-constructed Singleton (because the release store happened-before the acquire load). The relaxed inner load is safe since we hold the mutex.

In modern C++, prefer the Meyers Singleton (function-local static).

---

### Q13. What is the C++ memory model's treatment of `volatile` vs `std::atomic`?

**Answer:**

| | `volatile` | `std::atomic` |
|---|---|---|
| Prevents compiler optimisation | Yes (no caching in register) | Yes |
| Prevents CPU reordering | No | Yes (with appropriate ordering) |
| Multi-thread safe | No | Yes |
| Use case | Memory-mapped I/O, signal handlers | Inter-thread communication |

`volatile` does NOT guarantee atomic access or visibility across threads. It is not a substitute for `std::atomic`:

```cpp
volatile bool ready = false;
int data = 0;

// Thread A:
data = 42;
ready = true;   // volatile: not atomic, no memory barrier

// Thread B:
while (!ready); // no acquire semantics
int x = data;  // may see stale data — data race!
```

`volatile` only prevents the compiler from eliminating the read/write (useful for hardware registers). It says nothing about thread visibility or ordering.

---

### Q14. How does `std::atomic<shared_ptr<T>>` work in C++20?

**Answer:**

Before C++20, the standard did not define atomic operations on `shared_ptr` directly. Non-atomic use of `shared_ptr` from multiple threads without synchronisation is undefined behaviour. The workaround was `std::atomic_load`/`std::atomic_store` free functions (deprecated in C++20).

C++20 adds `std::atomic<std::shared_ptr<T>>`:

```cpp
#include <memory>
#include <atomic>

std::atomic<std::shared_ptr<Widget>> global_widget;

// Thread A: atomically publish a new widget
auto w = std::make_shared<Widget>(42);
global_widget.store(w, std::memory_order_release);

// Thread B: atomically load the current widget
auto current = global_widget.load(std::memory_order_acquire);
if (current) current->use();

// Atomic compare-and-exchange:
std::shared_ptr<Widget> expected = old_widget;
bool ok = global_widget.compare_exchange_strong(expected, new_widget);
```

This enables truly lock-free shared ownership of an object between threads.

---

### Q15. What output does the following produce and why?

```cpp
#include <atomic>
#include <thread>
#include <iostream>

std::atomic<int> x{0}, y{0};
int r1, r2;

void thread_a() {
    x.store(1, std::memory_order_relaxed);
    r1 = y.load(std::memory_order_relaxed);
}

void thread_b() {
    y.store(1, std::memory_order_relaxed);
    r2 = x.load(std::memory_order_relaxed);
}

int main() {
    std::thread a(thread_a), b(thread_b);
    a.join(); b.join();
    std::cout << r1 << " " << r2 << '\n';
}
```

**Answer:**

With `memory_order_relaxed`, any of the following outcomes are valid:
- `0 0` — both threads read before the other's store is visible.
- `0 1` — thread_a reads y=0, thread_b reads x=1.
- `1 0` — thread_a reads y=1, thread_b reads x=0.
- `1 1` — both see the other's store.

`r1=0, r2=0` is the surprising one: it can occur because relaxed ordering places no constraint on the order in which stores become visible to other threads. Thread A's store to x may not be visible to Thread B at the time of Thread B's load, even though Thread A ran first.

This would be forbidden with `seq_cst` ordering — sequential consistency prevents both `r1=0` and `r2=0` simultaneously.

---

## Summary Reference

| Ordering | Guarantees | Cost (ARM) |
|---|---|---|
| `relaxed` | Atomicity only | Cheapest |
| `release` | All prior writes visible before this store | Cheap (no fence on x86) |
| `acquire` | All subsequent reads see stores before paired release | Cheap (no fence on x86) |
| `acq_rel` | Both sides (for RMW operations) | Moderate |
| `seq_cst` | Total global order | Most expensive |

**Golden rules:**
1. A data race is undefined behaviour — use `std::atomic` or mutexes.
2. Start with `seq_cst`; only weaken after profiling and formal verification.
3. `volatile` is NOT a threading primitive — it prevents compiler optimisation but not CPU reordering.
4. `release` store + `acquire` load creates happens-before — the key pattern for publication.
5. `compare_exchange_weak` in a loop, `compare_exchange_strong` for single-shot.
6. ABA requires tagged pointers, hazard pointers, or epoch-based reclamation to solve.
