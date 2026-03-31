# C++20 Ranges and Views

## Overview

The C++20 ranges library (`<ranges>`) reimagines the STL algorithm interface. Ranges replace iterator-pair arguments with a single range argument, views provide lazy transformations that can be composed with `|`, and range algorithms work directly on containers. This library is tested at senior levels at companies adopting modern C++.

---

## Tier 1 — Fundamentals

### Q1. What is a range and how does it differ from an iterator pair?

**Answer:**

A **range** is anything that provides a begin iterator and an end sentinel. The C++ standard formalises this as the `std::ranges::range` concept:

```cpp
template<typename T>
concept range = requires(T& t) {
    std::ranges::begin(t);
    std::ranges::end(t);
};
```

**Traditional iterator-pair approach:**

```cpp
#include <algorithm>
#include <vector>

std::vector<int> v{5, 3, 1, 4, 2};

// Must pass begin AND end explicitly:
std::sort(v.begin(), v.end());
auto it = std::find(v.begin(), v.end(), 3);
```

**Ranges approach:**

```cpp
#include <algorithm>
#include <ranges>
#include <vector>

std::vector<int> v{5, 3, 1, 4, 2};

// Pass the container directly:
std::ranges::sort(v);
auto it = std::ranges::find(v, 3);

// Also works with sub-ranges:
std::ranges::sort(v | std::views::take(3));  // sort only first 3

// Projection argument (ranges algorithms support projections):
std::vector<std::string> words{"banana", "apple", "cherry"};
std::ranges::sort(words, {}, &std::string::size);  // sort by length
```

**Key advantages of ranges:**
1. No mis-matched begin/end pairs from different containers.
2. Shorter, less error-prone call sites.
3. Support for **projections** (transform before comparing).
4. **Sentinel** support — end does not have to be the same type as begin.

---

### Q2. What is a view and what makes it different from a container?

**Answer:**

A **view** is a range that:
1. Is **lazy** — elements are computed on demand, not stored.
2. Is **cheap to copy** — O(1) copy cost (it holds a pointer/reference, not data).
3. Does **not own** its elements.

```cpp
#include <ranges>
#include <vector>

std::vector<int> v{1, 2, 3, 4, 5, 6, 7, 8, 9, 10};

// views::filter: lazily produces only elements satisfying predicate
auto evens = v | std::views::filter([](int x){ return x % 2 == 0; });
// No computation yet! evens is a lazy view object.

// Elements are computed only when iterated:
for (int x : evens) {
    std::cout << x << ' ';  // 2 4 6 8 10
}

// views::transform: lazily applies a function to each element
auto squares = v | std::views::transform([](int x){ return x * x; });
// No computation until iterated

// Views are not containers — they do not own data:
// auto copy = evens;  // cheap O(1) copy — copies the view, not elements

// To materialise a view into a container, use std::ranges::to (C++23)
// or the manual approach:
std::vector<int> even_vec(evens.begin(), evens.end());
// Or: std::vector<int> even_vec; std::ranges::copy(evens, std::back_inserter(even_vec));
```

**The `view` concept requires:**
- O(1) move construction.
- O(1) destruction.
- O(1) copy construction (if copyable).

All standard views inherit from `std::ranges::view_base` and satisfy `std::ranges::view`.

---

### Q3. How do you compose views using `|` and what is the execution model?

**Answer:**

The `|` operator (pipe) chains views together. The result is a new view object — no computation occurs until you iterate.

```cpp
#include <ranges>
#include <vector>
#include <iostream>

std::vector<int> v{1, 2, 3, 4, 5, 6, 7, 8, 9, 10};

// Composition: filter evens, square them, take first 3
auto result = v
    | std::views::filter([](int x){ return x % 2 == 0; })  // 2,4,6,8,10
    | std::views::transform([](int x){ return x * x; })     // 4,16,36,64,100
    | std::views::take(3);                                   // 4,16,36

for (int x : result) std::cout << x << ' ';  // 4 16 36

// Execution model: pull-based, lazy
// When you call result.begin()++, it:
//   1. Calls transform's begin, which calls filter's begin
//   2. filter advances v's iterator until predicate is satisfied
//   3. transform applies the function to the filtered element
//   4. take counts how many have been yielded

// Nothing is computed until the for loop runs.
// The filter and transform predicates are called AT MOST 10 times total.

// Comparison with eager (traditional) approach — creates two temporaries:
std::vector<int> temp1, temp2, temp3;
std::copy_if(v.begin(), v.end(), std::back_inserter(temp1),
    [](int x){ return x % 2 == 0; });          // allocation #1
std::transform(temp1.begin(), temp1.end(), std::back_inserter(temp2),
    [](int x){ return x * x; });               // allocation #2
temp3.assign(temp2.begin(), temp2.begin() + 3); // allocation #3
```

**Lazy evaluation benefits:**
- No intermediate allocations or copies.
- Early termination (e.g., `take(3)` stops after 3 elements without processing the rest).
- Can work on infinite ranges.

---

### Q4. What are the most commonly used standard views?

**Answer:**

```cpp
#include <ranges>
#include <vector>
#include <string>

std::vector<int> v{1, 2, 3, 4, 5, 6, 7, 8, 9, 10};

// take / drop
auto first3  = v | std::views::take(3);   // {1, 2, 3}
auto skip3   = v | std::views::drop(3);   // {4, 5, 6, 7, 8, 9, 10}

// take_while / drop_while
auto lt5     = v | std::views::take_while([](int x){ return x < 5; });  // {1,2,3,4}
auto ge5     = v | std::views::drop_while([](int x){ return x < 5; });  // {5,6,7,8,9,10}

// filter / transform (already seen)
auto odds    = v | std::views::filter([](int x){ return x % 2 != 0; });
auto doubled = v | std::views::transform([](int x){ return x * 2; });

// reverse
auto rev     = v | std::views::reverse;   // {10, 9, 8, ..., 1}

// keys / values (for maps)
#include <map>
std::map<std::string, int> m{{"a",1},{"b",2},{"c",3}};
auto ks      = m | std::views::keys;     // "a", "b", "c"
auto vs      = m | std::views::values;   // 1, 2, 3

// elements<N>: get Nth element of a tuple/pair range
std::vector<std::pair<int,std::string>> pairs{{1,"a"},{2,"b"},{3,"c"}};
auto first_elems = pairs | std::views::elements<0>;  // 1, 2, 3

// counted: exactly n elements starting from an iterator
auto counted = std::views::counted(v.begin() + 2, 3);  // {3, 4, 5}

// iota: generates sequence (can be infinite)
auto naturals  = std::views::iota(1);          // 1, 2, 3, 4, ... (infinite)
auto range_10  = std::views::iota(1, 11);      // 1 through 10

// iota with take:
for (int x : std::views::iota(0) | std::views::take(5))
    std::cout << x << ' ';  // 0 1 2 3 4

// single / empty
auto single = std::views::single(42);   // range containing one element: {42}
auto empty  = std::views::empty<int>;   // empty range

// all: wrap a range into a view (used internally by the library)
auto all_view = std::views::all(v);
```

---

### Q5. What is a sentinel and how does it differ from an end iterator?

**Answer:**

In traditional STL, the end of a range is an iterator of the **same type** as begin. A **sentinel** can be a **different type** — it only needs to be comparable to the iterator.

```cpp
#include <ranges>
#include <cstring>

// Classic example: null-terminated string
// begin = char*, end = a sentinel that compares equal when *ptr == '\0'

struct NullSentinel {};

struct CStringIterator {
    const char* ptr;
    bool operator==(NullSentinel) const { return *ptr == '\0'; }
    char operator*() const { return *ptr; }
    CStringIterator& operator++() { ++ptr; return *this; }
};

// std::ranges::subrange accepts mismatched iterator/sentinel types:
// subrange<CStringIterator, NullSentinel> represents a null-terminated string range.

// Standard library example: std::default_sentinel_t
#include <iterator>
// Many views use std::default_sentinel_t as their end sentinel type.

// Practical: views::iota(0) is infinite — its "end" is std::unreachable_sentinel_t
auto inf = std::views::iota(0);
// inf.end() has type std::unreachable_sentinel_t
// inf.begin() has type std::ranges::iota_view<int,unreachable_sentinel_t>::iterator
// These are different types — only possible because of sentinel support.

// Why this matters:
// Traditional STL required begin/end to be the same type.
// This forced null-terminated string ranges to either:
//   a) Compute the length upfront (O(n) scan to create end iterator), or
//   b) Use a different, non-iterator abstraction.
// Sentinels solve this elegantly with zero overhead.
```

---

## Tier 2 — Intermediate

### Q6. What range concepts does the standard define and why do they form a hierarchy?

**Answer:**

Range concepts form a hierarchy where each level adds requirements:

```cpp
// Hierarchy (each inherits requirements of the one above):
// range
//   └── sized_range        (has size() in O(1))
//   └── input_range        (single-pass forward iteration)
//         └── forward_range     (multi-pass, == preserved)
//               └── bidirectional_range (-- supported)
//                     └── random_access_range (+= supported)
//                           └── contiguous_range (elements contiguous in memory)

#include <ranges>
#include <vector>
#include <list>

static_assert(std::ranges::contiguous_range<std::vector<int>>);    // true
static_assert(std::ranges::random_access_range<std::vector<int>>); // true
static_assert(std::ranges::bidirectional_range<std::list<int>>);   // true
static_assert(!std::ranges::random_access_range<std::list<int>>);  // list has no +=

// Checking at compile time:
template<std::ranges::input_range R>
void process(R&& r) {
    for (auto&& elem : r) { /* ... */ }
}

template<std::ranges::random_access_range R>
void fast_process(R&& r) {
    // Can use r[i], r.size(), iterator arithmetic
    auto n = std::ranges::size(r);
    auto mid = std::ranges::begin(r) + n / 2;
}
```

**Why the hierarchy matters for algorithms:**

`std::ranges::sort` requires `random_access_range` — it needs to jump to any position in O(1). `std::ranges::find` only needs `input_range`. Attempting to sort a `list` gives a clear concept-violation error, not a cryptic template substitution failure.

---

### Q7. How do range algorithms differ from their classic STL counterparts?

**Answer:**

Range algorithms live in `std::ranges::` and have three key differences from their `std::` counterparts:

```cpp
#include <algorithm>
#include <ranges>
#include <vector>
#include <string>

std::vector<int> v{5, 3, 1, 4, 2};

// 1. Single-range argument (no begin/end pair)
std::ranges::sort(v);              // range version
std::sort(v.begin(), v.end());     // classic version

// 2. Projection argument: transform elements before comparing
struct Employee { std::string name; int salary; };
std::vector<Employee> employees{{"Alice",80000},{"Bob",60000},{"Carol",90000}};

// Sort by salary without a comparator lambda over the struct:
std::ranges::sort(employees, std::less{}, &Employee::salary);
// Equivalent old version:
std::sort(employees.begin(), employees.end(),
    [](const Employee& a, const Employee& b){ return a.salary < b.salary; });

// 3. Return type carries more information (often returns subranges)
auto result = std::ranges::find(v, 3);
// result is an iterator (same as classic find)

// ranges::find_if returns an iterator:
auto it = std::ranges::find_if(v, [](int x){ return x > 3; });

// ranges::remove returns a subrange (the elements to erase):
auto [first, last] = std::ranges::remove(v, 1);
v.erase(first, last);   // combine with erase

// ranges::sort is constrained — requires random_access_range:
// std::ranges::sort(std::list<int>{});  // compile error with concept violation
// std::sort(lst.begin(), lst.end());    // compile error too, but worse message

// Projection with max_element:
auto max_emp = std::ranges::max_element(employees, {}, &Employee::salary);
// *max_emp is Carol with salary 90000
```

---

### Q8. What is `std::ranges::subrange` and when do you return one from a function?

**Answer:**

`std::ranges::subrange<I, S>` bundles an iterator and a sentinel into a range. It is the standard way to return a range from a function.

```cpp
#include <ranges>
#include <vector>
#include <algorithm>

// Return a subrange view into a sorted vector for a given value
auto equal_range_view(std::vector<int>& v, int value)
    -> std::ranges::subrange<std::vector<int>::iterator>
{
    auto [lo, hi] = std::equal_range(v.begin(), v.end(), value);
    return {lo, hi};  // subrange wraps lo and hi
}

// Use it:
std::vector<int> v{1, 2, 2, 3, 3, 3, 4};
auto twos = equal_range_view(v, 3);
for (int x : twos) std::cout << x << ' ';  // 3 3 3

// subrange from ranges algorithms:
// std::ranges::search returns a subrange
std::vector<int> haystack{1, 2, 3, 4, 5};
std::vector<int> needle{2, 3};
auto found = std::ranges::search(haystack, needle);
// found is a subrange pointing to {2, 3} within haystack
if (!found.empty()) {
    std::cout << "Found at index " << std::distance(haystack.begin(), found.begin());
}

// borrowed_range concept: subrange is a borrowed range (does not own data)
// This matters for dangling reference detection:
// auto bad = std::ranges::find(std::vector<int>{1,2,3}, 2);
// bad is a dangling iterator (the vector is a temporary)
// std::ranges::find on an rvalue non-borrowed range returns std::ranges::dangling
```

---

### Q9. Explain `std::views::split` and `std::views::join`.

**Answer:**

```cpp
#include <ranges>
#include <string>
#include <string_view>
#include <vector>

// split: split a range by a delimiter pattern
std::string csv{"one,two,three,four"};

// Split by ',' — produces a range of subranges
for (auto part : csv | std::views::split(',')) {
    // part is a range of chars (not a string_view directly)
    std::string word(part.begin(), part.end());
    std::cout << word << '\n';
}
// Output: one\n two\n three\n four\n

// With string_view (C++23 makes this cleaner; in C++20:)
std::string_view sv{"hello world foo"};
for (auto word_range : sv | std::views::split(' ')) {
    std::string_view word(&*word_range.begin(),
        std::ranges::distance(word_range));
    std::cout << word << '\n';
}

// join: flatten a range of ranges into a single range
std::vector<std::vector<int>> nested{{1,2,3},{4,5},{6,7,8,9}};
auto flat = nested | std::views::join;
for (int x : flat) std::cout << x << ' ';  // 1 2 3 4 5 6 7 8 9

// join_with (C++23): join with a separator between sub-ranges
// auto joined = nested | std::views::join_with(0);
// produces: 1 2 3 0 4 5 0 6 7 8 9

// Practical: tokenise a string and transform each token
auto result = std::string{"1,2,3,4,5"}
    | std::views::split(',')
    | std::views::transform([](auto sv_range) {
          // Convert char range to int
          int n = 0;
          for (char c : sv_range) n = n * 10 + (c - '0');
          return n;
      });
int sum = 0;
for (int x : result) sum += x;  // sum = 15
```

---

### Q10. What is `std::views::zip` and `std::views::zip_transform` (C++23)?

**Answer:**

`std::views::zip` pairs elements from multiple ranges, producing tuples:

```cpp
// C++23 — verify your compiler supports it
#include <ranges>
#include <vector>
#include <string>

std::vector<int>         ids{1, 2, 3};
std::vector<std::string> names{"Alice", "Bob", "Carol"};
std::vector<double>      salaries{80000.0, 60000.0, 90000.0};

// zip two ranges into a range of pairs:
for (auto [id, name] : std::views::zip(ids, names)) {
    std::cout << id << ": " << name << '\n';
}

// zip three ranges into a range of tuples:
for (auto [id, name, salary] : std::views::zip(ids, names, salaries)) {
    std::cout << id << " " << name << " $" << salary << '\n';
}

// zip_transform: apply a function to corresponding elements
auto dot_product_view = std::views::zip_transform(
    std::multiplies<double>{},
    std::vector<double>{1.0, 2.0, 3.0},
    std::vector<double>{4.0, 5.0, 6.0});
// produces: 4.0, 10.0, 18.0

// In C++20, simulate zip with iota + transform:
auto zipped = std::views::iota(std::size_t{0}, ids.size())
    | std::views::transform([&](std::size_t i){
          return std::pair{ids[i], names[i]};
      });
```

---

### Q11. How do you write a custom range adaptor (view)?

**Answer:**

A custom view must satisfy `std::ranges::view`. The minimum requirements: inherit from `std::ranges::view_base`, provide `begin()` and `end()`, and ensure O(1) copy/move.

```cpp
#include <ranges>
#include <iterator>

// Custom view: yields every Nth element of the underlying range
template<std::ranges::input_range R>
class stride_view : public std::ranges::view_base {
public:
    stride_view(R r, std::ptrdiff_t n) : range_(std::move(r)), n_(n) {}

    class iterator {
    public:
        using value_type        = std::ranges::range_value_t<R>;
        using difference_type   = std::ptrdiff_t;
        using iterator_category = std::input_iterator_tag;

        iterator(std::ranges::iterator_t<R> it,
                 std::ranges::sentinel_t<R> end,
                 std::ptrdiff_t n)
            : it_(it), end_(end), n_(n) {}

        value_type operator*() const { return *it_; }

        iterator& operator++() {
            for (std::ptrdiff_t i = 0; i < n_ && it_ != end_; ++i)
                ++it_;
            return *this;
        }

        bool operator==(const std::default_sentinel_t&) const {
            return it_ == end_;
        }

    private:
        std::ranges::iterator_t<R> it_;
        std::ranges::sentinel_t<R> end_;
        std::ptrdiff_t n_;
    };

    auto begin() {
        return iterator{std::ranges::begin(range_),
                        std::ranges::end(range_), n_};
    }

    auto end() { return std::default_sentinel; }

private:
    R range_;
    std::ptrdiff_t n_;
};

// Deduction guide:
template<typename R>
stride_view(R&&, std::ptrdiff_t) -> stride_view<std::views::all_t<R>>;

// Usage:
#include <vector>
std::vector<int> v{1,2,3,4,5,6,7,8,9,10};
stride_view sv{v, 3};
for (int x : sv) std::cout << x << ' ';  // 1 4 7 10

// Note: C++23 adds std::views::stride as a standard view.
```

---

## Tier 3 — Advanced

### Q12. What is the difference between `std::ranges::range`, `std::ranges::view`, and `std::ranges::borrowed_range`?

**Answer:**

```cpp
#include <ranges>
#include <vector>
#include <span>

// range: anything with begin() and end()
// view: a range that is O(1) to copy/move and does not own elements
// borrowed_range: iterators from this range remain valid after the range object is destroyed

// All views are ranges, but not all ranges are views:
static_assert(std::ranges::range<std::vector<int>>);    // vector is a range
static_assert(!std::ranges::view<std::vector<int>>);    // but NOT a view (copying is O(n))
static_assert(std::ranges::view<std::ranges::iota_view<int,int>>); // view: O(1) copy

// borrowed_range: iterators outlive the range object
static_assert(std::ranges::borrowed_range<std::span<int>>);     // span: borrowed
static_assert(!std::ranges::borrowed_range<std::vector<int>>);  // vector: not borrowed

// Why borrowed_range matters — dangling iterator detection:
auto get_vec() { return std::vector<int>{1,2,3}; }

// std::ranges::find on a non-borrowed temporary returns std::ranges::dangling:
auto result = std::ranges::find(get_vec(), 2);
// result has type std::ranges::dangling — you CANNOT dereference it.
// The compiler tells you the iterator would be dangling.

// std::ranges::find on a borrowed range (span, subrange) returns a real iterator:
auto get_span() -> std::span<int>; // hypothetical
// auto it = std::ranges::find(get_span(), 2);  // it is a real iterator (safe)

// This is a compile-time safety mechanism: borrowed_range prevents you from
// storing iterators into temporaries.
```

---

### Q13. How does lazy evaluation affect correctness when the underlying range is modified?

**Answer:**

Views are non-owning. If the underlying range is modified while a view is in use, the view may produce incorrect or undefined results.

```cpp
#include <ranges>
#include <vector>

std::vector<int> v{1, 2, 3, 4, 5};

// Create a view:
auto evens = v | std::views::filter([](int x){ return x % 2 == 0; });

// Modify the underlying range:
v.push_back(6);   // may reallocate!

// Now iterating evens is UNDEFINED BEHAVIOUR:
// The view holds iterators into v; if v reallocated, they are dangling.
// for (int x : evens) { /* UB */ }

// Safe pattern: always ensure the range outlives the view
// and is not modified while the view is in use.

// Another subtlety — filter_view caches begin() for O(1) re-access:
std::vector<int> v2{2, 4, 6, 8};
auto odd_filter = v2 | std::views::filter([](int x){ return x % 2 != 0; });
auto it1 = odd_filter.begin();   // scans to find first odd (none) — caches end
v2.insert(v2.begin(), 1);        // insert 1 at the front
auto it2 = odd_filter.begin();   // may return cached stale result! UB.

// Rule: views are "snapshot" views — do not mutate the underlying range
// while holding a view over it.
```

---

### Q14. What are `std::views::common` and `std::ranges::common_range`? Why are they needed?

**Answer:**

Many classic STL algorithms (in `std::`, not `std::ranges::`) require `begin()` and `end()` to have the **same type**. But many ranges views produce mismatched types (an iterator + a sentinel).

`std::views::common` adapts a range so its `begin()` and `end()` are the same type, enabling use with classic algorithms.

```cpp
#include <ranges>
#include <algorithm>
#include <vector>

std::vector<int> v{1,2,3,4,5,6,7,8,9,10};

// views::take produces a range where end may be a sentinel (different type from begin)
auto first5 = v | std::views::take(5);
// first5.begin() and first5.end() may have different types

// Classic std::sort requires same iterator type for begin/end:
// std::sort(first5.begin(), first5.end());  // may fail to compile

// Fix: use views::common to produce a range with matching types:
auto first5_common = first5 | std::views::common;
std::sort(first5_common.begin(), first5_common.end());  // works

// common_range concept: begin and end have the same type
static_assert(std::ranges::common_range<std::vector<int>>);
// views::iota(0) is NOT a common_range (infinite — end is unreachable_sentinel_t)

// Alternative: prefer range algorithms from std::ranges:: which support sentinels natively:
std::ranges::sort(first5);  // works without views::common
```

---

### Q15. Demonstrate a complete pipeline solving a real problem using ranges.

**Answer:**

**Problem:** Given a list of log entries (timestamp, level, message), find the first 5 error messages from the last hour, sorted by timestamp, and extract just the message text.

```cpp
#include <ranges>
#include <algorithm>
#include <vector>
#include <string>
#include <chrono>
#include <iostream>

struct LogEntry {
    std::chrono::system_clock::time_point timestamp;
    std::string level;
    std::string message;
};

// Helper to simulate "now - 1 hour" cutoff
auto one_hour_ago() {
    return std::chrono::system_clock::now() - std::chrono::hours(1);
}

// Build a pipeline to extract recent error messages
std::vector<std::string> get_recent_errors(
    const std::vector<LogEntry>& logs,
    int max_results = 5)
{
    auto cutoff = one_hour_ago();

    // Pipeline:
    // 1. Filter entries from the last hour
    // 2. Filter only ERROR level
    // 3. Sort by timestamp (need to materialise first — views::sort doesn't exist)
    // 4. Take first max_results
    // 5. Extract message strings

    // Step 1-2: lazy filtering (no allocation)
    auto recent_errors = logs
        | std::views::filter([&](const LogEntry& e){
              return e.timestamp >= cutoff;
          })
        | std::views::filter([](const LogEntry& e){
              return e.level == "ERROR";
          });

    // Step 3: materialise filtered results (sorting requires random access)
    std::vector<LogEntry> filtered;
    std::ranges::copy(recent_errors, std::back_inserter(filtered));

    // Sort by timestamp
    std::ranges::sort(filtered, {}, &LogEntry::timestamp);

    // Step 4-5: take first N and extract messages (lazy again)
    std::vector<std::string> result;
    auto messages = filtered
        | std::views::take(max_results)
        | std::views::transform([](const LogEntry& e){ return e.message; });

    std::ranges::copy(messages, std::back_inserter(result));
    return result;
}

// Demonstrate iota + transform for numeric pipelines:
void generate_fibonacci_n(int n) {
    // Fibonacci using scan-style accumulation:
    std::pair<int,int> state{0, 1};

    auto fib_view = std::views::iota(0, n)
        | std::views::transform([&state](int) {
              auto val = state.first;
              state = {state.second, state.first + state.second};
              return val;
          });

    for (int x : fib_view) std::cout << x << ' ';
    std::cout << '\n';
    // NOTE: this relies on sequential iteration (stateful transform).
    // Stateful transforms are generally discouraged; prefer std::ranges::generate.
}

// Cleaner Fibonacci with generate_n:
void fibonacci_generate(int n) {
    std::vector<int> fibs;
    int a = 0, b = 1;
    std::generate_n(std::back_inserter(fibs), n, [&]{
        int val = a;
        std::tie(a, b) = std::pair{b, a + b};
        return val;
    });
    for (int x : fibs) std::cout << x << ' ';
}

int main() {
    fibonacci_generate(10);  // 0 1 1 2 3 5 8 13 21 34
    return 0;
}
```

---

### Q16. How does `std::ranges::to` (C++23) work and what did people do before it?

**Answer:**

```cpp
// C++23: std::ranges::to — materialise any range into a container
#include <ranges>
#include <vector>
#include <list>
#include <set>

std::vector<int> v{1, 2, 3, 4, 5, 6, 7, 8, 9, 10};

// C++23 — direct materialisation:
auto evens = v
    | std::views::filter([](int x){ return x % 2 == 0; })
    | std::ranges::to<std::vector<int>>();
// evens: std::vector<int>{2, 4, 6, 8, 10}

auto as_set = v
    | std::views::filter([](int x){ return x % 2 == 0; })
    | std::ranges::to<std::set<int>>();

auto as_list = v | std::ranges::to<std::list<int>>();

// C++20 workarounds (before ranges::to):

// Option 1: constructor from iterator pair
auto filtered_view = v | std::views::filter([](int x){ return x % 2 == 0; })
                       | std::views::common;  // may be needed for same begin/end type
std::vector<int> evens_20(filtered_view.begin(), filtered_view.end());

// Option 2: std::ranges::copy + back_inserter
std::vector<int> evens_20b;
std::ranges::copy(v | std::views::filter([](int x){ return x % 2 == 0; }),
    std::back_inserter(evens_20b));

// Option 3: range constructor (if container supports it)
auto filtered_common = v | std::views::filter([](int x){ return x % 2 == 0; })
                         | std::views::common;
std::vector<int> evens_20c{filtered_common.begin(), filtered_common.end()};
```

---

### Q17. What pitfalls exist when using stateful lambdas or side-effecting functions with views?

**Answer:**

Views are lazy and may evaluate predicates or transforms multiple times, out of order, or not at all. Stateful lambdas can produce surprising bugs.

```cpp
#include <ranges>
#include <vector>
#include <iostream>

std::vector<int> v{1, 2, 3, 4, 5};

// PITFALL 1: filter_view caches begin() — predicate called at most once per element
// but that means a mutable lambda's state may not match expectations.
int call_count = 0;
auto view = v | std::views::filter([&](int x) {
    ++call_count;
    return x % 2 == 0;
});
auto it1 = view.begin();  // scans to find first even, increments call_count
auto it2 = view.begin();  // returns cached result — call_count NOT incremented again

// PITFALL 2: transform called once per iteration step
int transforms = 0;
auto t = v | std::views::transform([&](int x){
    ++transforms;
    return x * 2;
});
// Iterating twice calls the transform lambda twice per element:
for (int x : t) {}  // transforms = 5
for (int x : t) {}  // transforms = 10 now

// PITFALL 3: side effects in views violate pure function expectation
// The number of times a predicate is called is implementation-defined.
// Do not rely on it for correctness.

// SAFE: pure, stateless predicates and transforms only
auto safe_view = v
    | std::views::filter([](int x){ return x > 3; })   // pure
    | std::views::transform([](int x){ return x * x; }); // pure

// If you need stateful processing, materialise first, then process:
std::vector<int> materialised;
std::ranges::copy(v | std::views::filter([](int x){ return x % 2 == 0; }),
    std::back_inserter(materialised));
// Now apply stateful operations on materialised vector safely.
```

---

## Summary Reference

**Key views in `std::views::`:**

| View | Description |
|---|---|
| `filter(pred)` | Keep elements satisfying `pred` |
| `transform(fn)` | Apply `fn` to each element |
| `take(n)` | First n elements |
| `drop(n)` | Skip first n elements |
| `take_while(pred)` | Take while `pred` holds |
| `drop_while(pred)` | Drop while `pred` holds |
| `reverse` | Reverse order |
| `keys` / `values` | Keys or values of a pair/map range |
| `elements<N>` | Nth element of tuple range |
| `iota(start[, end])` | Arithmetic sequence |
| `split(delim)` | Split range by delimiter |
| `join` | Flatten range of ranges |
| `common` | Adapt to common begin/end type |
| `counted(it, n)` | n elements from iterator |
| `zip(...)` (C++23) | Pair/tuple elements from multiple ranges |

**Golden rules:**
1. Views are lazy — no computation until iteration.
2. Views do not own data — the underlying range must outlive all views over it.
3. Do not modify the underlying range while a view is held over it.
4. Prefer `std::ranges::` algorithms — they support projections and sentinels natively.
5. Stateful lambdas in views are dangerous — predicates may be called multiple times.
6. Use `std::views::common` to bridge between the ranges world and classic STL algorithms.
7. `std::ranges::dangling` is a compile-time guard against iterators into temporaries.
