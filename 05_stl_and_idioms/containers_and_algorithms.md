# STL Containers and Algorithms

## Overview

The Standard Template Library (STL) provides a set of generic containers, iterators, and algorithms that form the backbone of idiomatic C++ programming. Understanding their complexity guarantees, internal implementations, and appropriate use cases is tested heavily in senior C++ interviews.

---

## Tier 1 — Fundamentals

### Q1. What are the five iterator categories and what operations does each support?

**Answer:**

Iterators form a hierarchy. Each higher category supports all operations of the one below it.

| Category | Direction | Read | Write | Random Access | Example |
|---|---|---|---|---|---|
| Input | Forward only | Yes | No | No | `std::istream_iterator` |
| Output | Forward only | No | Yes | No | `std::ostream_iterator` |
| Forward | Forward only | Yes | Yes | No | `std::forward_list::iterator` |
| Bidirectional | Both | Yes | Yes | No | `std::list::iterator`, `std::map::iterator` |
| Random Access | Both | Yes | Yes | Yes | `std::vector::iterator`, raw pointers |

C++20 adds **Contiguous** as a sixth category (elements are laid out contiguously in memory, e.g., `vector`, `array`, raw arrays).

```cpp
#include <vector>
#include <list>
#include <iterator>

std::vector<int> v{1,2,3,4,5};
auto it = v.begin();
it += 3;        // OK: random access
std::cout << *it;  // 4

std::list<int> lst{1,2,3};
auto lit = lst.begin();
// lit += 3;   // ERROR: bidirectional, no +=
++lit;         // OK
--lit;         // OK
```

**Why this matters:** Algorithm templates require specific iterator categories. `std::sort` requires random access; `std::find` works with input iterators. If you pass a `list` iterator to `std::sort`, you get a compile error.

---

### Q2. Compare `std::vector` and `std::deque`. When would you choose each?

**Answer:**

| Property | `vector` | `deque` |
|---|---|---|
| Memory layout | Contiguous (single block) | Segmented (chunked pages) |
| Random access | O(1) | O(1) (with larger constant) |
| Push back | O(1) amortised | O(1) amortised |
| Push front | O(n) — shifts all elements | O(1) amortised |
| Insertion/deletion at middle | O(n) | O(n) |
| Iterator invalidation on push_back | Yes (on reallocation) | No (existing iterators valid) |
| Cache locality | Excellent | Poor (multiple pages) |

```cpp
#include <vector>
#include <deque>

// vector: fast iteration, cache-friendly
std::vector<int> v;
v.reserve(1000);            // pre-allocate to avoid reallocation
v.push_back(42);            // O(1) amortised

// deque: efficient at both ends (e.g., sliding window, BFS queue)
std::deque<int> d;
d.push_front(1);            // O(1) -- not available on vector
d.push_back(2);
d.pop_front();              // O(1) -- use this over erase(begin())

// deque: iterators not invalidated by push_front/push_back
auto it = d.begin();
d.push_back(3);             // 'it' remains valid for deque
// For vector, push_back may invalidate 'it'
```

**Choose `vector`** by default — best cache performance. **Choose `deque`** when you need efficient insertion/removal at both ends (e.g., implementing a queue, a sliding window algorithm).

---

### Q3. What is the difference between `std::map` and `std::unordered_map`?

**Answer:**

| Property | `std::map` | `std::unordered_map` |
|---|---|---|
| Underlying structure | Red-black tree (balanced BST) | Hash table |
| Key ordering | Sorted (iteration in order) | Unordered |
| Lookup complexity | O(log n) | O(1) average, O(n) worst |
| Insertion complexity | O(log n) | O(1) average, O(n) worst |
| Key requirement | Must support `<` (or custom comparator) | Must support `==` and `std::hash<K>` |
| Memory | Higher (tree nodes, pointers) | Higher (buckets + load factor) |
| Stability under insertion | Iterators and references not invalidated | Rehash invalidates all iterators |

```cpp
#include <map>
#include <unordered_map>

// map: use when you need sorted order or range queries
std::map<std::string, int> word_count;
word_count["apple"]++;
// Iteration is alphabetical:
for (auto& [k, v] : word_count) { /* sorted */ }

// unordered_map: use when you need O(1) lookups and don't care about order
std::unordered_map<std::string, int> fast_count;
fast_count.reserve(1000);   // avoid rehashing
fast_count["apple"]++;

// Custom hash for composite key:
struct PairHash {
    std::size_t operator()(std::pair<int,int> p) const {
        return std::hash<int>{}(p.first) ^ (std::hash<int>{}(p.second) << 32);
    }
};
std::unordered_map<std::pair<int,int>, int, PairHash> grid;
```

**Choose `map`** when you need ordered traversal, range queries (`lower_bound`, `upper_bound`), or a stable guaranteed O(log n) worst case. **Choose `unordered_map`** for O(1) average lookup when order is irrelevant, and always `reserve` when the size is known.

---

### Q4. Explain `std::set`, `std::multiset`, and when to prefer `std::unordered_set`.

**Answer:**

- `std::set<T>`: Stores unique, sorted keys. O(log n) insert/find/erase.
- `std::multiset<T>`: Allows duplicate keys. Same complexity. `count(x)` is O(log n + count).
- `std::unordered_set<T>`: Hash-based, unique keys, O(1) average operations, unordered.

```cpp
#include <set>
#include <unordered_set>

std::set<int> s{5, 3, 1, 4, 2};
// Iteration: 1 2 3 4 5 (always sorted)

// lower_bound / upper_bound are O(log n):
auto lo = s.lower_bound(3);  // points to 3
auto hi = s.upper_bound(3);  // points to 4

// Find and erase by value: O(log n)
s.erase(3);

std::multiset<int> ms{1, 2, 2, 3, 3, 3};
std::cout << ms.count(3);  // 3

// Erase all occurrences: ms.erase(3) removes ALL 3s
// Erase single: ms.erase(ms.find(3)) removes one occurrence

// unordered_set for fast membership testing:
std::unordered_set<int> us{1, 2, 3, 4, 5};
if (us.count(3)) { /* O(1) average */ }
// us.contains(3);  // C++20 preferred form
```

**Common mistake:** Calling `ms.erase(value)` on a multiset removes ALL elements with that value. Use `ms.erase(ms.find(value))` to remove exactly one.

---

### Q5. What are `std::array` and `std::forward_list` and when do you use them?

**Answer:**

**`std::array<T, N>`** is a fixed-size array that knows its size:
- Size is a compile-time constant — no heap allocation.
- Same performance as a raw C array but with STL interface (`.size()`, iterators, range-for).
- Passed by value copies all N elements; pass by reference/const-ref for functions.

```cpp
#include <array>
std::array<int, 5> arr{1, 2, 3, 4, 5};
arr.size();          // 5 (constexpr)
arr.at(10);          // throws std::out_of_range
arr[10];             // UB (no bounds check)

// Useful for fixed-size lookup tables, stack-allocated buffers:
std::array<char, 256> buf{};  // value-initialised to zeros
```

**`std::forward_list<T>`** is a singly-linked list:
- Minimum overhead: each node stores only one pointer (vs `std::list`'s two).
- Only forward iteration. No `size()` (O(n) would mislead users), no `push_back`.
- Insert/erase are O(1) given an iterator to the preceding element (`insert_after`, `erase_after`).

```cpp
#include <forward_list>
std::forward_list<int> fl{1, 2, 3, 4};
fl.push_front(0);     // O(1)
fl.remove(2);         // O(n): removes all 2s
auto it = fl.before_begin();  // sentinel before the first element
fl.insert_after(it, -1);      // O(1): inserts before all elements
```

**Use `array`** instead of `std::vector` when the size is fixed at compile time and you want zero heap allocation. **Use `forward_list`** when memory is extremely constrained and you only ever traverse forward (rare in practice — usually `list` or `vector` is better).

---

### Q6. What are container adaptors and how do `stack`, `queue`, and `priority_queue` work?

**Answer:**

Container adaptors wrap an underlying container and restrict the interface to enforce a specific access pattern.

| Adaptor | Default container | Interface | Use case |
|---|---|---|---|
| `stack<T>` | `deque<T>` | `push`, `pop`, `top` | LIFO |
| `queue<T>` | `deque<T>` | `push`, `pop`, `front`, `back` | FIFO |
| `priority_queue<T>` | `vector<T>` | `push`, `pop`, `top` | Heap-based max-element access |

```cpp
#include <stack>
#include <queue>
#include <functional>

// stack using vector (for contiguous memory):
std::stack<int, std::vector<int>> s;
s.push(1); s.push(2); s.push(3);
s.top();    // 3
s.pop();    // removes 3

// queue:
std::queue<int> q;
q.push(1); q.push(2);
q.front();  // 1 (oldest)
q.pop();    // removes 1

// priority_queue (max-heap by default):
std::priority_queue<int> maxpq;
maxpq.push(5); maxpq.push(1); maxpq.push(3);
maxpq.top();   // 5

// min-heap using greater<int>:
std::priority_queue<int, std::vector<int>, std::greater<int>> minpq;
minpq.push(5); minpq.push(1); minpq.push(3);
minpq.top();   // 1
```

**Common interview mistake:** `priority_queue` does not support iteration or `find`. It only gives you the top element. If you need to iterate or update priorities, use a different structure (e.g., `set` with pairs, or a custom indexed heap).

---

### Q7. How do `std::sort`, `std::stable_sort`, and `std::partial_sort` differ?

**Answer:**

| Algorithm | Complexity | Stability | Use case |
|---|---|---|---|
| `std::sort` | O(n log n) average | Not stable | General purpose |
| `std::stable_sort` | O(n log n) — O(n log² n) without extra memory | Stable | Preserve relative order of equal elements |
| `std::partial_sort` | O(n log k) | Not stable | Find the k smallest/largest |
| `std::nth_element` | O(n) average | Not stable | Partition around nth element without full sort |

```cpp
#include <algorithm>
#include <vector>

std::vector<int> v{5, 3, 1, 4, 2};

// Sort ascending:
std::sort(v.begin(), v.end());   // {1,2,3,4,5}

// Sort descending:
std::sort(v.begin(), v.end(), std::greater<int>{});

// Custom comparator (sort by absolute value):
std::sort(v.begin(), v.end(), [](int a, int b){
    return std::abs(a) < std::abs(b);
});

// partial_sort: put the 3 smallest elements at the front, sorted
std::partial_sort(v.begin(), v.begin() + 3, v.end());
// v[0..2] are the 3 smallest in order; v[3..] unspecified

// nth_element: v[2] is what it would be if fully sorted.
// Elements before v[2] are <= v[2]; elements after are >= v[2].
std::nth_element(v.begin(), v.begin() + 2, v.end());

// stable_sort: equal elements retain relative original order
struct Person { std::string name; int age; };
std::vector<Person> people = {{"Alice",30},{"Bob",25},{"Carol",30}};
std::stable_sort(people.begin(), people.end(),
    [](const Person& a, const Person& b){ return a.age < b.age; });
// Bob(25), Alice(30), Carol(30) — Alice before Carol preserved
```

**Key insight:** `std::sort` typically uses introsort (quicksort + heapsort fallback + insertion sort for small ranges), providing O(n log n) worst case. `std::stable_sort` uses merge sort.

---

### Q8. Explain `std::find`, `std::find_if`, and `std::binary_search`.

**Answer:**

```cpp
#include <algorithm>
#include <vector>

std::vector<int> v{10, 20, 30, 40, 50};

// find: linear search, returns iterator to first match or end()
auto it = std::find(v.begin(), v.end(), 30);
if (it != v.end()) std::cout << "Found: " << *it;   // 30

// find_if: linear search with predicate
auto it2 = std::find_if(v.begin(), v.end(),
    [](int x){ return x > 25; });
// *it2 == 30 (first element satisfying predicate)

// find_if_not: first element NOT satisfying predicate
auto it3 = std::find_if_not(v.begin(), v.end(),
    [](int x){ return x < 30; });
// *it3 == 30

// binary_search: ONLY valid on sorted ranges. Returns bool (not iterator).
std::sort(v.begin(), v.end());
bool found = std::binary_search(v.begin(), v.end(), 30);  // true

// To get an iterator in a sorted range, use lower_bound:
auto lb = std::lower_bound(v.begin(), v.end(), 30);
// *lb == 30 if found; lb == end() if all elements < 30
if (lb != v.end() && *lb == 30) { /* found */ }

// upper_bound: first element greater than value
auto ub = std::upper_bound(v.begin(), v.end(), 30);
// *ub == 40 (first element > 30)
```

**Critical mistake:** Calling `std::binary_search` on an unsorted range is undefined behaviour. Always sort first or use a sorted container.

---

## Tier 2 — Intermediate

### Q9. How does `std::transform` work and how does it differ from a range-based for loop?

**Answer:**

`std::transform` applies a function to each element of a range and writes the result to an output range. It communicates intent clearly and can accept two input ranges.

```cpp
#include <algorithm>
#include <vector>
#include <string>

// One-range transform: square each element
std::vector<int> v{1, 2, 3, 4, 5};
std::vector<int> squares(v.size());
std::transform(v.begin(), v.end(), squares.begin(),
    [](int x){ return x * x; });
// squares: {1, 4, 9, 16, 25}

// In-place transform:
std::transform(v.begin(), v.end(), v.begin(),
    [](int x){ return x * 2; });
// v: {2, 4, 6, 8, 10}

// Two-range transform: element-wise addition
std::vector<int> a{1, 2, 3};
std::vector<int> b{10, 20, 30};
std::vector<int> c(3);
std::transform(a.begin(), a.end(), b.begin(), c.begin(),
    std::plus<int>{});
// c: {11, 22, 33}

// Transform to different type: int -> string
std::vector<int> nums{1, 2, 3};
std::vector<std::string> strs(nums.size());
std::transform(nums.begin(), nums.end(), strs.begin(),
    [](int x){ return std::to_string(x); });
// strs: {"1", "2", "3"}
```

**vs. range-based for loop:**
- `std::transform` outputs to a different range (or same range in place).
- Range-for is more readable for simple in-place mutations but less composable.
- `std::transform` pairs well with `std::back_inserter` for growing an output:

```cpp
std::vector<int> out;
std::transform(v.begin(), v.end(), std::back_inserter(out),
    [](int x){ return x * x; });
```

---

### Q10. Explain `std::accumulate`, `std::reduce`, and `std::inner_product`.

**Answer:**

```cpp
#include <numeric>
#include <vector>
#include <functional>

std::vector<int> v{1, 2, 3, 4, 5};

// accumulate: left fold with initial value. Always sequential, left-to-right.
int sum = std::accumulate(v.begin(), v.end(), 0);          // 15
int product = std::accumulate(v.begin(), v.end(), 1,
    std::multiplies<int>{});                                // 120

// String join:
std::vector<std::string> words{"hello", "world"};
std::string joined = std::accumulate(
    std::next(words.begin()), words.end(), words[0],
    [](std::string acc, const std::string& s){ return acc + " " + s; });
// joined: "hello world"

// reduce (C++17): like accumulate but order of operations unspecified
// ONLY safe for associative, commutative operations (e.g., +, *)
#include <execution>
int sum2 = std::reduce(v.begin(), v.end());               // 15 (default: +, init=0)
int sum3 = std::reduce(std::execution::par, v.begin(), v.end()); // parallel!

// inner_product: dot product
std::vector<int> a{1, 2, 3};
std::vector<int> b{4, 5, 6};
int dot = std::inner_product(a.begin(), a.end(), b.begin(), 0);
// 1*4 + 2*5 + 3*6 = 32

// Custom operations (general inner product):
// init op1 (accumulate op) op2 (element-wise op)
int result = std::inner_product(a.begin(), a.end(), b.begin(), 0,
    std::plus<int>{}, std::multiplies<int>{});  // same as dot product
```

**Key difference:** `std::accumulate` is strictly left-to-right (safe for non-commutative operations like string concatenation). `std::reduce` may reorder operations for parallelism — never use it with operations that are not both associative and commutative.

---

### Q11. How do `std::partition`, `std::stable_partition`, and `std::partition_point` work?

**Answer:**

```cpp
#include <algorithm>
#include <vector>

std::vector<int> v{1, 2, 3, 4, 5, 6, 7, 8};

// partition: reorders range so all elements satisfying predicate come first.
// Returns iterator to first element NOT satisfying predicate.
auto mid = std::partition(v.begin(), v.end(),
    [](int x){ return x % 2 == 0; });
// v: some permutation of {even elements, odd elements}
// mid points to first odd number

// stable_partition: preserves relative order within each group. O(n log n)
std::vector<int> v2{1, 2, 3, 4, 5, 6, 7, 8};
auto mid2 = std::stable_partition(v2.begin(), v2.end(),
    [](int x){ return x % 2 == 0; });
// v2: {2, 4, 6, 8, 1, 3, 5, 7} (relative order preserved)

// partition_point: binary search on an already-partitioned range.
// Returns iterator to first element NOT satisfying predicate (O(log n)).
// REQUIRES: range is already partitioned by the predicate.
std::sort(v2.begin(), v2.end());     // {1, 2, 3, 4, 5, 6, 7, 8}
auto split = std::partition_point(v2.begin(), v2.end(),
    [](int x){ return x <= 4; });
// *split == 5

// is_partitioned: check without reordering
bool ok = std::is_partitioned(v2.begin(), v2.end(),
    [](int x){ return x <= 4; });

// Practical use: partition before nth_element for cache-friendly median finding
std::vector<double> data{3.0, 1.5, 4.1, 1.6, 5.9, 2.6};
auto median_it = data.begin() + data.size() / 2;
std::nth_element(data.begin(), median_it, data.end());
double median = *median_it;
```

---

### Q12. What is iterator invalidation and how does it affect `std::vector` vs `std::list`?

**Answer:**

Iterator invalidation rules determine when existing iterators, pointers, and references to elements become dangling (invalid) after a modification.

**`std::vector` invalidation rules:**

| Operation | Iterators/pointers invalidated |
|---|---|
| `push_back` (no realloc) | None (past-the-end only) |
| `push_back` (realloc occurs) | All iterators, pointers, references |
| `insert` at position `p` | All at and after `p`; all if realloc |
| `erase` at position `p` | All at and after `p` |
| `reserve` / `resize` | Potentially all (if realloc) |
| `clear` | All |

**`std::list` invalidation rules:**
- `insert` and `emplace` at any position: Only past-the-end iterator invalidated.
- `erase` at position `p`: Only the iterator to the erased element.
- All other iterators remain valid.

```cpp
// WRONG: iterator invalidated by push_back
std::vector<int> v{1,2,3};
auto it = v.begin();
v.push_back(4);      // may reallocate
*it = 99;            // UB: it may be dangling

// CORRECT: index instead of iterator
std::vector<int> v2{1,2,3};
std::size_t idx = 0;
v2.push_back(4);
v2[idx] = 99;        // safe

// Erase-remove idiom (correct way to erase by value from vector):
std::vector<int> nums{1, 2, 3, 2, 4, 2};
nums.erase(std::remove(nums.begin(), nums.end(), 2), nums.end());
// nums: {1, 3, 4}

// C++20: erase and erase_if non-member functions
#include <vector>
std::erase(nums, 2);                         // erase all 2s
std::erase_if(nums, [](int x){ return x % 2 == 0; });

// list: safe to erase while iterating
std::list<int> lst{1, 2, 3, 4, 5};
for (auto it = lst.begin(); it != lst.end(); ) {
    if (*it % 2 == 0)
        it = lst.erase(it);   // erase returns next valid iterator
    else
        ++it;
}
```

---

### Q13. What is `std::span` and when should you use it instead of passing a vector by reference?

**Answer:**

`std::span<T>` (C++20) is a non-owning view over a contiguous sequence of elements. It stores a pointer and a size. It does not own the data.

```cpp
#include <span>
#include <vector>
#include <array>

// Instead of this (requires vector, forces contiguous storage assumption):
void process_old(const std::vector<int>& v);

// Use span: works with vector, array, raw arrays — anything contiguous:
void process(std::span<const int> data) {
    for (int x : data) {
        std::cout << x << ' ';
    }
    // Subspan:
    auto first_three = data.first(3);    // span over first 3 elements
    auto last_two    = data.last(2);     // span over last 2 elements
    auto middle      = data.subspan(1, 3); // span(offset=1, count=3)
}

std::vector<int> v{1,2,3,4,5};
process(v);                    // works

std::array<int,5> arr{1,2,3,4,5};
process(arr);                  // works

int raw[5]{1,2,3,4,5};
process(raw);                  // works

// Dynamic vs static extent:
std::span<int>       dynamic_span{v.data(), v.size()};  // size at runtime
std::span<int, 5>    static_span{raw};                  // size at compile time
```

**Why prefer `span` over `const vector&`:**
- More generic — accepts any contiguous range.
- Avoids artificial dependency on `vector`.
- Zero overhead — no copy, no allocation.
- Clearly communicates "non-owning view."

**Warning:** A span does NOT keep its data alive. If the underlying container is destroyed, the span is dangling.

---

## Tier 3 — Advanced

### Q14. Implement the erase-remove idiom and explain why a naive erase loop is O(n²).

**Answer:**

A naive loop that erases elements one by one is O(n²) because each erase shifts all subsequent elements left by one position:

```cpp
// NAIVE O(n²) — DO NOT USE in performance-critical code
std::vector<int> v{1, 2, 3, 2, 4, 2, 5};
for (auto it = v.begin(); it != v.end(); ) {
    if (*it == 2)
        it = v.erase(it);   // O(n) each time: shifts remaining elements
    else
        ++it;
}
// Total: O(n) erase calls, each O(n) shift = O(n²)
```

The **erase-remove idiom** is O(n):

```cpp
#include <algorithm>
#include <vector>

std::vector<int> v{1, 2, 3, 2, 4, 2, 5};

// Step 1: std::remove moves non-matching elements to the front (single pass, O(n))
//         Returns iterator to the new logical end
auto new_end = std::remove(v.begin(), v.end(), 2);
// v is now: {1, 3, 4, 5, ?, ?, ?}  (? = unspecified)
// new_end points to first ?

// Step 2: erase the tail (O(1) amortised for vector)
v.erase(new_end, v.end());
// v: {1, 3, 4, 5}

// One-liner:
v.erase(std::remove(v.begin(), v.end(), 2), v.end());

// remove_if for predicate:
v.erase(std::remove_if(v.begin(), v.end(),
    [](int x){ return x % 2 == 0; }), v.end());

// C++20: std::erase / std::erase_if (cleaner):
std::erase(v, 2);
std::erase_if(v, [](int x){ return x % 2 == 0; });
```

**Why `std::remove` does not actually erase:** `std::remove` only knows about iterators, not the underlying container. It cannot call `erase`. The two-step idiom is therefore necessary.

---

### Q15. How do allocators work and when would you write a custom allocator?

**Answer:**

All STL containers accept an **Allocator** template parameter that controls how memory is obtained and released. The default is `std::allocator<T>` which uses `::operator new` and `::operator delete`.

```cpp
#include <memory>
#include <vector>

// Pool allocator (simplified concept):
template<typename T>
class PoolAllocator {
public:
    using value_type = T;

    PoolAllocator() = default;

    // Required: allocate n objects of type T
    T* allocate(std::size_t n) {
        // In real use, this would draw from a pre-allocated pool
        return static_cast<T*>(::operator new(n * sizeof(T)));
    }

    // Required: return memory to the pool
    void deallocate(T* p, std::size_t) noexcept {
        ::operator delete(p);
    }

    // Rebind (required for some internal uses by containers)
    template<typename U>
    struct rebind { using other = PoolAllocator<U>; };
};

// Use custom allocator:
std::vector<int, PoolAllocator<int>> v;
v.push_back(1);

// Polymorphic Memory Resource (C++17 — preferred modern approach):
#include <memory_resource>

char buffer[1024];
std::pmr::monotonic_buffer_resource pool{buffer, sizeof(buffer)};
std::pmr::vector<int> pmr_v{&pool};
// pmr_v allocates from `buffer` — no heap!
pmr_v.push_back(42);
```

**When to write a custom allocator:**
1. **Performance:** Arena/pool allocators eliminate per-object malloc overhead in hot loops.
2. **Debugging:** Track all allocations for a container (instrumented allocator).
3. **Special memory:** Shared memory, GPU memory, NUMA-aware allocation.
4. **Bounded allocation:** Embedded systems where heap is unavailable.

In modern C++, prefer `std::pmr` (polymorphic memory resources) over writing full allocators from scratch — they are composable and support runtime polymorphism.

---

### Q16. How does `std::lower_bound` work and what is its complexity for `std::map`?

**Answer:**

`std::lower_bound` finds the first element that is not less than a value. It requires a sorted/partitioned range.

- On random-access iterators: O(log n) comparisons, O(log n) total.
- On bidirectional iterators (e.g., `std::map::iterator`): O(log n) comparisons, but O(log n) iterator increments — each increment is O(1), so total is O(log n).

```cpp
#include <algorithm>
#include <map>
#include <vector>

// On vector (random access): O(log n)
std::vector<int> v{1, 3, 5, 7, 9};
auto it = std::lower_bound(v.begin(), v.end(), 5);
// *it == 5

// On map: use the member function, NOT the free function
std::map<int, std::string> m{{1,"a"},{3,"b"},{5,"c"},{7,"d"}};

// WRONG: free function advances bidirectional iterator O(n) times
// auto it2 = std::lower_bound(m.begin(), m.end(), ...); // iterator-based, slower!

// CORRECT: member lower_bound uses the tree structure directly — O(log n)
auto it2 = m.lower_bound(5);  // points to {5,"c"}
auto it3 = m.upper_bound(5);  // points to {7,"d"}

// Range [lower_bound(3), upper_bound(5)) gives all entries with key in [3,5]:
auto range_begin = m.lower_bound(3);
auto range_end   = m.upper_bound(5);
for (auto it = range_begin; it != range_end; ++it)
    std::cout << it->first << ':' << it->second << ' ';
// Output: 3:b 5:c

// equal_range = [lower_bound, upper_bound) pair:
auto [lo, hi] = m.equal_range(5);
```

**Key rule:** Always prefer member `lower_bound`/`upper_bound`/`equal_range` on associative containers. The free-function versions work but are O(n) for `std::map` and `std::set` because they cannot exploit the tree structure.

---

### Q17. Describe `std::copy_if`, `std::count_if`, `std::any_of`, `std::all_of`, and `std::none_of`.

**Answer:**

These are the primary predicate-based query/filter algorithms:

```cpp
#include <algorithm>
#include <vector>
#include <iterator>

std::vector<int> v{1, 2, 3, 4, 5, 6, 7, 8};

// any_of / all_of / none_of: short-circuit on first match
bool has_even = std::any_of(v.begin(), v.end(),
    [](int x){ return x % 2 == 0; });     // true

bool all_positive = std::all_of(v.begin(), v.end(),
    [](int x){ return x > 0; });           // true

bool none_negative = std::none_of(v.begin(), v.end(),
    [](int x){ return x < 0; });           // true

// count_if: how many elements satisfy predicate
auto even_count = std::count_if(v.begin(), v.end(),
    [](int x){ return x % 2 == 0; });     // 4

// copy_if: copy elements matching predicate to output
std::vector<int> evens;
std::copy_if(v.begin(), v.end(), std::back_inserter(evens),
    [](int x){ return x % 2 == 0; });
// evens: {2, 4, 6, 8}

// remove_copy_if: copy elements NOT matching predicate
std::vector<int> odds;
std::remove_copy_if(v.begin(), v.end(), std::back_inserter(odds),
    [](int x){ return x % 2 == 0; });
// odds: {1, 3, 5, 7}

// for_each: apply function to each element (does not transform)
std::for_each(v.begin(), v.end(), [](int& x){ x *= 2; });
// v: {2, 4, 6, 8, 10, 12, 14, 16}
```

All of these are O(n). `any_of`, `all_of`, `none_of` short-circuit — they stop as soon as the result is determined.

---

### Q18. What is the complexity of `std::map::operator[]` vs `find` and when does `[]` cause bugs?

**Answer:**

```cpp
#include <map>
#include <iostream>

std::map<std::string, int> m;

// operator[] behaviour:
// If key exists: returns reference to existing value.
// If key does NOT exist: INSERT a default-constructed value, return reference.

m["alpha"] = 1;
std::cout << m["beta"];   // INSERTS "beta"->0, prints 0. Now m has 2 entries.

// This can silently insert unwanted keys:
void count_words(const std::map<std::string, int>& m, const std::string& key) {
    // WRONG: operator[] on const map is a compile error (would need to insert)
    // m[key];  // ERROR: const map does not support []

    // CORRECT for read-only access:
    auto it = m.find(key);
    if (it != m.end())
        std::cout << it->second;
    else
        std::cout << "not found";
}

// at() throws std::out_of_range if key not present (safer than []):
try {
    int v = m.at("missing");  // throws
} catch (const std::out_of_range&) { /* handle */ }

// Complexity comparison:
// m[key]          O(log n) — same as find + potentially insert
// m.find(key)     O(log n) — no insertion side-effect
// m.count(key)    O(log n) — returns 0 or 1 for map, only useful as bool check
// m.contains(key) O(log n) — C++20, cleanest for membership test

std::map<std::string, int> word_freq;
// Idiomatic word count using []:
for (const auto& word : {"the", "cat", "sat", "on", "the", "mat"})
    word_freq[word]++;   // default-insert 0, then increment — correct here
```

**Key rule:** Never use `operator[]` for read-only lookups on a `map`. Use `find()`, `at()`, or `contains()`. Use `[]` only when default-insert behaviour is intentional (e.g., building frequency maps).

---

### Q19. How does `std::merge`, `std::set_union`, `std::set_intersection`, and `std::set_difference` work?

**Answer:**

All these algorithms require sorted input ranges.

```cpp
#include <algorithm>
#include <vector>
#include <iterator>

std::vector<int> a{1, 3, 5, 7};
std::vector<int> b{2, 3, 6, 7, 8};

// merge: combine two sorted ranges into one sorted range (multiset union)
std::vector<int> merged;
std::merge(a.begin(), a.end(), b.begin(), b.end(),
    std::back_inserter(merged));
// merged: {1, 2, 3, 3, 5, 6, 7, 7, 8} — duplicates preserved

// set_union: elements in a OR b (no duplicates)
std::vector<int> s_union;
std::set_union(a.begin(), a.end(), b.begin(), b.end(),
    std::back_inserter(s_union));
// s_union: {1, 2, 3, 5, 6, 7, 8}

// set_intersection: elements in a AND b
std::vector<int> s_inter;
std::set_intersection(a.begin(), a.end(), b.begin(), b.end(),
    std::back_inserter(s_inter));
// s_inter: {3, 7}

// set_difference: elements in a but NOT in b
std::vector<int> s_diff;
std::set_difference(a.begin(), a.end(), b.begin(), b.end(),
    std::back_inserter(s_diff));
// s_diff: {1, 5}

// set_symmetric_difference: elements in a XOR b (in one but not both)
std::vector<int> s_sym;
std::set_symmetric_difference(a.begin(), a.end(), b.begin(), b.end(),
    std::back_inserter(s_sym));
// s_sym: {1, 2, 5, 6, 8}
```

All these algorithms are O(n + m) where n and m are the sizes of the input ranges.

---

### Q20. How do you choose the right STL container? Give a decision framework.

**Answer:**

```
Need to store a sequence of elements?
|
+-- Fixed size known at compile time? --> std::array<T,N>
|
+-- Need fast random access + cache performance (most cases)?
|   --> std::vector<T>  (default choice)
|
+-- Need O(1) insert/erase at BOTH ends?
|   --> std::deque<T>
|
+-- Need O(1) insert/erase ANYWHERE with stable iterators,
|   and don't need random access?
|   --> std::list<T>  (rarely the right choice due to cache misses)
|
+-- Need singly-linked, minimum overhead?
    --> std::forward_list<T>

Need a key-value map?
|
+-- Need sorted order / range queries (lower_bound, upper_bound)?
|   --> std::map<K,V>
|
+-- Need O(1) average lookup, no ordering needed?
    --> std::unordered_map<K,V>  (remember to reserve())

Need a set of unique keys?
|
+-- Need sorted order / range queries?
|   --> std::set<K>
|
+-- Need O(1) average lookup?
    --> std::unordered_set<K>

Need duplicate keys?
|
+-- Sorted?   --> std::multimap / std::multiset
+-- Hashed?   --> std::unordered_multimap / std::unordered_multiset

Need LIFO?  --> std::stack (wraps deque or vector)
Need FIFO?  --> std::queue (wraps deque)
Need max/min element quickly? --> std::priority_queue (heap over vector)
```

**Practical complexity table:**

| Container | Access | Insert (end) | Insert (middle) | Erase (middle) | Find |
|---|---|---|---|---|---|
| `vector` | O(1) | O(1)* | O(n) | O(n) | O(n) |
| `deque` | O(1) | O(1)* | O(n) | O(n) | O(n) |
| `list` | O(n) | O(1) | O(1)+ | O(1)+ | O(n) |
| `map` | O(log n) | O(log n) | O(log n) | O(log n) | O(log n) |
| `unordered_map` | O(1)~ | O(1)~ | O(1)~ | O(1)~ | O(1)~ |

*amortised, +given iterator, ~average case

---

## Summary Reference

**Iterator categories in one line:**
Input < Output < Forward < Bidirectional < Random Access < Contiguous

**The golden container rules:**
1. Default to `std::vector`. Override only when benchmarks show a problem.
2. Prefer member `find`/`lower_bound` on associative containers over free-function equivalents.
3. Use the erase-remove idiom (or C++20 `std::erase`/`std::erase_if`) to delete from vectors.
4. `operator[]` on `map` inserts — use `find()` for read-only lookups.
5. `std::accumulate` preserves left-to-right order; `std::reduce` does not — only use `reduce` for commutative+associative operations.
6. `std::sort` requires random-access iterators; `std::stable_sort` uses more memory.
7. `std::binary_search` on unsorted ranges is undefined behaviour.
