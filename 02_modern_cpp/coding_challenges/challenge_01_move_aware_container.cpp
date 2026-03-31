// Challenge 01: Move-Aware Container
//
// Implement Vec<T> — a dynamically-resizable array that:
//   - Uses exponential growth (capacity doubles)
//   - Supports move-only element types (e.g., unique_ptr)
//   - Implements Rule of Five correctly
//   - Prefers move over copy on reallocation when T is noexcept-moveable
//   - Provides push_back(const T&), push_back(T&&), emplace_back(Args&&...)
//   - Provides iterators, size, capacity, operator[]
//
// Compile: g++ -std=c++20 -Wall -Wextra -o challenge_01 challenge_01_move_aware_container.cpp
// Run:     ./challenge_01

#include <iostream>
#include <cassert>
#include <memory>
#include <utility>
#include <algorithm>
#include <string>
#include <type_traits>

// ============================================================
// Diagnostics helper
// ============================================================

struct Loud {
    int id;
    explicit Loud(int i) : id(i) { std::cout << "  Loud(" << id << ")\n"; }
    Loud(const Loud& o) : id(o.id) { std::cout << "  Loud(copy " << id << ")\n"; }
    Loud(Loud&& o) noexcept : id(o.id) { o.id = -1; std::cout << "  Loud(move " << id << ")\n"; }
    Loud& operator=(const Loud& o) { id = o.id; std::cout << "  Loud=copy " << id << "\n"; return *this; }
    Loud& operator=(Loud&& o) noexcept { id = o.id; o.id = -1; std::cout << "  Loud=move " << id << "\n"; return *this; }
    ~Loud() { if (id >= 0) std::cout << "  ~Loud(" << id << ")\n"; }
};

// ============================================================
// Vec<T> — move-aware dynamic array
// ============================================================

template<typename T>
class Vec {
public:
    using value_type      = T;
    using reference       = T&;
    using const_reference = const T&;
    using pointer         = T*;
    using size_type       = std::size_t;

    // ---- Iterators ----
    using iterator       = T*;
    using const_iterator = const T*;
    iterator begin() noexcept { return data_; }
    iterator end()   noexcept { return data_ + size_; }
    const_iterator begin() const noexcept { return data_; }
    const_iterator end()   const noexcept { return data_ + size_; }
    const_iterator cbegin() const noexcept { return data_; }
    const_iterator cend()   const noexcept { return data_ + size_; }

    // ---- Constructors ----

    Vec() noexcept : data_(nullptr), size_(0), capacity_(0) {}

    explicit Vec(size_type n) : Vec() {
        reserve(n);
        for (size_type i = 0; i < n; ++i) construct_at(data_ + i);
        size_ = n;
    }

    Vec(size_type n, const T& val) : Vec() {
        reserve(n);
        for (size_type i = 0; i < n; ++i) construct_at(data_ + i, val);
        size_ = n;
    }

    Vec(std::initializer_list<T> il) : Vec() {
        reserve(il.size());
        for (const auto& v : il) push_back(v);
    }

    // ---- Rule of Five ----

    // Copy constructor — deep copy
    Vec(const Vec& other) : Vec() {
        reserve(other.size_);
        for (const auto& v : other) push_back(v);
    }

    // Copy assignment — copy-and-swap
    Vec& operator=(const Vec& other) {
        Vec tmp(other);
        swap(tmp);
        return *this;
    }

    // Move constructor — steal resources
    Vec(Vec&& other) noexcept
        : data_(other.data_), size_(other.size_), capacity_(other.capacity_)
    {
        other.data_     = nullptr;
        other.size_     = 0;
        other.capacity_ = 0;
    }

    // Move assignment — swap
    Vec& operator=(Vec&& other) noexcept {
        swap(other);
        return *this;
    }

    // Destructor — destroy all elements, then free raw memory
    ~Vec() {
        clear();
        ::operator delete(data_);
    }

    // ---- Capacity ----
    size_type size()     const noexcept { return size_; }
    size_type capacity() const noexcept { return capacity_; }
    bool      empty()    const noexcept { return size_ == 0; }

    void reserve(size_type new_cap) {
        if (new_cap <= capacity_) return;
        // Allocate raw uninitialised storage
        T* new_data = static_cast<T*>(::operator new(new_cap * sizeof(T)));

        // Move elements if T's move ctor is noexcept; otherwise copy.
        // This mirrors std::vector's behaviour (strong exception guarantee).
        if constexpr (std::is_nothrow_move_constructible_v<T>) {
            for (size_type i = 0; i < size_; ++i) {
                construct_at(new_data + i, std::move(data_[i]));
                data_[i].~T();
            }
        } else {
            for (size_type i = 0; i < size_; ++i) {
                construct_at(new_data + i, data_[i]);  // copy: preserve original on throw
                data_[i].~T();
            }
        }

        ::operator delete(data_);
        data_     = new_data;
        capacity_ = new_cap;
    }

    // ---- Modifiers ----

    // push_back: copy
    void push_back(const T& val) {
        grow_if_needed();
        construct_at(data_ + size_, val);
        ++size_;
    }

    // push_back: move
    void push_back(T&& val) {
        grow_if_needed();
        construct_at(data_ + size_, std::move(val));
        ++size_;
    }

    // emplace_back: in-place construction
    template<typename... Args>
    T& emplace_back(Args&&... args) {
        grow_if_needed();
        construct_at(data_ + size_, std::forward<Args>(args)...);
        return data_[size_++];
    }

    void pop_back() {
        assert(size_ > 0);
        data_[--size_].~T();
    }

    void clear() noexcept {
        for (size_type i = 0; i < size_; ++i) data_[i].~T();
        size_ = 0;
    }

    // ---- Element access ----
    T&       operator[](size_type i)       noexcept { return data_[i]; }
    const T& operator[](size_type i) const noexcept { return data_[i]; }

    T&       front()       noexcept { return data_[0]; }
    const T& front() const noexcept { return data_[0]; }
    T&       back()        noexcept { return data_[size_ - 1]; }
    const T& back()  const noexcept { return data_[size_ - 1]; }

    // ---- Swap ----
    void swap(Vec& other) noexcept {
        std::swap(data_,     other.data_);
        std::swap(size_,     other.size_);
        std::swap(capacity_, other.capacity_);
    }

private:
    // Placement-new helper (replaces std::construct_at for C++17 compatibility)
    template<typename... Args>
    static void construct_at(T* p, Args&&... args) {
        ::new(static_cast<void*>(p)) T(std::forward<Args>(args)...);
    }

    void grow_if_needed() {
        if (size_ == capacity_)
            reserve(capacity_ == 0 ? 4 : capacity_ * 2);
    }

    T*        data_;
    size_type size_;
    size_type capacity_;
};

template<typename T>
void swap(Vec<T>& a, Vec<T>& b) noexcept { a.swap(b); }

// ============================================================
// Tests
// ============================================================

static void test_basic_push_back() {
    std::cout << "[Vec] basic push_back int\n";
    Vec<int> v;
    for (int i = 0; i < 10; ++i) v.push_back(i);
    assert(v.size() == 10);
    for (int i = 0; i < 10; ++i) assert(v[i] == i);
    std::cout << "  PASS\n";
}

static void test_copy() {
    std::cout << "[Vec] copy semantics\n";
    Vec<int> a = {1, 2, 3};
    Vec<int> b = a;              // copy
    b[0] = 99;
    assert(a[0] == 1);           // deep copy: a unchanged
    assert(b[0] == 99);
    std::cout << "  PASS\n";
}

static void test_move() {
    std::cout << "[Vec] move semantics\n";
    Vec<int> a = {10, 20, 30};
    Vec<int> b = std::move(a);   // move
    assert(a.empty());
    assert(b.size() == 3 && b[0] == 10);

    Vec<int> c;
    c = std::move(b);            // move assign
    assert(b.empty());
    assert(c.size() == 3);
    std::cout << "  PASS\n";
}

static void test_emplace_back() {
    std::cout << "[Vec] emplace_back\n";
    Vec<std::string> v;
    v.emplace_back(5, 'x');      // constructs "xxxxx" in place
    v.emplace_back("hello");
    assert(v.size() == 2);
    assert(v[0] == "xxxxx");
    assert(v[1] == "hello");
    std::cout << "  PASS\n";
}

static void test_move_only_type() {
    std::cout << "[Vec] move-only type (unique_ptr)\n";
    Vec<std::unique_ptr<int>> v;
    v.push_back(std::make_unique<int>(1));
    v.push_back(std::make_unique<int>(2));
    v.emplace_back(std::make_unique<int>(3));
    assert(v.size() == 3);
    assert(*v[0] == 1);
    assert(*v[2] == 3);
    std::cout << "  PASS\n";
}

static void test_reallocation_prefers_move() {
    std::cout << "[Vec] reallocation uses move for noexcept-move types\n";
    // Loud has noexcept move ctor, so reallocation should move not copy.
    Vec<Loud> v;
    v.reserve(1);
    std::cout << "  -- push_back #1:\n";
    v.emplace_back(1);
    std::cout << "  -- push_back #2 (triggers reallocation):\n";
    v.emplace_back(2);   // forces resize; should see "Loud(move 1)"
    assert(v.size() == 2);
    assert(v[0].id == 1 && v[1].id == 2);
    std::cout << "  PASS\n";
}

static void test_iterators() {
    std::cout << "[Vec] iterators and range-for\n";
    Vec<int> v = {5, 4, 3, 2, 1};
    std::sort(v.begin(), v.end());
    assert(v[0] == 1 && v[4] == 5);
    int sum = 0;
    for (int x : v) sum += x;
    assert(sum == 15);
    std::cout << "  PASS\n";
}

static void test_pop_back() {
    std::cout << "[Vec] pop_back\n";
    Vec<int> v = {1, 2, 3};
    v.pop_back();
    assert(v.size() == 2 && v.back() == 2);
    std::cout << "  PASS\n";
}

int main() {
    std::cout << "=== Move-Aware Container Tests ===\n\n";

    test_basic_push_back();
    test_copy();
    test_move();
    test_emplace_back();
    test_move_only_type();
    test_reallocation_prefers_move();
    test_iterators();
    test_pop_back();

    std::cout << "\nAll tests passed.\n";
    return 0;
}
