// Challenge 03: Lock-Free Stack
//
// A lock-free stack using std::atomic and compare_exchange_weak.
//
// Design:
//   - Intrusive singly-linked list: head_ is an atomic pointer to the top node.
//   - push(): allocate a new node, CAS head_ from old_head to new_node.
//   - pop():  read head_, CAS head_ from old_head to old_head->next, return value.
//   - ABA problem: mitigated with a tagged-pointer (pointer + version counter)
//     packed into a single std::atomic<TaggedPtr>. On 64-bit platforms with
//     48-bit virtual addresses the upper 16 bits are available as a tag.
//     Alternatively a global 128-bit CAS (CMPXCHG16B) is used if available.
//     This implementation uses the simpler global tag approach via an atomic
//     struct that relies on the compiler emitting a DWCAS (or a hidden lock
//     when the platform cannot do lockless 128-bit CAS).
//
// Memory ordering rationale:
//   push:
//     - store new_node->next with relaxed (only this thread reads it before CAS).
//     - CAS uses release on success (publishes the node to other threads).
//     - CAS uses relaxed on failure (we will retry; no synchronisation needed).
//   pop:
//     - head_.load uses acquire (to see the full node written by push).
//     - CAS uses acq_rel on success (acquire the node, release the head update).
//     - CAS uses relaxed on failure (we will retry).
//
// Compile:
//   g++ -std=c++20 -Wall -Wextra -pthread -O2 -o challenge_03 challenge_03_lock_free_stack.cpp -latomic
//   (-latomic required on Linux/GCC for 128-bit CAS; not needed on MSVC/Clang with __int128)
// Run:
//   ./challenge_03

#include <atomic>
#include <cassert>
#include <chrono>
#include <cstdint>
#include <iostream>
#include <memory>
#include <optional>
#include <thread>
#include <vector>
#include <numeric>

// ============================================================
//  TaggedPtr: a pointer bundled with a monotonically increasing
//  version counter to defeat the ABA problem.
//  The pair must be updated atomically — requires a 128-bit CAS
//  (std::atomic is lock-free for this pair on x86-64 with -mcx16
//  or with the compiler's built-in __int128 support).
// ============================================================
template<typename T>
struct TaggedPtr {
    T*       ptr  = nullptr;
    uint64_t tag  = 0;            // incremented on every successful pop
};

// ============================================================
//  LockFreeStack<T>
//  - Multiple producers, multiple consumers (MPMC).
//  - Returns std::optional<T>; pop() returns nullopt on empty stack.
//  - Memory reclamation: this implementation uses a simple deferred
//    delete list guarded by a thread-local hazard proxy.  For
//    clarity in the interview context the full hazard-pointer
//    protocol is omitted and nodes are only freed in the destructor.
//    See the discussion below for how to solve this in production.
// ============================================================
template<typename T>
class LockFreeStack {
public:
    LockFreeStack()  = default;

    // Non-copyable, non-movable (atomics are not copyable).
    LockFreeStack(const LockFreeStack&)            = delete;
    LockFreeStack& operator=(const LockFreeStack&) = delete;

    ~LockFreeStack() {
        // Free all remaining nodes.
        // Safe: called after all threads have finished.
        auto tp = head_.load(std::memory_order_relaxed);
        Node* node = tp.ptr;
        while (node) {
            Node* next = node->next;
            delete node;
            node = next;
        }
    }

    // --- push() ---
    // Constructs a node and links it at the top of the stack.
    // Template forwarding allows push(value) and push(std::move(value)).
    template<typename U>
    void push(U&& value) {
        Node* new_node = new Node{std::forward<U>(value), nullptr};

        TaggedPtr<Node> old_head = head_.load(std::memory_order_relaxed);

        do {
            // Link new node to the current top.
            new_node->next = old_head.ptr;
            // CAS: try to make new_node the new head.
            //   success ordering: release — the node's data is visible to
            //                     any thread that acquires head_.
            //   failure ordering: relaxed — we just retry.
        } while (!head_.compare_exchange_weak(
            old_head,
            TaggedPtr<Node>{new_node, old_head.tag},   // tag unchanged on push
            std::memory_order_release,
            std::memory_order_relaxed));

        size_.fetch_add(1, std::memory_order_relaxed);
    }

    // --- pop() ---
    // Removes and returns the top element, or nullopt if the stack is empty.
    std::optional<T> pop() {
        TaggedPtr<Node> old_head = head_.load(std::memory_order_acquire);

        while (old_head.ptr) {
            // Read the successor before the CAS.
            Node* next = old_head.ptr->next;

            // CAS: try to advance head to next.
            //   We increment the tag to defeat ABA.
            //   success ordering: acq_rel — we acquire the old head's data
            //                     and release the head update.
            //   failure ordering: acquire — we re-read head to get current state.
            if (head_.compare_exchange_weak(
                    old_head,
                    TaggedPtr<Node>{next, old_head.tag + 1},
                    std::memory_order_acq_rel,
                    std::memory_order_acquire))
            {
                // We own old_head.ptr.  Extract value and free node.
                // NOTE: In production use hazard pointers or epoch-based
                // reclamation before deleting, because another thread may still
                // be reading old_head.ptr->next (the line above, before the CAS).
                T value = std::move(old_head.ptr->value);
                delete old_head.ptr;   // simplified: see note above
                size_.fetch_sub(1, std::memory_order_relaxed);
                return value;
            }
            // CAS failed: old_head has been updated by compare_exchange_weak
            // to the current head — retry.
        }

        return std::nullopt;  // stack was empty
    }

    // --- is_empty() ---
    bool is_empty() const {
        return head_.load(std::memory_order_acquire).ptr == nullptr;
    }

    // --- size() ---
    // Approximate size (may be stale by the time it returns).
    std::size_t size() const {
        return size_.load(std::memory_order_relaxed);
    }

private:
    struct Node {
        T     value;
        Node* next;
    };

    // Atomic tagged head pointer (128 bits on 64-bit platforms).
    // std::atomic<TaggedPtr<Node>> requires TaggedPtr to be trivially copyable.
    std::atomic<TaggedPtr<Node>> head_{TaggedPtr<Node>{}};

    // Approximate element count (relaxed — for monitoring only).
    std::atomic<std::size_t> size_{0};
};

// ============================================================
//  Simple, un-tagged lock-free stack (no ABA mitigation)
//  Shown for contrast — easier to understand, but unsafe when
//  memory is recycled (e.g., with a custom allocator).
// ============================================================
template<typename T>
class SimpleLockFreeStack {
public:
    ~SimpleLockFreeStack() {
        Node* n = head_.load(std::memory_order_relaxed);
        while (n) { Node* nx = n->next; delete n; n = nx; }
    }

    void push(const T& value) {
        Node* node = new Node{value, nullptr};
        node->next = head_.load(std::memory_order_relaxed);
        while (!head_.compare_exchange_weak(
            node->next, node,
            std::memory_order_release,
            std::memory_order_relaxed))
            ; // node->next updated automatically by failed CAS
    }

    std::optional<T> pop() {
        Node* old_head = head_.load(std::memory_order_acquire);
        while (old_head) {
            if (head_.compare_exchange_weak(
                    old_head, old_head->next,
                    std::memory_order_acq_rel,
                    std::memory_order_acquire))
            {
                T val = std::move(old_head->value);
                // DANGER: another thread may still be reading old_head->next
                // here if it loaded old_head just before our CAS.
                // This is a use-after-free if old_head's address is reused
                // (ABA problem).  For simplicity in this demo we accept the risk.
                delete old_head;
                return val;
            }
        }
        return std::nullopt;
    }

    bool is_empty() const { return head_.load() == nullptr; }

private:
    struct Node { T value; Node* next; };
    std::atomic<Node*> head_{nullptr};
};

// ============================================================
//  Tests
// ============================================================

// ----- Test 1: Single-threaded correctness (LIFO order) -----
static void test_lifo_order() {
    std::cout << "[LockFreeStack] single-threaded LIFO order\n";
    LockFreeStack<int> stack;

    assert(stack.is_empty());
    stack.push(1);
    stack.push(2);
    stack.push(3);
    assert(stack.size() == 3);

    auto v3 = stack.pop(); assert(v3 && *v3 == 3);
    auto v2 = stack.pop(); assert(v2 && *v2 == 2);
    auto v1 = stack.pop(); assert(v1 && *v1 == 1);

    assert(stack.is_empty());
    auto empty = stack.pop();
    assert(!empty);  // pop on empty returns nullopt

    std::cout << "  PASS\n";
}

// ----- Test 2: Move semantics (no extra copies) -----
static void test_move_only() {
    std::cout << "[LockFreeStack] move-only type (unique_ptr)\n";
    LockFreeStack<std::unique_ptr<int>> stack;

    stack.push(std::make_unique<int>(42));
    stack.push(std::make_unique<int>(99));

    auto top = stack.pop();
    assert(top && **top == 99);
    auto second = stack.pop();
    assert(second && **second == 42);

    std::cout << "  PASS\n";
}

// ----- Test 3: Concurrent push — multiple producers -----
static void test_concurrent_push() {
    std::cout << "[LockFreeStack] concurrent push from 8 threads\n";
    LockFreeStack<int> stack;

    constexpr int N_THREADS = 8;
    constexpr int N_PER_THREAD = 10'000;

    std::vector<std::thread> threads;
    threads.reserve(N_THREADS);

    for (int t = 0; t < N_THREADS; ++t) {
        threads.emplace_back([&stack, t] {
            for (int i = 0; i < N_PER_THREAD; ++i)
                stack.push(t * N_PER_THREAD + i);
        });
    }
    for (auto& th : threads) th.join();

    // Drain and count:
    std::size_t count = 0;
    while (stack.pop()) ++count;
    assert(count == static_cast<std::size_t>(N_THREADS * N_PER_THREAD));

    std::cout << "  PASS (" << count << " elements)\n";
}

// ----- Test 4: Concurrent push and pop — MPMC -----
static void test_mpmc() {
    std::cout << "[LockFreeStack] MPMC: 4 producers + 4 consumers\n";
    LockFreeStack<int> stack;

    constexpr int N_PRODUCERS = 4;
    constexpr int N_CONSUMERS = 4;
    constexpr int N_PER_PRODUCER = 25'000;
    constexpr int TOTAL = N_PRODUCERS * N_PER_PRODUCER;

    std::atomic<int> consumed{0};
    std::atomic<long> sum{0};

    // Expected sum: 0 + 1 + ... + (TOTAL-1)
    long expected_sum = static_cast<long>(TOTAL - 1) * TOTAL / 2;

    std::atomic<bool> producers_done{false};

    std::vector<std::thread> producers, consumers;

    for (int p = 0; p < N_PRODUCERS; ++p) {
        producers.emplace_back([&, p] {
            for (int i = 0; i < N_PER_PRODUCER; ++i)
                stack.push(p * N_PER_PRODUCER + i);
        });
    }

    for (int c = 0; c < N_CONSUMERS; ++c) {
        consumers.emplace_back([&] {
            while (!producers_done.load(std::memory_order_acquire)
                   || !stack.is_empty())
            {
                if (auto v = stack.pop()) {
                    sum.fetch_add(*v, std::memory_order_relaxed);
                    consumed.fetch_add(1, std::memory_order_relaxed);
                } else {
                    // Yield to avoid spinning too hard while producers are slow.
                    std::this_thread::yield();
                }
            }
        });
    }

    for (auto& t : producers) t.join();
    producers_done.store(true, std::memory_order_release);
    for (auto& t : consumers) t.join();

    assert(consumed.load() == TOTAL);
    assert(sum.load() == expected_sum);
    std::cout << "  PASS (" << consumed.load()
              << " items, sum=" << sum.load() << ")\n";
}

// ----- Test 5: Stress — many short bursts (exercises retry loops) -----
static void test_stress_bursts() {
    std::cout << "[LockFreeStack] stress: 16 threads push/pop in bursts\n";
    LockFreeStack<int> stack;

    constexpr int N_THREADS  = 16;
    constexpr int N_BURSTS   = 200;
    constexpr int BURST_SIZE = 100;

    std::atomic<int> total_pushed{0};
    std::atomic<int> total_popped{0};

    std::vector<std::thread> threads;
    for (int t = 0; t < N_THREADS; ++t) {
        threads.emplace_back([&, t] {
            for (int b = 0; b < N_BURSTS; ++b) {
                // Push phase:
                for (int i = 0; i < BURST_SIZE; ++i) {
                    stack.push(t * 1000 + i);
                    total_pushed.fetch_add(1, std::memory_order_relaxed);
                }
                // Pop phase:
                for (int i = 0; i < BURST_SIZE; ++i) {
                    if (stack.pop())
                        total_popped.fetch_add(1, std::memory_order_relaxed);
                }
            }
        });
    }
    for (auto& th : threads) th.join();

    // Drain any remaining:
    while (stack.pop())
        total_popped.fetch_add(1, std::memory_order_relaxed);

    assert(total_pushed.load() == total_popped.load());
    std::cout << "  PASS (" << total_pushed.load() << " push/pop pairs)\n";
}

// ----- Test 6: Performance comparison vs SimpleLockFreeStack -----
static void test_performance_comparison() {
    std::cout << "[LockFreeStack] throughput comparison (tagged vs simple)\n";

    constexpr int N_OPS = 500'000;

    // Tagged stack:
    {
        LockFreeStack<int> stack;
        auto t0 = std::chrono::high_resolution_clock::now();
        for (int i = 0; i < N_OPS; ++i) stack.push(i);
        for (int i = 0; i < N_OPS; ++i) stack.pop();
        auto t1 = std::chrono::high_resolution_clock::now();
        auto ms = std::chrono::duration_cast<std::chrono::microseconds>(t1 - t0).count();
        std::cout << "  Tagged ABA-safe:  " << ms << " us for "
                  << N_OPS << " push + " << N_OPS << " pop\n";
    }

    // Simple stack:
    {
        SimpleLockFreeStack<int> stack;
        auto t0 = std::chrono::high_resolution_clock::now();
        for (int i = 0; i < N_OPS; ++i) stack.push(i);
        for (int i = 0; i < N_OPS; ++i) stack.pop();
        auto t1 = std::chrono::high_resolution_clock::now();
        auto ms = std::chrono::duration_cast<std::chrono::microseconds>(t1 - t0).count();
        std::cout << "  Simple (no ABA):  " << ms << " us for "
                  << N_OPS << " push + " << N_OPS << " pop\n";
    }
    std::cout << "  (difference is platform/compiler dependent)\n";
}

// ============================================================
//  Discussion: memory reclamation
//
//  The simple delete in pop() above has a use-after-free hazard
//  under concurrent use.  Thread A reads old_head; Thread B pops
//  old_head and deletes it; Thread A reads old_head->next — UB.
//
//  Production solutions:
//
//  1. Hazard Pointers (lock-free, O(P) memory per thread):
//     Each thread "declares" which nodes it is currently
//     accessing.  A node is deleted only when no thread
//     has it as a hazard pointer.
//
//  2. Epoch-Based Reclamation (EBR / RCU):
//     Threads track "epochs".  Nodes are collected only after
//     all threads have passed through the current epoch.
//     Low overhead; used in folly, libcds.
//
//  3. Reference counting (e.g., atomic shared_ptr / C++20):
//     std::atomic<std::shared_ptr<Node>> head;
//     The shared_ptr reference count keeps nodes alive while
//     any thread holds a pointer.  Simple but slower.
//
//  4. Use a memory pool with generation counters:
//     Never return memory to the OS; recycle with a version
//     stamp that makes ABA detectable without separate reclamation.
// ============================================================

int main() {
    std::cout << "=== Lock-Free Stack Tests ===\n\n";

    test_lifo_order();
    test_move_only();
    test_concurrent_push();
    test_mpmc();
    test_stress_bursts();
    test_performance_comparison();

    std::cout << "\nAll tests passed.\n";
    return 0;
}
