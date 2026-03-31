// Challenge 03: Rule of Five — Resource-Managing Class with Logging
//
// Implement a Buffer class that:
//   - Owns a heap-allocated integer array
//   - Implements all five special members with console logging
//   - Demonstrates: copy (deep), move (steal), self-assignment safety
//   - Shows how returning by value triggers RVO/NRVO / move
//   - Includes a DynamicMatrix wrapper that reuses Buffer
//
// Compile: g++ -std=c++20 -Wall -Wextra -o challenge_03 challenge_03_rule_of_five.cpp
// Run:     ./challenge_03

#include <iostream>
#include <cassert>
#include <utility>
#include <algorithm>
#include <numeric>
#include <stdexcept>
#include <string_view>

// ============================================================
// Buffer — owns a heap int array
// ============================================================

class Buffer {
public:
    // ---- Constructors ----

    // Default: empty buffer
    Buffer() noexcept : data_(nullptr), size_(0) {
        log("default ctor", "size=0");
    }

    // Sized: allocates and zero-fills
    explicit Buffer(std::size_t n)
        : data_(n ? new int[n]() : nullptr), size_(n)
    {
        log("sized ctor", "size=" + std::to_string(n));
    }

    // Sized + fill value
    Buffer(std::size_t n, int fill_value)
        : data_(n ? new int[n] : nullptr), size_(n)
    {
        std::fill(data_, data_ + size_, fill_value);
        log("fill ctor", "size=" + std::to_string(n)
            + " fill=" + std::to_string(fill_value));
    }

    // From initializer list
    Buffer(std::initializer_list<int> il)
        : data_(il.size() ? new int[il.size()] : nullptr), size_(il.size())
    {
        std::copy(il.begin(), il.end(), data_);
        log("initializer_list ctor", "size=" + std::to_string(size_));
    }

    // ============================================================
    // RULE OF FIVE
    // ============================================================

    // 1. Copy constructor — DEEP copy
    Buffer(const Buffer& other)
        : data_(other.size_ ? new int[other.size_] : nullptr),
          size_(other.size_)
    {
        std::copy(other.data_, other.data_ + other.size_, data_);
        log("copy ctor", "size=" + std::to_string(size_));
    }

    // 2. Copy assignment — copy-and-swap (exception-safe, handles self-assignment)
    Buffer& operator=(const Buffer& other) {
        if (this != &other) {
            Buffer tmp(other);   // deep copy
            swap(tmp);           // exchange internals; tmp owns old data
        }
        log("copy assign", "size=" + std::to_string(size_));
        return *this;
        // tmp destructs here, freeing previous allocation
    }

    // 3. Move constructor — STEAL resources, leave other valid but empty
    Buffer(Buffer&& other) noexcept
        : data_(other.data_), size_(other.size_)
    {
        other.data_ = nullptr;   // critical: prevent double-free
        other.size_ = 0;
        log("move ctor", "size=" + std::to_string(size_));
    }

    // 4. Move assignment — swap with a temporary (handles self-move safely)
    //    After swap: the old resources are in `other`, which goes out of scope
    //    and its dtor cleans up.
    Buffer& operator=(Buffer&& other) noexcept {
        // Swapping is safe even for self-move (a = std::move(a))
        swap(other);
        log("move assign", "size=" + std::to_string(size_));
        return *this;
    }

    // 5. Destructor
    ~Buffer() {
        log("dtor", "size=" + std::to_string(size_));
        delete[] data_;
    }

    // ---- Accessors ----
    std::size_t size()     const noexcept { return size_; }
    bool        empty()    const noexcept { return size_ == 0; }
    int*        data()           noexcept { return data_; }
    const int*  data()     const noexcept { return data_; }

    int& operator[](std::size_t i)       { return data_[i]; }
    int  operator[](std::size_t i) const { return data_[i]; }

    int& at(std::size_t i) {
        if (i >= size_) throw std::out_of_range("Buffer::at");
        return data_[i];
    }

    // Iterators (for range-for and algorithms)
    int* begin() noexcept { return data_; }
    int* end()   noexcept { return data_ + size_; }
    const int* begin() const noexcept { return data_; }
    const int* end()   const noexcept { return data_ + size_; }

    // ---- Utilities ----
    void swap(Buffer& other) noexcept {
        std::swap(data_, other.data_);
        std::swap(size_, other.size_);
    }

    int sum()  const noexcept { return std::accumulate(begin(), end(), 0); }
    int max()  const noexcept { return *std::max_element(begin(), end()); }

    bool operator==(const Buffer& o) const noexcept {
        if (size_ != o.size_) return false;
        return std::equal(begin(), end(), o.begin());
    }

    void print(std::string_view label = "") const {
        if (!label.empty()) std::cout << label << ": ";
        std::cout << "[";
        for (std::size_t i = 0; i < size_; ++i) {
            if (i) std::cout << ", ";
            std::cout << data_[i];
        }
        std::cout << "]\n";
    }

private:
    void log(std::string_view op, std::string_view info) const {
        std::cout << "  Buffer::" << op << " (" << info << ")\n";
    }

    int*        data_;
    std::size_t size_;
};

// Non-member swap
void swap(Buffer& a, Buffer& b) noexcept { a.swap(b); }

// ============================================================
// DynamicMatrix — a 2D matrix built on top of Buffer
// Demonstrates that a class with no manually written special members
// (Rule of Zero) works correctly when its members follow Rule of Five.
// ============================================================

class DynamicMatrix {
public:
    DynamicMatrix(std::size_t rows, std::size_t cols, int fill = 0)
        : rows_(rows), cols_(cols), data_(rows * cols, fill) {}

    // No special members declared: compiler generates correct ones
    // because Buffer's special members are all correct.

    std::size_t rows() const noexcept { return rows_; }
    std::size_t cols() const noexcept { return cols_; }

    int& at(std::size_t r, std::size_t c) {
        return data_.at(r * cols_ + c);
    }
    int at(std::size_t r, std::size_t c) const {
        return data_[r * cols_ + c];
    }

    void fill_iota(int start = 0) {
        std::iota(data_.begin(), data_.end(), start);
    }

    void print() const {
        for (std::size_t r = 0; r < rows_; ++r) {
            std::cout << "  ";
            for (std::size_t c = 0; c < cols_; ++c) {
                std::cout << at(r, c);
                if (c + 1 < cols_) std::cout << ' ';
            }
            std::cout << '\n';
        }
    }

private:
    std::size_t rows_, cols_;
    Buffer      data_;
};

// ============================================================
// Helpers for demo
// ============================================================

// Returns by value — compiler may apply NRVO, but if it does not,
// a move is used (never a copy of a local with a move ctor available).
Buffer make_buffer(int n) {
    Buffer b(static_cast<std::size_t>(n));
    std::iota(b.begin(), b.end(), 1);     // fill 1, 2, 3, ...
    return b;                             // NRVO candidate
}

Buffer make_and_transform(int n) {
    Buffer a = make_buffer(n);
    for (auto& v : a) v *= 2;
    return a;
}

// ============================================================
// Tests
// ============================================================

static void separator(std::string_view title) {
    std::cout << "\n--- " << title << " ---\n";
}

static void test_construction() {
    separator("Construction");
    Buffer def;              assert(def.empty());
    Buffer sized(5);         assert(sized.size() == 5 && sized[0] == 0);
    Buffer filled(3, 7);     assert(filled[0] == 7 && filled[2] == 7);
    Buffer init_list{1,2,3}; assert(init_list.size() == 3 && init_list.sum() == 6);
    std::cout << "  PASS\n";
}

static void test_copy() {
    separator("Copy semantics");
    Buffer a{10, 20, 30};
    Buffer b = a;                  // copy ctor
    assert(b == a);
    b[0] = 99;
    assert(a[0] == 10);            // deep copy: a unchanged
    assert(b[0] == 99);

    Buffer c{1, 2};
    c = a;                         // copy assign
    assert(c == a);
    std::cout << "  PASS: deep copy verified\n";
}

static void test_self_copy_assign() {
    separator("Self-copy-assignment");
    Buffer a{1, 2, 3};
    a = a;                         // should not crash or corrupt
    assert(a[0] == 1 && a[2] == 3);
    std::cout << "  PASS: self-copy-assignment safe\n";
}

static void test_move() {
    separator("Move semantics");
    Buffer a{5, 10, 15};
    Buffer b = std::move(a);       // move ctor
    assert(b.size() == 3 && b.sum() == 30);
    assert(a.empty());             // a is valid but empty

    Buffer c{1};
    c = std::move(b);              // move assign
    assert(c.size() == 3 && c.sum() == 30);
    assert(b.empty());
    std::cout << "  PASS: move ctor and move assign\n";
}

static void test_self_move_assign() {
    separator("Self-move-assignment");
    Buffer a{1, 2, 3};
    a = std::move(a);              // implementation-defined but should not crash
    // After self-move swap, a still refers to its own data (swap is identity).
    // The standard says the object is in a valid but unspecified state after
    // self-move-assign. Our swap-based impl leaves it unchanged.
    std::cout << "  PASS: self-move-assignment did not crash\n";
}

static void test_return_by_value() {
    separator("Return by value (NRVO / move)");
    std::cout << "  Calling make_buffer(5):\n";
    Buffer b = make_buffer(5);     // NRVO may eliminate the move entirely
    assert(b.size() == 5 && b[0] == 1 && b[4] == 5);
    b.print("  make_buffer");

    std::cout << "  Calling make_and_transform(4):\n";
    Buffer t = make_and_transform(4);
    assert(t.size() == 4 && t[0] == 2 && t[3] == 8);
    t.print("  transformed");
    std::cout << "  PASS\n";
}

static void test_matrix_rule_of_zero() {
    separator("DynamicMatrix (Rule of Zero)");
    DynamicMatrix m(3, 3, 0);
    m.fill_iota(1);
    std::cout << "  3x3 iota matrix:\n";
    m.print();

    // Copy — works because Buffer's copy ctor is correct
    DynamicMatrix m2 = m;
    m2.at(0, 0) = 99;
    assert(m.at(0, 0) == 1);   // original unchanged
    assert(m2.at(0, 0) == 99);

    // Move
    DynamicMatrix m3 = std::move(m2);
    assert(m3.at(0, 0) == 99);
    std::cout << "  PASS: copy and move via Rule-of-Zero class\n";
}

static void test_algorithms() {
    separator("STL algorithm integration");
    Buffer a{4, 2, 7, 1, 9, 3};
    std::sort(a.begin(), a.end());
    assert(a[0] == 1 && a[5] == 9);
    assert(a.max() == 9);
    std::cout << "  Sorted: "; a.print();
    std::cout << "  PASS\n";
}

static void test_exception_safety() {
    separator("Exception safety");
    Buffer a{1, 2, 3};
    try {
        a.at(100);
    } catch (const std::out_of_range& e) {
        std::cout << "  Caught: " << e.what() << "\n";
    }
    // a is still valid
    assert(a.size() == 3);
    std::cout << "  PASS\n";
}

int main() {
    std::cout << "=== Rule of Five — Buffer Demo ===\n";
    std::cout << "(Diagnostic logs show which special member is called)\n";

    test_construction();
    test_copy();
    test_self_copy_assign();
    test_move();
    test_self_move_assign();
    test_return_by_value();
    test_matrix_rule_of_zero();
    test_algorithms();
    test_exception_safety();

    std::cout << "\nAll tests passed.\n";
    return 0;
}
