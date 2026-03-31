// Challenge 01: Thread-Safe Queue
//
// Implements a bounded + unbounded thread-safe queue with:
//   - Mutex + condition_variable for blocking pop/push
//   - try_pop (non-blocking), pop_for (timed)
//   - close() for graceful shutdown
//   - Multiple producer / multiple consumer stress test
//
// Compile: g++ -std=c++20 -Wall -Wextra -pthread -o challenge_01 challenge_01_thread_safe_queue.cpp
// Run:     ./challenge_01

#include <iostream>
#include <cassert>
#include <queue>
#include <mutex>
#include <condition_variable>
#include <optional>
#include <thread>
#include <vector>
#include <atomic>
#include <chrono>
#include <numeric>

// ============================================================
// ThreadSafeQueue<T> — unbounded, closed/open state for shutdown
// ============================================================

template<typename T>
class ThreadSafeQueue {
public:
    explicit ThreadSafeQueue() : closed_(false) {}

    // ---- Push ----

    // Push by copy; returns false if queue is closed
    bool push(const T& val) {
        std::lock_guard<std::mutex> lock(mtx_);
        if (closed_) return false;
        q_.push(val);
        cv_not_empty_.notify_one();
        return true;
    }

    // Push by move; returns false if queue is closed
    bool push(T&& val) {
        std::lock_guard<std::mutex> lock(mtx_);
        if (closed_) return false;
        q_.push(std::move(val));
        cv_not_empty_.notify_one();
        return true;
    }

    // ---- Pop ----

    // Blocking pop: waits indefinitely until an element is available or closed.
    // Returns false if the queue is closed and empty.
    bool pop(T& out) {
        std::unique_lock<std::mutex> lock(mtx_);
        cv_not_empty_.wait(lock, [this]{ return !q_.empty() || closed_; });
        if (q_.empty()) return false;   // closed with no items
        out = std::move(q_.front());
        q_.pop();
        return true;
    }

    // Non-blocking pop: returns nullopt if empty or closed
    std::optional<T> try_pop() {
        std::lock_guard<std::mutex> lock(mtx_);
        if (q_.empty()) return std::nullopt;
        T val = std::move(q_.front());
        q_.pop();
        return val;
    }

    // Timed pop: waits up to the given duration
    template<typename Rep, typename Period>
    std::optional<T> pop_for(const std::chrono::duration<Rep, Period>& timeout) {
        std::unique_lock<std::mutex> lock(mtx_);
        if (!cv_not_empty_.wait_for(lock, timeout,
                [this]{ return !q_.empty() || closed_; }))
            return std::nullopt;   // timed out
        if (q_.empty()) return std::nullopt;  // closed
        T val = std::move(q_.front());
        q_.pop();
        return val;
    }

    // ---- Capacity ----
    std::size_t size() const {
        std::lock_guard<std::mutex> lock(mtx_);
        return q_.size();
    }

    bool empty() const {
        std::lock_guard<std::mutex> lock(mtx_);
        return q_.empty();
    }

    // ---- Shutdown ----
    // After close(), push() returns false and blocked pop() calls return false
    // once the queue is drained.
    void close() {
        std::lock_guard<std::mutex> lock(mtx_);
        closed_ = true;
        cv_not_empty_.notify_all();
    }

    bool is_closed() const {
        std::lock_guard<std::mutex> lock(mtx_);
        return closed_;
    }

private:
    mutable std::mutex      mtx_;
    std::queue<T>           q_;
    std::condition_variable cv_not_empty_;
    bool                    closed_;
};

// ============================================================
// BoundedQueue<T> — blocks producers when full
// ============================================================

template<typename T>
class BoundedQueue {
public:
    explicit BoundedQueue(std::size_t capacity)
        : capacity_(capacity), closed_(false) {}

    // Blocking push: waits until space is available or queue is closed
    bool push(T val) {
        std::unique_lock<std::mutex> lock(mtx_);
        cv_not_full_.wait(lock, [this]{ return q_.size() < capacity_ || closed_; });
        if (closed_) return false;
        q_.push(std::move(val));
        cv_not_empty_.notify_one();
        return true;
    }

    // Blocking pop: waits until an element is available
    bool pop(T& out) {
        std::unique_lock<std::mutex> lock(mtx_);
        cv_not_empty_.wait(lock, [this]{ return !q_.empty() || closed_; });
        if (q_.empty()) return false;
        out = std::move(q_.front());
        q_.pop();
        cv_not_full_.notify_one();
        return true;
    }

    std::optional<T> try_pop() {
        std::lock_guard<std::mutex> lock(mtx_);
        if (q_.empty()) return std::nullopt;
        T val = std::move(q_.front());
        q_.pop();
        cv_not_full_.notify_one();
        return val;
    }

    void close() {
        std::lock_guard<std::mutex> lock(mtx_);
        closed_ = true;
        cv_not_empty_.notify_all();
        cv_not_full_.notify_all();
    }

    std::size_t size() const {
        std::lock_guard<std::mutex> lock(mtx_);
        return q_.size();
    }

private:
    mutable std::mutex      mtx_;
    std::queue<T>           q_;
    std::condition_variable cv_not_empty_;
    std::condition_variable cv_not_full_;
    std::size_t             capacity_;
    bool                    closed_;
};

// ============================================================
// Tests
// ============================================================

static void test_basic_operations() {
    std::cout << "[ThreadSafeQueue] basic operations\n";
    ThreadSafeQueue<int> q;

    assert(q.empty());
    q.push(1); q.push(2); q.push(3);
    assert(q.size() == 3);

    int v;
    q.pop(v); assert(v == 1);
    q.pop(v); assert(v == 2);

    auto opt = q.try_pop();
    assert(opt && *opt == 3);
    assert(q.empty());

    std::cout << "  PASS\n";
}

static void test_blocking_pop() {
    std::cout << "[ThreadSafeQueue] blocking pop with producer\n";
    ThreadSafeQueue<int> q;

    std::thread producer([&q]{
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
        q.push(42);
    });

    int val = 0;
    bool ok = q.pop(val);
    assert(ok && val == 42);
    producer.join();
    std::cout << "  PASS\n";
}

static void test_close_drains() {
    std::cout << "[ThreadSafeQueue] close() drains remaining items\n";
    ThreadSafeQueue<int> q;
    q.push(1); q.push(2);
    q.close();

    int v;
    assert(q.pop(v) && v == 1);
    assert(q.pop(v) && v == 2);
    assert(!q.pop(v));   // empty + closed → false
    std::cout << "  PASS\n";
}

static void test_timed_pop() {
    std::cout << "[ThreadSafeQueue] timed pop\n";
    ThreadSafeQueue<int> q;

    auto result = q.pop_for(std::chrono::milliseconds(50));
    assert(!result);  // timed out

    q.push(99);
    auto result2 = q.pop_for(std::chrono::milliseconds(100));
    assert(result2 && *result2 == 99);
    std::cout << "  PASS\n";
}

static void test_mpmc_stress() {
    std::cout << "[ThreadSafeQueue] multi-producer multi-consumer stress\n";
    ThreadSafeQueue<int> q;

    constexpr int N_PRODUCERS = 4;
    constexpr int N_CONSUMERS = 4;
    constexpr int ITEMS_PER_PRODUCER = 10000;
    constexpr int TOTAL = N_PRODUCERS * ITEMS_PER_PRODUCER;

    std::atomic<int>  consumed_total{0};
    std::atomic<long> consumed_sum{0};

    long expected_sum = 0;
    for (int i = 0; i < TOTAL; ++i) expected_sum += i;

    std::vector<std::thread> producers, consumers;

    for (int p = 0; p < N_PRODUCERS; ++p) {
        producers.emplace_back([&q, p]{
            for (int i = 0; i < ITEMS_PER_PRODUCER; ++i)
                q.push(p * ITEMS_PER_PRODUCER + i);
        });
    }

    for (int c = 0; c < N_CONSUMERS; ++c) {
        consumers.emplace_back([&q, &consumed_total, &consumed_sum]{
            int val;
            while (q.pop(val)) {
                consumed_sum.fetch_add(val, std::memory_order_relaxed);
                consumed_total.fetch_add(1, std::memory_order_relaxed);
            }
        });
    }

    for (auto& t : producers) t.join();
    q.close();
    for (auto& t : consumers) t.join();

    assert(consumed_total.load() == TOTAL);
    assert(consumed_sum.load() == expected_sum);
    std::cout << "  PASS (" << TOTAL << " items, sum=" << consumed_sum.load() << ")\n";
}

static void test_bounded_queue() {
    std::cout << "[BoundedQueue] bounded blocking\n";
    BoundedQueue<int> q(3);

    // Fill to capacity
    assert(q.push(1)); assert(q.push(2)); assert(q.push(3));

    // Push in another thread (will block until space)
    std::thread producer([&q]{
        q.push(4);  // blocks until consumer pops
    });

    std::this_thread::sleep_for(std::chrono::milliseconds(30));

    int v;
    q.pop(v); assert(v == 1);   // makes room for 4
    producer.join();
    assert(q.size() == 3);

    q.close();
    std::cout << "  PASS\n";
}

int main() {
    std::cout << "=== Thread-Safe Queue Tests ===\n\n";

    test_basic_operations();
    test_blocking_pop();
    test_close_drains();
    test_timed_pop();
    test_mpmc_stress();
    test_bounded_queue();

    std::cout << "\nAll tests passed.\n";
    return 0;
}
