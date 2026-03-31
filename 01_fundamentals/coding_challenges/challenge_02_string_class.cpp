// Challenge 02: String Class — Rule of Five + Iterator + Operator Overloading
//
// Implement a heap-managed String class that demonstrates:
//   - Rule of Five (copy ctor, copy =, move ctor, move =, destructor)
//   - operator+  (concatenation), operator== / !=, operator<< (output)
//   - operator[] (bounds-checked and unchecked variants)
//   - Forward iterator (range-for support)
//   - c_str(), size(), empty(), substr()
//
// Compile: g++ -std=c++20 -Wall -Wextra -o challenge_02 challenge_02_string_class.cpp
// Run:     ./challenge_02

#include <iostream>
#include <cassert>
#include <cstring>
#include <stdexcept>
#include <utility>
#include <algorithm>

// ============================================================
// String class
// ============================================================

class String {
public:
    // ---- Types ----
    using size_type       = std::size_t;
    static constexpr size_type npos = static_cast<size_type>(-1);

    // ----  Iterator  ----
    // A minimal random-access iterator over the character buffer.
    class iterator {
    public:
        using value_type        = char;
        using reference         = char&;
        using pointer           = char*;
        using difference_type   = std::ptrdiff_t;
        using iterator_category = std::random_access_iterator_tag;

        iterator() noexcept : ptr_(nullptr) {}
        explicit iterator(char* p) noexcept : ptr_(p) {}

        reference  operator*()  const noexcept { return *ptr_; }
        pointer    operator->() const noexcept { return ptr_; }
        iterator&  operator++()    noexcept { ++ptr_; return *this; }
        iterator   operator++(int) noexcept { iterator t(*this); ++ptr_; return t; }
        iterator&  operator--()    noexcept { --ptr_; return *this; }
        iterator   operator--(int) noexcept { iterator t(*this); --ptr_; return t; }
        iterator   operator+(difference_type n) const noexcept { return iterator(ptr_ + n); }
        iterator   operator-(difference_type n) const noexcept { return iterator(ptr_ - n); }
        difference_type operator-(const iterator& o) const noexcept { return ptr_ - o.ptr_; }
        reference  operator[](difference_type n) const noexcept { return ptr_[n]; }

        bool operator==(const iterator& o) const noexcept { return ptr_ == o.ptr_; }
        bool operator!=(const iterator& o) const noexcept { return ptr_ != o.ptr_; }
        bool operator< (const iterator& o) const noexcept { return ptr_ <  o.ptr_; }
        bool operator<=(const iterator& o) const noexcept { return ptr_ <= o.ptr_; }
        bool operator> (const iterator& o) const noexcept { return ptr_ >  o.ptr_; }
        bool operator>=(const iterator& o) const noexcept { return ptr_ >= o.ptr_; }

    private:
        char* ptr_;
    };

    class const_iterator {
    public:
        using value_type        = char;
        using reference         = const char&;
        using pointer           = const char*;
        using difference_type   = std::ptrdiff_t;
        using iterator_category = std::random_access_iterator_tag;

        const_iterator() noexcept : ptr_(nullptr) {}
        explicit const_iterator(const char* p) noexcept : ptr_(p) {}
        // Allow implicit conversion from iterator
        const_iterator(const iterator& it) noexcept : ptr_(&*it) {}

        reference        operator*()  const noexcept { return *ptr_; }
        pointer          operator->() const noexcept { return ptr_; }
        const_iterator&  operator++()    noexcept { ++ptr_; return *this; }
        const_iterator   operator++(int) noexcept { const_iterator t(*this); ++ptr_; return t; }
        const_iterator&  operator--()    noexcept { --ptr_; return *this; }
        const_iterator   operator--(int) noexcept { const_iterator t(*this); --ptr_; return t; }

        bool operator==(const const_iterator& o) const noexcept { return ptr_ == o.ptr_; }
        bool operator!=(const const_iterator& o) const noexcept { return ptr_ != o.ptr_; }
        bool operator< (const const_iterator& o) const noexcept { return ptr_ <  o.ptr_; }

    private:
        const char* ptr_;
    };

    // ---- Constructors ----

    // Default: empty string
    String() : data_(new char[1]{'\0'}), size_(0), capacity_(0) {}

    // From C-string literal
    /* implicit */ String(const char* s) {
        if (!s) s = "";
        size_     = std::strlen(s);
        capacity_ = size_;
        data_     = new char[capacity_ + 1];
        std::memcpy(data_, s, size_ + 1);   // include null terminator
    }

    // From character repeated n times
    String(size_type n, char c) : size_(n), capacity_(n) {
        data_ = new char[n + 1];
        std::memset(data_, c, n);
        data_[n] = '\0';
    }

    // ---- Rule of Five ----

    // 1. Copy constructor — deep copy
    String(const String& other) : size_(other.size_), capacity_(other.size_) {
        data_ = new char[capacity_ + 1];
        std::memcpy(data_, other.data_, size_ + 1);
        std::cout << "  [String] copy ctor (\"" << data_ << "\")\n";
    }

    // 2. Copy assignment — copy-and-swap idiom
    String& operator=(const String& other) {
        if (this != &other) {
            String tmp(other);   // copy
            swap(tmp);           // swap internals; tmp holds old data, dtor cleans it
        }
        std::cout << "  [String] copy assign\n";
        return *this;
    }

    // 3. Move constructor — steal resources
    String(String&& other) noexcept
        : data_(other.data_), size_(other.size_), capacity_(other.capacity_)
    {
        // Leave other in a valid-but-empty state
        other.data_     = new char[1]{'\0'};
        other.size_     = 0;
        other.capacity_ = 0;
        std::cout << "  [String] move ctor\n";
    }

    // 4. Move assignment
    String& operator=(String&& other) noexcept {
        if (this != &other) {
            swap(other);    // steal other's resources
            // other now holds our old buffer; its dtor will free it
        }
        std::cout << "  [String] move assign\n";
        return *this;
    }

    // 5. Destructor
    ~String() {
        delete[] data_;
    }

    // ---- Element access ----

    // Unchecked
    char&       operator[](size_type i)       noexcept { return data_[i]; }
    const char& operator[](size_type i) const noexcept { return data_[i]; }

    // Bounds-checked
    char& at(size_type i) {
        if (i >= size_) throw std::out_of_range("String::at: index out of range");
        return data_[i];
    }
    const char& at(size_type i) const {
        if (i >= size_) throw std::out_of_range("String::at: index out of range");
        return data_[i];
    }

    char&       front()       noexcept { return data_[0]; }
    const char& front() const noexcept { return data_[0]; }
    char&       back()        noexcept { return data_[size_ - 1]; }
    const char& back()  const noexcept { return data_[size_ - 1]; }

    // ---- Iterators ----
    iterator begin()  noexcept { return iterator(data_); }
    iterator end()    noexcept { return iterator(data_ + size_); }
    const_iterator begin()  const noexcept { return const_iterator(data_); }
    const_iterator end()    const noexcept { return const_iterator(data_ + size_); }
    const_iterator cbegin() const noexcept { return begin(); }
    const_iterator cend()   const noexcept { return end(); }

    // ---- Capacity ----
    size_type size()     const noexcept { return size_; }
    size_type length()   const noexcept { return size_; }
    size_type capacity() const noexcept { return capacity_; }
    bool      empty()    const noexcept { return size_ == 0; }

    void reserve(size_type new_cap) {
        if (new_cap <= capacity_) return;
        char* buf = new char[new_cap + 1];
        std::memcpy(buf, data_, size_ + 1);
        delete[] data_;
        data_     = buf;
        capacity_ = new_cap;
    }

    // ---- Modifiers ----

    void push_back(char c) {
        if (size_ >= capacity_) {
            reserve(capacity_ == 0 ? 8 : capacity_ * 2);
        }
        data_[size_++] = c;
        data_[size_]   = '\0';
    }

    void pop_back() noexcept {
        if (size_ > 0) data_[--size_] = '\0';
    }

    String& append(const String& other) {
        reserve(size_ + other.size_);
        std::memcpy(data_ + size_, other.data_, other.size_ + 1);
        size_ += other.size_;
        return *this;
    }

    String& append(const char* s) {
        return append(String(s));
    }

    void clear() noexcept {
        size_    = 0;
        data_[0] = '\0';
    }

    // ---- String operations ----

    const char* c_str() const noexcept { return data_; }
    const char* data()  const noexcept { return data_; }

    // Lexicographic compare (like strcmp)
    int compare(const String& other) const noexcept {
        return std::strcmp(data_, other.data_);
    }

    String substr(size_type pos = 0, size_type len = npos) const {
        if (pos > size_) throw std::out_of_range("String::substr: pos out of range");
        size_type actual_len = std::min(len, size_ - pos);
        String result(actual_len, '\0');
        std::memcpy(result.data_, data_ + pos, actual_len);
        result.data_[actual_len] = '\0';
        result.size_             = actual_len;
        return result;
    }

    size_type find(char c, size_type pos = 0) const noexcept {
        for (size_type i = pos; i < size_; ++i)
            if (data_[i] == c) return i;
        return npos;
    }

    size_type find(const char* s, size_type pos = 0) const noexcept {
        if (!s || !*s) return pos <= size_ ? pos : npos;
        size_type slen = std::strlen(s);
        if (slen > size_) return npos;
        for (size_type i = pos; i + slen <= size_; ++i) {
            if (std::memcmp(data_ + i, s, slen) == 0) return i;
        }
        return npos;
    }

    // ---- Swap ----
    void swap(String& other) noexcept {
        std::swap(data_,     other.data_);
        std::swap(size_,     other.size_);
        std::swap(capacity_, other.capacity_);
    }

private:
    char*     data_;
    size_type size_;
    size_type capacity_;
};

// ============================================================
// Non-member operators
// ============================================================

// operator+ : concatenation — uses reserve to avoid extra allocations
String operator+(const String& a, const String& b) {
    String result;
    result.reserve(a.size() + b.size());
    result.append(a);
    result.append(b);
    return result;
}

String operator+(String&& a, const String& b) {
    a.append(b);
    return std::move(a);
}

String operator+(const String& a, const char* b) {
    return a + String(b);
}

String operator+(const char* a, const String& b) {
    return String(a) + b;
}

// Comparison operators
bool operator==(const String& a, const String& b) noexcept {
    return a.compare(b) == 0;
}
bool operator!=(const String& a, const String& b) noexcept {
    return !(a == b);
}
bool operator<(const String& a, const String& b) noexcept {
    return a.compare(b) < 0;
}
bool operator<=(const String& a, const String& b) noexcept {
    return !(b < a);
}
bool operator>(const String& a, const String& b) noexcept {
    return b < a;
}
bool operator>=(const String& a, const String& b) noexcept {
    return !(a < b);
}

// Stream output
std::ostream& operator<<(std::ostream& os, const String& s) {
    return os << s.c_str();
}

// ============================================================
// Tests
// ============================================================

static void test_construction() {
    std::cout << "\n[Construction]\n";
    String a;               assert(a.empty() && a.size() == 0);
    String b("hello");      assert(b.size() == 5 && b[0] == 'h');
    String c(3, 'x');       assert(c.size() == 3 && c == "xxx");
    std::cout << "  PASS: default, C-string, fill constructors\n";
}

static void test_copy_semantics() {
    std::cout << "\n[Copy semantics]\n";
    String a("alpha");
    String b = a;                    // copy ctor
    assert(b == "alpha");
    b[0] = 'A';                      // modifying copy does not change original
    assert(a == "alpha");
    assert(b == "Alpha");

    String c("beta");
    c = a;                           // copy assignment
    assert(c == "alpha");
    std::cout << "  PASS: deep copy, independence verified\n";
}

static void test_move_semantics() {
    std::cout << "\n[Move semantics]\n";
    String a("moveme");
    String b = std::move(a);         // move ctor
    assert(b == "moveme");
    assert(a.empty());               // a is in valid-but-empty state

    String c("assign");
    String d;
    d = std::move(c);                // move assignment
    assert(d == "assign");
    assert(c.empty());
    std::cout << "  PASS: move ctor and move assign\n";
}

static void test_operator_plus() {
    std::cout << "\n[operator+]\n";
    String a("Hello");
    String b(", ");
    String c("World");
    String result = a + b + c + "!";
    assert(result == "Hello, World!");
    std::cout << "  PASS: concatenation: " << result << "\n";
}

static void test_comparisons() {
    std::cout << "\n[Comparison operators]\n";
    String a("apple"), b("banana"), c("apple");
    assert(a == c);
    assert(a != b);
    assert(a < b);
    assert(b > a);
    assert(a <= c);
    assert(b >= a);
    std::cout << "  PASS: <, <=, >, >=, ==, !=\n";
}

static void test_element_access() {
    std::cout << "\n[Element access]\n";
    String s("hello");
    assert(s[0] == 'h');
    assert(s.front() == 'h');
    assert(s.back() == 'o');
    assert(s.at(4) == 'o');

    bool caught = false;
    try { s.at(10); } catch (const std::out_of_range&) { caught = true; }
    assert(caught);
    std::cout << "  PASS: operator[], at() bounds check\n";
}

static void test_iterator() {
    std::cout << "\n[Iterator]\n";
    String s("abcde");
    // Range-for
    std::string collected;
    for (char c : s) collected += c;
    assert(collected == "abcde");

    // Reverse manually
    std::string rev;
    auto it = s.end();
    while (it != s.begin()) { --it; rev += *it; }
    assert(rev == "edcba");

    // std::sort via random-access iterator
    String t("dcba");
    std::sort(t.begin(), t.end());
    assert(t == "abcd");
    std::cout << "  PASS: range-for, reverse walk, std::sort\n";
}

static void test_substr_find() {
    std::cout << "\n[substr / find]\n";
    String s("Hello, World!");
    assert(s.substr(7, 5) == "World");
    assert(s.find('W') == 7);
    assert(s.find("World") == 7);
    assert(s.find("xyz") == String::npos);
    std::cout << "  PASS: substr and find\n";
}

static void test_push_pop() {
    std::cout << "\n[push_back / pop_back]\n";
    String s;
    for (char c : {'H','i','!'}) s.push_back(c);
    assert(s == "Hi!");
    s.pop_back();
    assert(s == "Hi");
    std::cout << "  PASS: push_back, pop_back\n";
}

static void test_stream_output() {
    std::cout << "\n[operator<<]\n";
    String s("stream test");
    std::cout << "  Output: " << s << "\n";
    std::cout << "  PASS\n";
}

int main() {
    std::cout << "=== String Class Tests ===\n";
    std::cout << "(Copy/move constructors print diagnostic messages)\n";

    test_construction();
    test_copy_semantics();
    test_move_semantics();
    test_operator_plus();
    test_comparisons();
    test_element_access();
    test_iterator();
    test_substr_find();
    test_push_pop();
    test_stream_output();

    std::cout << "\nAll tests passed.\n";
    return 0;
}
