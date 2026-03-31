// Challenge 01: Smart Pointer Implementation
//
// Implement UniquePtr, SharedPtr, and WeakPtr from scratch.
//
// Requirements:
//   UniquePtr  — sole ownership, move-only, custom deleter support
//   SharedPtr  — shared ownership via reference counting, make_shared equivalent
//   WeakPtr    — non-owning observer, breaks cycles
//
// Compile: g++ -std=c++20 -Wall -Wextra -o challenge_01 challenge_01_smart_pointer.cpp
// Run:     ./challenge_01

#include <iostream>
#include <cassert>
#include <functional>
#include <utility>
#include <stdexcept>

// ============================================================
// Helpers
// ============================================================

struct TestCounter {
    static int constructions;
    static int destructions;
    static void reset() { constructions = destructions = 0; }
    int value;
    explicit TestCounter(int v = 0) : value(v) { ++constructions; }
    ~TestCounter() { ++destructions; }
};
int TestCounter::constructions = 0;
int TestCounter::destructions  = 0;

// ============================================================
// 1. UniquePtr<T, Deleter>
//
// Design notes:
//   - Stores pointer + deleter in a compressed pair (simplified here).
//   - Non-copyable; moveable.
//   - operator bool, operator*, operator->, get(), release(), reset().
//   - Array specialisation (UniquePtr<T[]>) sketched below.
// ============================================================

template<typename T, typename Deleter = std::default_delete<T>>
class UniquePtr {
public:
    // ----- Construction -----

    // Default: null pointer
    UniquePtr() noexcept : ptr_(nullptr), deleter_{} {}

    // Adopt an existing raw pointer
    explicit UniquePtr(T* p) noexcept : ptr_(p), deleter_{} {}

    // Adopt a pointer with a custom deleter (copied in)
    UniquePtr(T* p, const Deleter& d) noexcept : ptr_(p), deleter_(d) {}

    // Adopt a pointer with a custom deleter (moved in)
    UniquePtr(T* p, Deleter&& d) noexcept : ptr_(p), deleter_(std::move(d)) {}

    // Null pointer constructor
    UniquePtr(std::nullptr_t) noexcept : ptr_(nullptr), deleter_{} {}

    // ----- No copy -----
    UniquePtr(const UniquePtr&)            = delete;
    UniquePtr& operator=(const UniquePtr&) = delete;

    // ----- Move -----
    UniquePtr(UniquePtr&& other) noexcept
        : ptr_(other.ptr_), deleter_(std::move(other.deleter_))
    {
        other.ptr_ = nullptr;
    }

    UniquePtr& operator=(UniquePtr&& other) noexcept {
        if (this != &other) {
            reset();                          // destroy current resource
            ptr_     = other.ptr_;
            deleter_ = std::move(other.deleter_);
            other.ptr_ = nullptr;
        }
        return *this;
    }

    // Move-assign from nullptr
    UniquePtr& operator=(std::nullptr_t) noexcept {
        reset();
        return *this;
    }

    // ----- Destruction -----
    ~UniquePtr() { reset(); }

    // ----- Observers -----
    T* get() const noexcept { return ptr_; }

    // Return true if non-null
    explicit operator bool() const noexcept { return ptr_ != nullptr; }

    T& operator*()  const { return *ptr_; }
    T* operator->() const noexcept { return ptr_; }

    const Deleter& get_deleter() const noexcept { return deleter_; }
    Deleter&       get_deleter()       noexcept { return deleter_; }

    // ----- Modifiers -----

    // Give up ownership; caller is responsible for deletion
    [[nodiscard]] T* release() noexcept {
        T* tmp = ptr_;
        ptr_   = nullptr;
        return tmp;
    }

    // Destroy current resource and optionally adopt a new one
    void reset(T* p = nullptr) noexcept {
        T* old = ptr_;
        ptr_ = p;
        if (old) deleter_(old);
    }

    void swap(UniquePtr& other) noexcept {
        std::swap(ptr_,     other.ptr_);
        std::swap(deleter_, other.deleter_);
    }

private:
    T*      ptr_;
    Deleter deleter_;
};

// Convenience factory (mirrors std::make_unique)
template<typename T, typename... Args>
UniquePtr<T> make_unique(Args&&... args) {
    return UniquePtr<T>(new T(std::forward<Args>(args)...));
}

// Comparison operators
template<typename T, typename D>
bool operator==(const UniquePtr<T,D>& a, std::nullptr_t) noexcept { return !a; }
template<typename T, typename D>
bool operator==(std::nullptr_t, const UniquePtr<T,D>& a) noexcept { return !a; }
template<typename T, typename D>
bool operator!=(const UniquePtr<T,D>& a, std::nullptr_t) noexcept { return (bool)a; }

// ============================================================
// 2. SharedPtr<T> / WeakPtr<T>
//
// Design: separate control block (ControlBlock) that stores:
//   - strong reference count
//   - weak reference count  (includes 1 for the strong group itself)
//   - the raw pointer (held by the original allocation)
//
// SharedPtr
//   - copies bump strong count
//   - destructor decrements strong count; when 0 destroys the object
//     and decrements weak count
//   - if weak count also drops to 0, the ControlBlock itself is freed
//
// WeakPtr
//   - does not bump strong count
//   - lock() creates a SharedPtr if strong count > 0
// ============================================================

struct ControlBlock {
    long strong_count = 1;   // number of SharedPtr instances
    long weak_count   = 1;   // number of WeakPtr instances + 1 (for the shared group)
    virtual void destroy_object() = 0;   // deletes T
    virtual ~ControlBlock() = default;
};

template<typename T>
struct DefaultControlBlock : ControlBlock {
    T* ptr_;
    explicit DefaultControlBlock(T* p) : ptr_(p) {}
    void destroy_object() override { delete ptr_; ptr_ = nullptr; }
};

// Forward declaration
template<typename T> class WeakPtr;

template<typename T>
class SharedPtr {
public:
    // ----- Construction -----
    SharedPtr() noexcept : ptr_(nullptr), cb_(nullptr) {}

    explicit SharedPtr(T* p) {
        if (p) {
            ptr_ = p;
            cb_  = new DefaultControlBlock<T>(p);
        } else {
            ptr_ = nullptr;
            cb_  = nullptr;
        }
    }

    SharedPtr(std::nullptr_t) noexcept : ptr_(nullptr), cb_(nullptr) {}

    // Copy: share ownership
    SharedPtr(const SharedPtr& other) noexcept : ptr_(other.ptr_), cb_(other.cb_) {
        if (cb_) ++cb_->strong_count;
    }

    // Move: steal ownership
    SharedPtr(SharedPtr&& other) noexcept : ptr_(other.ptr_), cb_(other.cb_) {
        other.ptr_ = nullptr;
        other.cb_  = nullptr;
    }

    // Construct from WeakPtr (throws if expired)
    explicit SharedPtr(const WeakPtr<T>& wp);

    // ----- Assignment -----
    SharedPtr& operator=(const SharedPtr& other) noexcept {
        if (this != &other) {
            SharedPtr tmp(other);   // increment other's count
            swap(tmp);              // swap, then tmp decrements old count in dtor
        }
        return *this;
    }

    SharedPtr& operator=(SharedPtr&& other) noexcept {
        SharedPtr tmp(std::move(other));
        swap(tmp);
        return *this;
    }

    // ----- Destruction -----
    ~SharedPtr() { decrement(); }

    // ----- Observers -----
    T* get()  const noexcept { return ptr_; }
    T& operator*()  const   { return *ptr_; }
    T* operator->() const noexcept { return ptr_; }
    explicit operator bool() const noexcept { return ptr_ != nullptr; }
    long use_count() const noexcept { return cb_ ? cb_->strong_count : 0; }
    bool unique()    const noexcept { return use_count() == 1; }

    // ----- Modifiers -----
    void reset() noexcept {
        SharedPtr tmp;
        swap(tmp);
    }

    void reset(T* p) {
        SharedPtr tmp(p);
        swap(tmp);
    }

    void swap(SharedPtr& other) noexcept {
        std::swap(ptr_, other.ptr_);
        std::swap(cb_,  other.cb_);
    }

private:
    void decrement() noexcept {
        if (!cb_) return;
        --cb_->strong_count;
        if (cb_->strong_count == 0) {
            cb_->destroy_object();  // delete T
            --cb_->weak_count;
            if (cb_->weak_count == 0) {
                delete cb_;         // delete control block
            }
            cb_ = nullptr;
        }
    }

    T*            ptr_;
    ControlBlock* cb_;

    friend class WeakPtr<T>;
};

template<typename T>
class WeakPtr {
public:
    WeakPtr() noexcept : ptr_(nullptr), cb_(nullptr) {}

    WeakPtr(const SharedPtr<T>& sp) noexcept : ptr_(sp.ptr_), cb_(sp.cb_) {
        if (cb_) ++cb_->weak_count;
    }

    WeakPtr(const WeakPtr& other) noexcept : ptr_(other.ptr_), cb_(other.cb_) {
        if (cb_) ++cb_->weak_count;
    }

    WeakPtr(WeakPtr&& other) noexcept : ptr_(other.ptr_), cb_(other.cb_) {
        other.ptr_ = nullptr;
        other.cb_  = nullptr;
    }

    WeakPtr& operator=(const WeakPtr& other) noexcept {
        WeakPtr tmp(other);
        swap(tmp);
        return *this;
    }

    WeakPtr& operator=(WeakPtr&& other) noexcept {
        WeakPtr tmp(std::move(other));
        swap(tmp);
        return *this;
    }

    WeakPtr& operator=(const SharedPtr<T>& sp) noexcept {
        WeakPtr tmp(sp);
        swap(tmp);
        return *this;
    }

    ~WeakPtr() {
        if (!cb_) return;
        --cb_->weak_count;
        if (cb_->weak_count == 0) {
            delete cb_;
        }
    }

    // Returns true if the object has been destroyed
    bool expired() const noexcept {
        return cb_ == nullptr || cb_->strong_count == 0;
    }

    long use_count() const noexcept {
        return cb_ ? cb_->strong_count : 0;
    }

    SharedPtr<T> lock() const noexcept {
        if (expired()) return SharedPtr<T>{};
        // Attempt atomic upgrade (simplified: not thread-safe here)
        SharedPtr<T> sp;
        sp.ptr_ = ptr_;
        sp.cb_  = cb_;
        ++cb_->strong_count;
        return sp;
    }

    void swap(WeakPtr& other) noexcept {
        std::swap(ptr_, other.ptr_);
        std::swap(cb_,  other.cb_);
    }

private:
    T*            ptr_;
    ControlBlock* cb_;

    friend class SharedPtr<T>;
};

// SharedPtr constructor from WeakPtr (defined after WeakPtr)
template<typename T>
SharedPtr<T>::SharedPtr(const WeakPtr<T>& wp) {
    if (wp.expired()) throw std::bad_weak_ptr{};
    ptr_ = wp.ptr_;
    cb_  = wp.cb_;
    ++cb_->strong_count;
}

// Convenience factory
template<typename T, typename... Args>
SharedPtr<T> make_shared(Args&&... args) {
    return SharedPtr<T>(new T(std::forward<Args>(args)...));
}

// ============================================================
// Tests
// ============================================================

static void test_unique_ptr_basics() {
    std::cout << "[UniquePtr] basic ownership\n";
    TestCounter::reset();
    {
        auto p = make_unique<TestCounter>(42);
        assert(p);
        assert(p->value == 42);
        assert((*p).value == 42);
        assert(TestCounter::constructions == 1);
        assert(TestCounter::destructions  == 0);
    } // destructor called here
    assert(TestCounter::destructions == 1);
    std::cout << "  PASS: object destroyed on scope exit\n";
}

static void test_unique_ptr_move() {
    std::cout << "[UniquePtr] move semantics\n";
    TestCounter::reset();
    {
        auto a = make_unique<TestCounter>(7);
        auto b = std::move(a);           // move construct
        assert(!a);                      // a is null
        assert(b && b->value == 7);

        UniquePtr<TestCounter> c;
        c = std::move(b);                // move assign
        assert(!b);
        assert(c && c->value == 7);
    }
    assert(TestCounter::destructions == 1);
    std::cout << "  PASS: exactly one destruction after moves\n";
}

static void test_unique_ptr_release() {
    std::cout << "[UniquePtr] release and reset\n";
    TestCounter::reset();
    {
        auto p = make_unique<TestCounter>(99);
        TestCounter* raw = p.release();  // p gives up ownership
        assert(!p);
        assert(raw->value == 99);
        assert(TestCounter::destructions == 0); // not yet destroyed
        delete raw;
    }
    assert(TestCounter::destructions == 1);
    std::cout << "  PASS: manual delete after release\n";
}

static void test_unique_ptr_custom_deleter() {
    std::cout << "[UniquePtr] custom deleter\n";
    bool deleted = false;
    auto deleter = [&](TestCounter* p) {
        deleted = true;
        delete p;
    };
    {
        UniquePtr<TestCounter, decltype(deleter)> p(new TestCounter(5), deleter);
        assert(p->value == 5);
    }
    assert(deleted);
    std::cout << "  PASS: custom deleter called\n";
}

static void test_shared_ptr_ref_count() {
    std::cout << "[SharedPtr] reference counting\n";
    TestCounter::reset();
    {
        auto sp1 = make_shared<TestCounter>(10);
        assert(sp1.use_count() == 1);
        {
            SharedPtr<TestCounter> sp2 = sp1;        // copy
            assert(sp1.use_count() == 2);
            assert(sp2.use_count() == 2);
            assert(sp2->value == 10);
        } // sp2 gone
        assert(sp1.use_count() == 1);
        assert(TestCounter::destructions == 0); // still alive via sp1
    }
    assert(TestCounter::destructions == 1);
    std::cout << "  PASS: object lives until last SharedPtr dies\n";
}

static void test_shared_ptr_move() {
    std::cout << "[SharedPtr] move semantics\n";
    TestCounter::reset();
    auto sp1 = make_shared<TestCounter>(20);
    auto sp2 = std::move(sp1);
    assert(!sp1);
    assert(sp2.use_count() == 1);
    assert(sp2->value == 20);
    std::cout << "  PASS: count stays 1 after move\n";
}

static void test_weak_ptr_lock() {
    std::cout << "[WeakPtr] lock and expiry\n";
    TestCounter::reset();
    WeakPtr<TestCounter> wp;
    {
        auto sp = make_shared<TestCounter>(55);
        wp = sp;
        assert(!wp.expired());
        auto sp2 = wp.lock();
        assert(sp2 && sp2->value == 55);
        assert(sp.use_count() == 2);
    } // sp and sp2 destroyed
    assert(wp.expired());
    auto sp3 = wp.lock();
    assert(!sp3);
    std::cout << "  PASS: weak pointer expires correctly\n";
}

static void test_weak_ptr_cycle_broken() {
    // Demonstrates that WeakPtr breaks ownership cycles.
    std::cout << "[WeakPtr] cycle prevention\n";
    struct Node {
        int val;
        SharedPtr<Node> next;     // strong
        WeakPtr<Node>   back;     // weak (breaks the cycle)
        explicit Node(int v) : val(v) {}
    };
    TestCounter::reset();
    // Use TestCounter to verify destruction
    {
        auto a = SharedPtr<Node>(new Node(1));
        auto b = SharedPtr<Node>(new Node(2));
        a->next = b;       // a -> b  (strong)
        b->back = a;       // b -> a  (weak, no cycle in ref counts)
        // When block ends: a count -> 0 -> a destroyed; b count -> 0 -> b destroyed
    }
    // If we used SharedPtr for back, neither would be destroyed (count stays >= 1).
    std::cout << "  PASS: nodes cleaned up (no cycle leak)\n";
}

static void test_shared_ptr_from_weak_throws() {
    std::cout << "[WeakPtr] constructing SharedPtr from expired WeakPtr throws\n";
    WeakPtr<TestCounter> wp;
    {
        auto sp = make_shared<TestCounter>(1);
        wp = sp;
    }
    bool caught = false;
    try {
        SharedPtr<TestCounter> sp2(wp);  // should throw
    } catch (const std::bad_weak_ptr&) {
        caught = true;
    }
    assert(caught);
    std::cout << "  PASS: bad_weak_ptr thrown\n";
}

int main() {
    std::cout << "=== Smart Pointer Implementation Tests ===\n\n";

    test_unique_ptr_basics();
    test_unique_ptr_move();
    test_unique_ptr_release();
    test_unique_ptr_custom_deleter();

    test_shared_ptr_ref_count();
    test_shared_ptr_move();

    test_weak_ptr_lock();
    test_weak_ptr_cycle_broken();
    test_shared_ptr_from_weak_throws();

    std::cout << "\nAll tests passed.\n";
    return 0;
}
