# Threads and Mutexes

## Overview

The C++ threading model (C++11 and later) provides `std::thread`, a rich set of mutex types, RAII lock wrappers, condition variables, and `std::jthread` (C++20). Mastering these primitives and their pitfalls is essential for systems programming interviews.

---

## Tier 1 — Fundamentals

### Q1. How do you create and join a `std::thread`?

**Answer:**

```cpp
#include <thread>
#include <iostream>

void work(int id) {
    std::cout << "Thread " << id << " running\n";
}

int main() {
    std::thread t1(work, 1);        // starts immediately
    std::thread t2([]{              // lambda works too
        std::cout << "Lambda thread\n";
    });

    t1.join();   // blocks until t1 finishes
    t2.join();
}
```

**Critical rules:**
- A `std::thread` object must either be `join()`ed or `detach()`ed before it is destroyed.
- Destroying a joinable thread calls `std::terminate()`.
- `join()` blocks; `detach()` releases the thread to run independently.
- After `join()` or `detach()`, `t.joinable()` returns `false`.

---

### Q2. What is `std::jthread` and how does it differ from `std::thread`?

**Answer:**

`std::jthread` (C++20) is an improved thread type that:
1. **Joins automatically** on destruction (RAII-safe — no risk of `std::terminate`).
2. Supports **cooperative cancellation** via `std::stop_token`.

```cpp
#include <thread>
#include <stop_token>

std::jthread t([](std::stop_token stop) {
    while (!stop.stop_requested()) {
        do_work();
    }
    std::cout << "Thread cleanly stopped\n";
});

// Request cancellation:
t.request_stop();
// t's destructor joins automatically
```

Prefer `std::jthread` in new code. Use `std::thread` only when auto-join or stop tokens are not desired.

---

### Q3. What are the different mutex types and when do you use each?

**Answer:**

| Type | Header | Property |
|---|---|---|
| `std::mutex` | `<mutex>` | Basic non-recursive mutex |
| `std::recursive_mutex` | `<mutex>` | Same thread can lock multiple times |
| `std::timed_mutex` | `<mutex>` | Supports `try_lock_for` / `try_lock_until` |
| `std::recursive_timed_mutex` | `<mutex>` | Recursive + timed |
| `std::shared_mutex` | `<shared_mutex>` | Multiple readers or one writer |
| `std::shared_timed_mutex` | `<shared_mutex>` | Shared + timed |

```cpp
std::mutex mtx;
mtx.lock();
// critical section
mtx.unlock();

// With timed_mutex
std::timed_mutex tmtx;
if (tmtx.try_lock_for(std::chrono::milliseconds(100))) {
    // acquired
    tmtx.unlock();
} else {
    // timed out
}
```

**Rule:** Almost always use `std::mutex` with an RAII lock wrapper (`lock_guard`, `unique_lock`, or `scoped_lock`). Never call `lock()`/`unlock()` directly — it is not exception-safe.

---

### Q4. What is the difference between `lock_guard`, `unique_lock`, and `scoped_lock`?

**Answer:**

| Wrapper | Lock on construction | Unlock on destruction | Deferred lock | Move | Unlock/relock | Multiple mutexes |
|---|---|---|---|---|---|---|
| `lock_guard` | Yes | Yes | No | No | No | No |
| `unique_lock` | Yes (default) | Yes | Yes | Yes | Yes | No |
| `scoped_lock` | Yes (all at once) | Yes | No | No | No | Yes |

```cpp
std::mutex mtx;

// lock_guard: simplest, no overhead
{
    std::lock_guard<std::mutex> guard(mtx);
    // Critical section; mtx unlocked when guard goes out of scope
}

// unique_lock: flexible (needed for condition variables)
{
    std::unique_lock<std::mutex> lock(mtx);
    // ...
    lock.unlock();   // manual unlock
    do_non_critical();
    lock.lock();     // re-lock
}

// Deferred lock:
std::unique_lock<std::mutex> lock(mtx, std::defer_lock);
// ... not locked yet
lock.lock();

// scoped_lock: acquire multiple mutexes without deadlock (C++17)
std::mutex mtx1, mtx2;
std::scoped_lock<std::mutex, std::mutex> sl(mtx1, mtx2);
// Both acquired atomically (avoids ABBA deadlock)
```

---

### Q5. What is a deadlock and how do you prevent it?

**Answer:**

A deadlock occurs when two or more threads are each waiting for a lock held by the other:

```cpp
// Thread A: lock mtx1, then try mtx2
// Thread B: lock mtx2, then try mtx1
// → ABBA deadlock
```

**Prevention strategies:**

1. **Consistent lock ordering:** Always acquire multiple mutexes in the same order across all threads.

2. **`std::scoped_lock` / `std::lock`:** Acquire multiple mutexes atomically using a deadlock-avoidance algorithm:
   ```cpp
   std::lock(mtx1, mtx2);   // acquires both; deadlock-free
   std::lock_guard<std::mutex> g1(mtx1, std::adopt_lock);
   std::lock_guard<std::mutex> g2(mtx2, std::adopt_lock);

   // Or C++17:
   std::scoped_lock sl(mtx1, mtx2);
   ```

3. **Lock timeout:** Use `timed_mutex::try_lock_for` and back off on failure.

4. **Single lock per transaction:** Redesign to avoid holding multiple locks simultaneously.

5. **Lock-free data structures:** Replace mutexes with atomics where possible.

---

## Tier 2 — Intermediate

### Q6. How does `std::condition_variable` work and what is a spurious wake-up?

**Answer:**

A condition variable allows threads to wait until a condition becomes true, without busy-waiting:

```cpp
#include <mutex>
#include <condition_variable>
#include <queue>

std::mutex mtx;
std::condition_variable cv;
std::queue<int> buffer;
bool done = false;

// Producer
void producer() {
    for (int i = 0; i < 10; ++i) {
        std::unique_lock<std::mutex> lock(mtx);
        buffer.push(i);
        cv.notify_one();   // wake one waiting consumer
    }
    {
        std::unique_lock<std::mutex> lock(mtx);
        done = true;
    }
    cv.notify_all();
}

// Consumer
void consumer() {
    while (true) {
        std::unique_lock<std::mutex> lock(mtx);
        // ALWAYS use a predicate to guard against spurious wakes
        cv.wait(lock, []{ return !buffer.empty() || done; });
        if (buffer.empty() && done) break;
        int val = buffer.front();
        buffer.pop();
        lock.unlock();
        process(val);
    }
}
```

**Spurious wake-up:** A thread waiting on a condition variable may wake up without `notify` being called — this is permitted by the C++ standard and the underlying OS. **Always use a predicate** with `wait()`:

```cpp
cv.wait(lock, predicate);
// Equivalent to:
while (!predicate()) cv.wait(lock);
```

The predicate re-checks the condition after every wake-up, handling spurious wakes safely.

---

### Q7. What is the difference between `notify_one()` and `notify_all()`?

**Answer:**

- `notify_one()`: Wakes exactly one waiting thread (unspecified which). Use when only one thread can make progress (e.g., producer-consumer with identical consumers).
- `notify_all()`: Wakes all waiting threads. Use when multiple threads may be able to proceed (e.g., broadcast a state change like "shutdown").

```cpp
// notify_one: one consumer wakes and processes one item
cv.notify_one();

// notify_all: multiple consumers may compete for available items
// Or: broadcasting a termination flag
{
    std::lock_guard lock(mtx);
    shutdown = true;
}
cv.notify_all();  // all waiters should recheck and exit
```

Using `notify_all()` when `notify_one()` is sufficient wastes CPU (thundering herd), but is never wrong.

---

### Q8. What is thread-local storage (TLS) and when do you use it?

**Answer:**

`thread_local` variables have one instance per thread:

```cpp
thread_local int request_id = 0;

void handle_request(int id) {
    request_id = id;   // only affects THIS thread's copy
    // ... other calls on this thread see request_id = id
}

// Example: per-thread random number generator (avoids contention)
thread_local std::mt19937 rng(std::random_device{}());

int random_int(int lo, int hi) {
    std::uniform_int_distribution<int> dist(lo, hi);
    return dist(rng);  // no lock needed: rng is per-thread
}
```

TLS is useful for:
- Per-thread error codes / logging context.
- Per-thread caches (avoids mutex contention).
- Per-thread random number generators.

---

### Q9. What is the `std::shared_mutex` (reader-writer lock) pattern?

**Answer:**

`std::shared_mutex` allows multiple concurrent readers OR one exclusive writer:

```cpp
#include <shared_mutex>

class DataStore {
    std::unordered_map<int, std::string> data_;
    mutable std::shared_mutex mtx_;

public:
    // Read: multiple threads can hold shared lock simultaneously
    std::string read(int key) const {
        std::shared_lock<std::shared_mutex> lock(mtx_);  // shared (reader) lock
        auto it = data_.find(key);
        return it != data_.end() ? it->second : "";
    }

    // Write: exclusive access
    void write(int key, std::string value) {
        std::unique_lock<std::shared_mutex> lock(mtx_);  // exclusive (writer) lock
        data_[key] = std::move(value);
    }
};
```

Use `std::shared_lock` for read access and `std::unique_lock` (or `lock_guard`) for write access. The mutex ensures no readers while writing, and no writer while reading — but allows many simultaneous readers.

---

### Q10. What is `std::call_once` and when is it preferable to a flag + mutex?

**Answer:**

`std::call_once` guarantees a function is called exactly once, even across multiple threads:

```cpp
#include <mutex>

std::once_flag init_flag;
std::unique_ptr<ResourceManager> manager;

void ensure_initialised() {
    std::call_once(init_flag, []{
        manager = std::make_unique<ResourceManager>();
        manager->configure();
    });
}

// Multiple threads can call ensure_initialised() — only one runs the lambda
```

Compare to using `std::mutex` manually:

```cpp
// Manual version (more error-prone):
static std::mutex mtx;
static bool initialised = false;
{
    std::lock_guard lock(mtx);
    if (!initialised) {
        initialised = true;
        // ...
    }
}
```

`call_once` is simpler and avoids the double-checked locking pitfall (see Q12). For the Singleton pattern, a function-local `static` (C++11 guaranteed thread-safe) is even simpler than `call_once`.

---

### Q11. How do you implement a thread-safe Singleton in C++?

**Answer:**

The simplest correct approach uses a function-local static variable, which C++11 guarantees is initialised exactly once (thread-safe):

```cpp
class Singleton {
public:
    static Singleton& instance() {
        static Singleton inst;   // C++11: initialised exactly once, thread-safe
        return inst;
    }

    void do_something() { /* ... */ }

private:
    Singleton() = default;
    Singleton(const Singleton&) = delete;
    Singleton& operator=(const Singleton&) = delete;
};

// Usage:
Singleton::instance().do_something();
```

This is sometimes called the **Meyers Singleton**. The standard (§9.7) guarantees: "If control enters the declaration concurrently while the variable is being initialized, the concurrent execution shall wait for completion of the initialization."

---

## Tier 3 — Advanced

### Q12. Why is double-checked locking broken without atomics?

**Answer:**

The classic broken DCLP:

```cpp
// BROKEN — data race even with volatile
Singleton* Singleton::instance_ = nullptr;
std::mutex Singleton::mtx_;

Singleton* Singleton::get_instance() {
    if (instance_ == nullptr) {        // check 1 — unprotected!
        std::lock_guard lock(mtx_);
        if (instance_ == nullptr) {    // check 2
            instance_ = new Singleton; // publish pointer
        }
    }
    return instance_;
}
```

**Why it fails:** The CPU or compiler may reorder "store to instance_" before the Singleton constructor finishes. A concurrent thread on check 1 sees a non-null pointer and uses an unconstructed object.

**Fix with `std::atomic`:**

```cpp
std::atomic<Singleton*> instance_{nullptr};

Singleton* get_instance() {
    Singleton* p = instance_.load(std::memory_order_acquire);
    if (!p) {
        std::lock_guard lock(mtx_);
        p = instance_.load(std::memory_order_relaxed);
        if (!p) {
            p = new Singleton;
            instance_.store(p, std::memory_order_release);
        }
    }
    return p;
}
```

The `release` store ensures the constructor happens-before the pointer is published. The `acquire` load ensures that the reading thread sees all stores from before the `release`.

In practice, the function-local `static` (Q11) is simpler and equally correct.

---

### Q13. What is the POSIX thread detach model and how does it map to C++?

**Answer:**

In POSIX threads (`pthreads`), a thread is either **joinable** (resources freed on `pthread_join`) or **detached** (resources freed on thread exit). `pthread_detach` converts joinable to detached.

In C++:
- `std::thread::join()` → blocks until thread exits, frees resources.
- `std::thread::detach()` → marks thread detached; resources freed on exit.
- Moving a thread: `std::thread t2 = std::move(t1)` — ownership transferred, `t1` is no longer joinable.

```cpp
std::thread t(work);
t.detach();   // fire-and-forget
// t is no longer joinable; don't join it

std::thread t2(work);
t2.join();    // wait for completion
```

**When to detach:** Background threads (logging, metrics) that should run until the process exits. The thread must not access data from the calling scope after detach.

---

### Q14. How does `std::recursive_mutex` work and what is a common misuse?

**Answer:**

`std::recursive_mutex` allows the same thread to acquire the lock multiple times (incrementing an internal counter). Each `lock()` must be matched by an `unlock()`.

```cpp
std::recursive_mutex rmtx;

void outer() {
    std::lock_guard lock(rmtx);  // count = 1
    inner();                      // same thread: count = 2
}

void inner() {
    std::lock_guard lock(rmtx);  // count = 2 (would deadlock with regular mutex)
    // ...
    // lock released: count = 1
}
// outer lock released: count = 0
```

**Common misuse:** Using `recursive_mutex` to hide a design flaw. If you find yourself needing a recursive mutex, it often indicates that the locking invariants are unclear. Better solutions:
- Extract the locked logic into a private helper that assumes the lock is already held.
- Split data and synchronisation.

`recursive_mutex` is also slower than `mutex` (due to the ownership tracking overhead).

---

### Q15. What are the key differences between `std::condition_variable` and `std::condition_variable_any`?

**Answer:**

| | `condition_variable` | `condition_variable_any` |
|---|---|---|
| Lock type | Only `std::unique_lock<std::mutex>` | Any BasicLockable |
| Performance | Optimal (lock type known) | Slightly slower (type-erased) |
| Use with | `std::mutex` only | `shared_mutex`, custom locks, etc. |

```cpp
// condition_variable: only with unique_lock<mutex>
std::mutex mtx;
std::condition_variable cv;
std::unique_lock<std::mutex> lock(mtx);
cv.wait(lock, predicate);

// condition_variable_any: with any lock type
std::shared_mutex smtx;
std::condition_variable_any cva;
std::unique_lock<std::shared_mutex> ulock(smtx);
cva.wait(ulock, predicate);  // or even a shared_lock in C++20
```

`condition_variable_any` is also required for `std::jthread` stop-token integration.

---

### Q16. What is the ABA problem in lock-free structures and how does it relate to mutexes?

**Answer:**

The ABA problem occurs in lock-free algorithms using compare-and-swap (CAS): a value changes from A to B and back to A, so a CAS thinking it checks for "unchanged" succeeds incorrectly.

With mutexes, the ABA problem does not apply — the lock ensures exclusive access and no other thread modifies data during the critical section.

However, the ABA problem is relevant when migrating from mutex-based to lock-free designs (see `atomics_and_memory_model.md`). Tags, version counters, or hazard pointers are used to solve it in lock-free code.

---

## Summary Reference

| Primitive | Purpose |
|---|---|
| `std::thread` | Create OS thread; must join or detach |
| `std::jthread` | Auto-joining thread with stop token (C++20) |
| `std::mutex` | Basic mutual exclusion |
| `std::recursive_mutex` | Re-entrant mutual exclusion |
| `std::shared_mutex` | Multiple readers OR one writer |
| `std::lock_guard` | Scoped lock — simple, no overhead |
| `std::unique_lock` | Flexible scoped lock — deferred, moveable |
| `std::scoped_lock` | Lock multiple mutexes without deadlock |
| `std::condition_variable` | Wait/notify on a condition (mutex only) |
| `std::condition_variable_any` | Wait/notify with any lockable |
| `thread_local` | Per-thread storage |
| `std::call_once` | Execute once across threads |

**Golden rules:**
1. Always use RAII lock wrappers — never raw `lock()`/`unlock()`.
2. Always use a predicate with `condition_variable::wait()`.
3. Acquire multiple mutexes with `scoped_lock` to avoid ABBA deadlock.
4. Prefer `jthread` in C++20; it is harder to misuse.
5. A function-local `static` is the simplest correct Singleton.
