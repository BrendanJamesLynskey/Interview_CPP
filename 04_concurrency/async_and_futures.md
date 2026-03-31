# Async and Futures

## Overview

`std::async`, `std::future`, `std::promise`, and `std::packaged_task` provide a higher-level abstraction over raw threads. They separate "initiating work" from "waiting for the result" and propagate exceptions across thread boundaries. This file covers the semantics, pitfalls, and patterns that appear in advanced C++ interviews.

---

## Tier 1 — Fundamentals

### Q1. What is `std::future` and how do you use it?

**Answer:**

`std::future<T>` represents a value that will be available in the future, computed by another thread:

```cpp
#include <future>
#include <iostream>

int compute() {
    // Some long computation
    return 42;
}

int main() {
    // Launch computation asynchronously
    std::future<int> fut = std::async(std::launch::async, compute);

    // Do other work here...

    // Block until the result is ready, then retrieve it
    int result = fut.get();   // blocks if not ready
    std::cout << result << '\n';
}
```

Key operations:
- `fut.get()` — blocks until ready, returns the value (or re-throws a stored exception). Can only be called once.
- `fut.wait()` — blocks until ready, does not retrieve value.
- `fut.wait_for(duration)` — waits up to a duration; returns `ready`, `timeout`, or `deferred`.
- `fut.wait_until(time_point)` — same with absolute time.
- `fut.valid()` — returns false after `get()` or if moved-from.

---

### Q2. What are the launch policies for `std::async`?

**Answer:**

```cpp
// std::launch::async — runs in a new thread immediately
std::future<int> f1 = std::async(std::launch::async, work);

// std::launch::deferred — runs in the calling thread when .get() or .wait() is called
std::future<int> f2 = std::async(std::launch::deferred, work);

// Default (both policies ORed): implementation chooses
std::future<int> f3 = std::async(work);  // may run on a new thread or deferred
```

**The default policy (without specifying) is dangerous:**

```cpp
auto f = std::async(task);  // implementation may choose deferred

// If deferred, this loop never terminates — task only runs on .get()!
while (f.wait_for(std::chrono::milliseconds(100)) != std::future_status::ready)
    do_background_work();

f.get();
```

**Always specify `std::launch::async` when you want a separate thread.** The default policy makes `wait_for()` loops unreliable.

---

### Q3. What is `std::promise<T>` and how does it relate to `std::future<T>`?

**Answer:**

`std::promise<T>` is the write end of a future-promise pair. `std::future<T>` is the read end:

```cpp
#include <future>
#include <thread>

std::promise<int> prom;
std::future<int>  fut = prom.get_future();

// Computation in another thread
std::thread worker([p = std::move(prom)]() mutable {
    // Do work
    int result = compute();
    p.set_value(result);   // signals the future
});

// Main thread waits for the result
int val = fut.get();
worker.join();
```

The promise-future pair acts like a one-shot communication channel:
- **`promise::set_value(v)`** — stores `v`, marks the future as ready.
- **`promise::set_exception(e)`** — stores an exception pointer, marks future as ready.
- **`promise::set_value_at_thread_exit(v)`** — stores value when thread exits (useful for RAII-style notification).
- After `set_value`/`set_exception`, calling it again throws `std::future_error`.

---

### Q4. What is `std::packaged_task<T>` and when do you use it?

**Answer:**

`std::packaged_task<T(Args...)>` wraps a callable and provides a `future<T>` for its return value:

```cpp
#include <future>
#include <thread>

int add(int a, int b) { return a + b; }

std::packaged_task<int(int, int)> task(add);
std::future<int> fut = task.get_future();

// Execute task in a thread
std::thread t(std::move(task), 3, 4);
t.join();

std::cout << fut.get() << '\n';  // 7
```

`packaged_task` is useful when:
- You have an existing callable (function, lambda, functor) you want to run asynchronously and retrieve a result.
- You want to schedule tasks in a thread pool (post to a queue, run later).
- You need more control than `std::async` provides.

```cpp
// Thread pool pattern (simplified):
std::queue<std::packaged_task<int()>> task_queue;

void submit(std::packaged_task<int()> task) {
    task_queue.push(std::move(task));
}

void worker() {
    while (!task_queue.empty()) {
        auto task = std::move(task_queue.front());
        task_queue.pop();
        task();   // runs the task; future becomes ready
    }
}
```

---

## Tier 2 — Intermediate

### Q5. How are exceptions propagated across thread boundaries with futures?

**Answer:**

Exceptions thrown inside the async function or promise's thread are **captured** and re-thrown when `future::get()` is called:

```cpp
std::future<int> fut = std::async(std::launch::async, []{
    throw std::runtime_error("something went wrong");
    return 42;
});

try {
    int val = fut.get();   // re-throws the exception
} catch (const std::runtime_error& e) {
    std::cerr << "Caught: " << e.what() << '\n';
}
```

With `std::promise`:

```cpp
std::promise<int> prom;
auto fut = prom.get_future();

std::thread t([p = std::move(prom)]() mutable {
    try {
        p.set_value(risky_operation());
    } catch (...) {
        p.set_exception(std::current_exception());  // capture exception
    }
});
t.join();

try {
    int result = fut.get();  // re-throws if exception was stored
} catch (...) { /* handle */ }
```

This is one of the major advantages of futures over raw threads: exceptions cleanly propagate to the calling code.

---

### Q6. What is `std::shared_future` and when do you need it?

**Answer:**

`std::future<T>` is moveable but not copyable, and `get()` can only be called once. `std::shared_future<T>` is copyable and allows multiple threads to `get()` the same result:

```cpp
std::promise<int>        prom;
std::shared_future<int>  sf = prom.get_future().share();

// Multiple threads can all wait on the same result
std::vector<std::thread> threads;
for (int i = 0; i < 5; ++i) {
    threads.emplace_back([sf, i]{
        int val = sf.get();   // all five threads block here
        std::cout << "Thread " << i << " got: " << val << '\n';
    });
}

prom.set_value(42);

for (auto& t : threads) t.join();
// Output: five lines, each printing "got: 42"
```

**When to use `shared_future`:**
- Broadcasting a result to multiple consumers.
- Starting a group of threads that all wait for an initialisation signal.
- Implementing fan-out patterns where one computation feeds many downstream tasks.

---

### Q7. What happens when a promise is destroyed before `set_value` is called?

**Answer:**

When the promise is destroyed without calling `set_value` or `set_exception`, the associated future becomes ready with a `std::future_error` exception of kind `broken_promise`:

```cpp
std::future<int> fut;
{
    std::promise<int> prom;
    fut = prom.get_future();
    // prom destroyed here without set_value
}
// fut is now in a ready state with broken_promise exception

try {
    fut.get();  // throws std::future_error (broken_promise)
} catch (const std::future_error& e) {
    std::cerr << "Error: " << e.what() << '\n';
    // std::future_errc::broken_promise
}
```

This prevents callers from waiting forever when the producer fails or is destroyed prematurely. Always ensure promises are fulfilled — use RAII wrappers or `set_exception` in destructors when necessary.

---

### Q8. How do you implement a timeout on a future?

**Answer:**

```cpp
#include <future>
#include <chrono>

std::future<int> fut = std::async(std::launch::async, slow_operation);

// Wait up to 1 second
auto status = fut.wait_for(std::chrono::seconds(1));

switch (status) {
    case std::future_status::ready:
        std::cout << "Result: " << fut.get() << '\n';
        break;
    case std::future_status::timeout:
        std::cout << "Operation timed out\n";
        break;
    case std::future_status::deferred:
        std::cout << "Task was deferred (not yet started)\n";
        fut.get();  // force deferred task to run
        break;
}
```

**Important:** If you use the default launch policy (`std::async(task)` without a policy), `wait_for` may return `deferred` forever if the task was not scheduled on a new thread.

---

### Q9. How does `std::async` compare to `std::thread`?

**Answer:**

| | `std::thread` | `std::async` |
|---|---|---|
| Return value | Not provided | Via `std::future<T>` |
| Exception propagation | `std::terminate` if uncaught | Captured, re-thrown on `get()` |
| Thread management | Manual (join/detach) | Automatic (future destructor joins) |
| Launch flexibility | Always new thread | Async or deferred |
| Fine-grained control | Yes | Limited |
| Abstraction level | Low | High |

```cpp
// std::thread: must manually handle results
int result;
std::thread t([&result]{ result = compute(); });
t.join();
std::cout << result;

// std::async: result via future, exception-safe
auto fut = std::async(std::launch::async, compute);
std::cout << fut.get();
```

**Key distinction:** The destructor of `std::future` returned by `std::async(std::launch::async, ...)` **blocks until the thread finishes**. This means:

```cpp
{
    auto fut = std::async(std::launch::async, []{ long_task(); });
    // Block starts here if fut goes out of scope before get() is called
}  // <-- blocks here, not at the closing brace of main!
```

This can cause unexpected synchronisation points. Use `std::thread` when you need explicit control over when blocking occurs.

---

### Q10. What is the difference between `std::future::wait()` and `std::future::get()`?

**Answer:**

- `wait()` — blocks until the future is ready. Does not retrieve the value. Can be called multiple times.
- `get()` — blocks until ready, then moves or copies the value out. Can only be called **once** per `future<T>`. After `get()`, `valid()` returns `false`.

```cpp
std::future<int> f = std::async(std::launch::async, compute);

f.wait();          // safe: just waits, future still valid
f.wait();          // safe: can wait again
int v = f.get();   // retrieves value, future becomes invalid
// f.get();        // undefined behaviour: future is no longer valid
// f.wait();       // undefined behaviour: future is no longer valid

assert(!f.valid());
```

Use `wait()` when you want to synchronise without consuming the result (e.g., ensuring a side-effect has completed). Use `get()` to retrieve the value.

---

## Tier 3 — Advanced

### Q11. How do you implement a simple continuation pattern using `std::future`?

**Answer:**

The C++ standard does not provide `.then()` continuations on `std::future` (unlike `std::experimental::future` or `boost::future`). You can simulate them:

```cpp
#include <future>
#include <functional>

// Chain two tasks: run next_task(result) after first_future completes
template<typename T, typename F>
auto then(std::future<T>&& fut, F next_task) -> std::future<decltype(next_task(fut.get()))> {
    return std::async(std::launch::async,
        [f = std::move(fut), task = std::move(next_task)]() mutable {
            return task(f.get());  // blocks until f is ready, then calls task
        });
}

// Usage:
auto step1 = std::async(std::launch::async, []{ return 10; });
auto step2 = then(std::move(step1), [](int x){ return x * 2; });
auto step3 = then(std::move(step2), [](int x){ return x + 5; });

std::cout << step3.get() << '\n';   // (10 * 2) + 5 = 25
```

This chains computations without blocking the main thread. In production, consider `std::experimental::future` (Concurrency TS) or a library like Folly or HPX for richer continuation support.

---

### Q12. How do you implement a fire-and-forget async task safely?

**Answer:**

The problem: if you discard the `future` returned by `std::async`, its destructor blocks — defeating the purpose:

```cpp
// WRONG: blocks here when fut is destroyed
auto fut = std::async(std::launch::async, long_task);
// fut goes out of scope immediately — destructor blocks!
```

**Solutions:**

1. **Use `std::thread` + `detach()`** (most common for true fire-and-forget):
   ```cpp
   std::thread(long_task).detach();
   ```

2. **Store the future** in a container to control when it blocks:
   ```cpp
   std::vector<std::future<void>> pending;
   pending.push_back(std::async(std::launch::async, long_task));
   // Futures block in pending's destructor — controlled teardown
   ```

3. **Package the task so it cleans itself up:**
   ```cpp
   std::thread([fut = std::async(std::launch::async, long_task)]() mutable {
       fut.wait();
   }).detach();  // still not great — but the future lives until the helper thread ends
   ```

The cleanest architecture for truly independent background work is a thread pool with a task queue.

---

### Q13. What is `std::future_error` and what error codes can it carry?

**Answer:**

`std::future_error` inherits from `std::logic_error` and is thrown for misuse of futures and promises:

| Code | `std::future_errc` | When |
|---|---|---|
| `broken_promise` | Promise destroyed without `set_value`/`set_exception` |
| `future_already_retrieved` | `get_future()` called more than once on a promise |
| `promise_already_satisfied` | `set_value` or `set_exception` called more than once |
| `no_state` | Operation on `future`/`promise` with no associated state |

```cpp
std::promise<int> p;
auto f1 = p.get_future();
// auto f2 = p.get_future();  // throws future_error(future_already_retrieved)

p.set_value(1);
// p.set_value(2);  // throws future_error(promise_already_satisfied)

std::future<int> invalid;
// invalid.get();   // throws future_error(no_state)
```

---

### Q14. How can `std::promise` be used to signal multiple waiters via `shared_future`?

**Answer:**

```cpp
#include <future>
#include <thread>
#include <vector>

// Signal to start all threads simultaneously
std::promise<void>           ready_promise;
std::shared_future<void>     ready = ready_promise.get_future().share();

std::vector<std::thread> threads;
for (int i = 0; i < 5; ++i) {
    threads.emplace_back([ready, i]{
        ready.wait();   // all threads block here
        // All start at approximately the same time after set_value
        std::cout << "Thread " << i << " started\n";
    });
}

std::this_thread::sleep_for(std::chrono::milliseconds(100));
ready_promise.set_value();  // release all waiting threads

for (auto& t : threads) t.join();
```

This pattern is useful for benchmarks (all threads start simultaneously), coordination barriers, or signalling the end of initialisation.

---

### Q15. Compare `std::async` with `std::jthread` for task-based parallelism.

**Answer:**

| | `std::async` | `std::jthread` |
|---|---|---|
| Return value | `std::future<T>` | None (use shared state) |
| Exceptions | Propagated via `future::get()` | Must handle inside thread |
| Cancellation | Not supported | `std::stop_token` |
| Auto-join | Yes (future destructor) | Yes (jthread destructor) |
| Deferred execution | Yes (launch policy) | No |
| Thread count control | Implementation-defined | Explicit (one per jthread) |

**When to use `std::async`:** Task-based work with a return value, exception propagation, or when the number of threads should be managed by the runtime.

**When to use `std::jthread`:** Long-running background threads that need cooperative cancellation, or when you need explicit control over thread count and lifecycle.

```cpp
// std::async: compute and retrieve
auto result = std::async(std::launch::async, []{
    return expensive_computation();
}).get();

// std::jthread: background monitor with cancellation
std::jthread monitor([](std::stop_token stop){
    while (!stop.stop_requested()) {
        collect_metrics();
        std::this_thread::sleep_for(std::chrono::seconds(1));
    }
});
// monitor auto-joins when it goes out of scope
// Call monitor.request_stop() to signal cancellation
```

---

## Summary Reference

| Primitive | Role |
|---|---|
| `std::future<T>` | Read end: await a result, retrieve once |
| `std::promise<T>` | Write end: set a value or exception |
| `std::shared_future<T>` | Copyable future: multiple readers |
| `std::async(policy, f, args)` | Launch a task, get a future |
| `std::packaged_task<T(A...)>` | Wrap a callable, get a future |
| `std::launch::async` | Always use a new thread |
| `std::launch::deferred` | Run lazily in caller's thread |
| `future::get()` | Block and retrieve (once) |
| `future::wait_for(d)` | Timed wait, returns status enum |
| `promise::set_value(v)` | Signal the future |
| `promise::set_exception(e)` | Propagate an exception |

**Golden rules:**
1. Always specify `std::launch::async` if you need a new thread — the default is unreliable.
2. `future::get()` can only be called once; use `shared_future` for multiple consumers.
3. Exceptions propagate cleanly through `get()` — no need for global error variables.
4. The destructor of an `async`-returned `future` blocks — be deliberate about when that happens.
5. Destroyed promise without `set_value` causes `broken_promise` on the next `get()`.
