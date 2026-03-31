// Challenge 02: Reader-Writer Lock
//
// Part A — WriterPreferRWLock: custom RW lock built from condition variables
//   - Multiple concurrent readers
//   - Exclusive writer access
//   - Writer preference: once a writer is waiting, new readers block
//   - RAII ReadGuard and WriteGuard
//
// Part B — Demonstrates std::shared_mutex (standard library RW lock)
//
// Part C — Stress test and correctness verification
//
// Compile: g++ -std=c++20 -Wall -Wextra -pthread -o challenge_02 challenge_02_reader_writer_lock.cpp
// Run:     ./challenge_02

#include <iostream>
#include <cassert>
#include <mutex>
#include <shared_mutex>
#include <condition_variable>
#include <thread>
#include <vector>
#include <atomic>
#include <chrono>
#include <numeric>
#include <string>

// ============================================================
// Part A: WriterPreferRWLock — custom implementation
//
// State:
//   active_readers_  — number of threads currently holding read lock
//   active_writers_  — 0 or 1: number of threads currently holding write lock
//   waiting_writers_ — number of threads waiting to write
//
// Writer preference: new read_lock() calls block when waiting_writers_ > 0
// ============================================================

class WriterPreferRWLock {
public:
    WriterPreferRWLock() : active_readers_(0), active_writers_(0), waiting_writers_(0) {}

    // Non-copyable, non-moveable
    WriterPreferRWLock(const WriterPreferRWLock&)            = delete;
    WriterPreferRWLock& operator=(const WriterPreferRWLock&) = delete;

    // ---- Read lock ----
    void read_lock() {
        std::unique_lock<std::mutex> lock(mtx_);
        // Wait if there is an active writer OR waiting writers (writer preference)
        cv_read_.wait(lock, [this]{
            return active_writers_ == 0 && waiting_writers_ == 0;
        });
        ++active_readers_;
    }

    void read_unlock() {
        std::unique_lock<std::mutex> lock(mtx_);
        --active_readers_;
        if (active_readers_ == 0) {
            // Last reader leaves: wake a waiting writer if any
            cv_write_.notify_one();
        }
    }

    // ---- Write lock ----
    void write_lock() {
        std::unique_lock<std::mutex> lock(mtx_);
        ++waiting_writers_;
        // Wait until no readers and no active writers
        cv_write_.wait(lock, [this]{
            return active_readers_ == 0 && active_writers_ == 0;
        });
        --waiting_writers_;
        ++active_writers_;
    }

    void write_unlock() {
        std::unique_lock<std::mutex> lock(mtx_);
        --active_writers_;
        // Prefer waking writers first; if none, wake all readers
        if (waiting_writers_ > 0) {
            cv_write_.notify_one();
        } else {
            cv_read_.notify_all();
        }
    }

    // ---- RAII guards ----
    class ReadGuard {
    public:
        explicit ReadGuard(WriterPreferRWLock& rw) : rw_(rw) { rw_.read_lock(); }
        ~ReadGuard() { rw_.read_unlock(); }
        ReadGuard(const ReadGuard&) = delete;
        ReadGuard& operator=(const ReadGuard&) = delete;
    private:
        WriterPreferRWLock& rw_;
    };

    class WriteGuard {
    public:
        explicit WriteGuard(WriterPreferRWLock& rw) : rw_(rw) { rw_.write_lock(); }
        ~WriteGuard() { rw_.write_unlock(); }
        WriteGuard(const WriteGuard&) = delete;
        WriteGuard& operator=(const WriteGuard&) = delete;
    private:
        WriterPreferRWLock& rw_;
    };

    // ---- Diagnostics ----
    int active_readers()  const { std::lock_guard lock(mtx_); return active_readers_; }
    int active_writers()  const { std::lock_guard lock(mtx_); return active_writers_; }
    int waiting_writers() const { std::lock_guard lock(mtx_); return waiting_writers_; }

private:
    mutable std::mutex      mtx_;
    std::condition_variable cv_read_;
    std::condition_variable cv_write_;
    int active_readers_;
    int active_writers_;
    int waiting_writers_;
};

// ============================================================
// Part B: ProtectedData — a data structure guarded by an RW lock
// ============================================================

template<typename T>
class ProtectedData {
public:
    explicit ProtectedData(T initial = T{}) : data_(std::move(initial)) {}

    // Read — multiple threads may call concurrently
    T read() const {
        WriterPreferRWLock::ReadGuard guard(rwlock_);
        return data_;
    }

    // Write — exclusive access
    void write(T new_val) {
        WriterPreferRWLock::WriteGuard guard(rwlock_);
        data_ = std::move(new_val);
    }

    // Read-modify-write under write lock
    template<typename F>
    void update(F fn) {
        WriterPreferRWLock::WriteGuard guard(rwlock_);
        fn(data_);
    }

private:
    mutable WriterPreferRWLock rwlock_;
    T data_;
};

// ============================================================
// Part C: StdRWLock — same API using std::shared_mutex
// ============================================================

template<typename T>
class StdProtectedData {
public:
    explicit StdProtectedData(T initial = T{}) : data_(std::move(initial)) {}

    T read() const {
        std::shared_lock lock(mtx_);    // multiple readers
        return data_;
    }

    void write(T new_val) {
        std::unique_lock lock(mtx_);   // exclusive writer
        data_ = std::move(new_val);
    }

    template<typename F>
    void update(F fn) {
        std::unique_lock lock(mtx_);
        fn(data_);
    }

private:
    mutable std::shared_mutex mtx_;
    T data_;
};

// ============================================================
// Tests
// ============================================================

static void test_exclusive_writer() {
    std::cout << "[RWLock] exclusive writer\n";
    WriterPreferRWLock rw;

    rw.write_lock();
    assert(rw.active_writers() == 1);
    assert(rw.active_readers() == 0);
    rw.write_unlock();
    assert(rw.active_writers() == 0);
    std::cout << "  PASS\n";
}

static void test_concurrent_readers() {
    std::cout << "[RWLock] concurrent readers\n";
    WriterPreferRWLock rw;
    std::atomic<int> concurrent_peak{0};
    std::atomic<int> inside{0};

    constexpr int N = 8;
    std::vector<std::thread> threads;

    for (int i = 0; i < N; ++i) {
        threads.emplace_back([&]{
            rw.read_lock();
            int c = ++inside;
            if (c > concurrent_peak) concurrent_peak = c;
            std::this_thread::sleep_for(std::chrono::milliseconds(20));
            --inside;
            rw.read_unlock();
        });
    }

    for (auto& t : threads) t.join();
    assert(concurrent_peak > 1);  // verified multiple concurrent readers
    std::cout << "  PASS (peak concurrent readers: " << concurrent_peak << ")\n";
}

static void test_writer_blocks_readers() {
    std::cout << "[RWLock] writer holds lock, readers wait\n";
    WriterPreferRWLock rw;
    std::atomic<bool> reader_ran{false};

    rw.write_lock();

    std::thread reader([&]{
        rw.read_lock();
        reader_ran = true;
        rw.read_unlock();
    });

    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    assert(!reader_ran);   // reader should be blocked
    rw.write_unlock();

    reader.join();
    assert(reader_ran);    // reader ran after writer unlocked
    std::cout << "  PASS\n";
}

static void test_correctness_stress() {
    std::cout << "[RWLock] correctness stress test\n";

    ProtectedData<int> pd(0);

    constexpr int N_READERS  = 8;
    constexpr int N_WRITERS  = 2;
    constexpr int INCREMENTS = 5000;

    std::vector<std::thread> threads;

    // Writers: increment the counter
    for (int w = 0; w < N_WRITERS; ++w) {
        threads.emplace_back([&pd]{
            for (int i = 0; i < INCREMENTS; ++i) {
                pd.update([](int& v){ ++v; });
            }
        });
    }

    // Readers: read and verify the value is within expected bounds
    std::atomic<bool> error{false};
    for (int r = 0; r < N_READERS; ++r) {
        threads.emplace_back([&pd, &error]{
            for (int i = 0; i < 5000; ++i) {
                int v = pd.read();
                if (v < 0 || v > N_WRITERS * INCREMENTS) {
                    error = true;
                }
            }
        });
    }

    for (auto& t : threads) t.join();

    assert(!error);
    assert(pd.read() == N_WRITERS * INCREMENTS);
    std::cout << "  PASS (final value=" << pd.read() << ")\n";
}

static void test_std_shared_mutex() {
    std::cout << "[std::shared_mutex] correctness\n";

    StdProtectedData<std::string> sd("initial");
    assert(sd.read() == "initial");

    sd.write("updated");
    assert(sd.read() == "updated");

    sd.update([](std::string& s){ s += "!"; });
    assert(sd.read() == "updated!");

    // Concurrent stress
    StdProtectedData<int> counter(0);
    constexpr int N = 4;
    constexpr int OPS = 10000;

    std::vector<std::thread> ts;
    for (int i = 0; i < N; ++i)
        ts.emplace_back([&counter]{
            for (int j = 0; j < OPS; ++j)
                counter.update([](int& v){ ++v; });
        });

    // Readers
    for (int i = 0; i < N; ++i)
        ts.emplace_back([&counter]{
            for (int j = 0; j < OPS; ++j) {
                [[maybe_unused]] int v = counter.read();
            }
        });

    for (auto& t : ts) t.join();
    assert(counter.read() == N * OPS);
    std::cout << "  PASS\n";
}

static void test_writer_preference() {
    std::cout << "[RWLock] writer preference (waiting writer blocks new readers)\n";
    WriterPreferRWLock rw;

    // Reader holds the lock
    rw.read_lock();

    std::atomic<bool> writer_acquired{false};
    std::atomic<bool> second_reader_acquired{false};

    // Writer waits
    std::thread writer([&]{
        rw.write_lock();
        writer_acquired = true;
        std::this_thread::sleep_for(std::chrono::milliseconds(20));
        rw.write_unlock();
    });

    std::this_thread::sleep_for(std::chrono::milliseconds(20)); // let writer start waiting

    // New reader: should BLOCK because writer is waiting (writer preference)
    std::thread new_reader([&]{
        rw.read_lock();
        second_reader_acquired = true;
        rw.read_unlock();
    });

    std::this_thread::sleep_for(std::chrono::milliseconds(30));
    // Writer is waiting, so new reader should NOT have run yet
    assert(!writer_acquired);
    assert(!second_reader_acquired);

    rw.read_unlock();  // release the first read lock → writer can proceed

    writer.join();
    new_reader.join();
    assert(writer_acquired);
    assert(second_reader_acquired);

    std::cout << "  PASS\n";
}

int main() {
    std::cout << "=== Reader-Writer Lock Tests ===\n\n";

    test_exclusive_writer();
    test_concurrent_readers();
    test_writer_blocks_readers();
    test_writer_preference();
    test_correctness_stress();
    test_std_shared_mutex();

    std::cout << "\nAll tests passed.\n";
    return 0;
}
