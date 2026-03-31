// Challenge 02: Lambda Expression Patterns
//
// Demonstrates and tests a range of lambda idioms:
//   1. Capture modes (value, reference, mixed, move)
//   2. Mutable lambdas and stateful closures
//   3. Generic lambdas (auto parameters)
//   4. C++20 template lambdas
//   5. IIFE (immediately invoked function expression)
//   6. Higher-order functions (map, filter, reduce)
//   7. Recursive lambdas (std::function and Y-combinator)
//   8. Overloaded visitor for std::variant
//   9. Lambdas with STL algorithms
//  10. Returning lambdas from functions
//
// Compile: g++ -std=c++20 -Wall -Wextra -o challenge_02 challenge_02_lambda_patterns.cpp
// Run:     ./challenge_02

#include <iostream>
#include <cassert>
#include <vector>
#include <string>
#include <functional>
#include <algorithm>
#include <numeric>
#include <variant>
#include <memory>
#include <map>

// ============================================================
// 1. Capture modes
// ============================================================

static void demo_capture_modes() {
    std::cout << "[1] Capture modes\n";

    int a = 10, b = 20;

    // Capture by value (copies at definition time)
    auto by_val = [a, b] { return a + b; };
    a = 99;  // does not affect by_val
    assert(by_val() == 30);

    // Capture by reference
    int counter = 0;
    auto inc = [&counter] { ++counter; };
    inc(); inc(); inc();
    assert(counter == 3);

    // Mixed capture: all by value except ref to specific var
    int x = 5, y = 10;
    auto mixed = [=, &y] { y += x; };  // x by value, y by reference
    x = 99;
    mixed();
    assert(y == 15);  // y += 5 (original x)

    // Generalised capture (C++14): move a unique_ptr into the lambda
    auto uptr = std::make_unique<int>(42);
    auto owns = [p = std::move(uptr)] { return *p; };
    assert(uptr == nullptr);   // ownership transferred
    assert(owns() == 42);

    // [*this] captures a copy of the enclosing object (demonstrated via struct)
    struct Widget {
        int val = 7;
        auto get_fn() const {
            return [*this] { return val; };  // captures copy
        }
    };
    Widget w;
    auto fn = w.get_fn();
    w.val = 999;
    assert(fn() == 7);   // captured the original value

    std::cout << "  PASS\n";
}

// ============================================================
// 2. Mutable lambdas
// ============================================================

static void demo_mutable() {
    std::cout << "[2] Mutable lambdas\n";

    // Without mutable: captured copies are const
    int n = 0;
    auto counter = [n]() mutable -> int { return ++n; };  // n is a local copy
    assert(counter() == 1);
    assert(counter() == 2);
    assert(counter() == 3);
    assert(n == 0);   // original n unchanged

    // Factory: returns stateful counter lambda
    auto make_counter = [](int start, int step) {
        return [val = start, step]() mutable -> int {
            int result = val;
            val += step;
            return result;
        };
    };

    auto evens = make_counter(0, 2);
    assert(evens() == 0);
    assert(evens() == 2);
    assert(evens() == 4);

    auto odds = make_counter(1, 2);
    assert(odds() == 1);
    assert(odds() == 3);

    std::cout << "  PASS\n";
}

// ============================================================
// 3. Generic lambdas (C++14)
// ============================================================

static void demo_generic_lambdas() {
    std::cout << "[3] Generic lambdas\n";

    // auto parameter -> templated operator()
    auto print = [](const auto& x) { std::cout << "  " << x << '\n'; };
    print(42);
    print("hello");
    print(3.14);

    // Generic transform
    auto double_it = [](auto x) { return x + x; };
    assert(double_it(5)   == 10);
    assert(double_it(std::string("ab")) == "abab");

    // Multiple auto params
    auto max_val = [](auto a, auto b) { return a > b ? a : b; };
    assert(max_val(3, 5) == 5);
    assert(max_val(std::string("apple"), std::string("banana")) == "banana");

    // Generic lambda with STL
    std::vector<int>         ints = {3, 1, 4, 1, 5};
    std::vector<std::string> strs = {"banana", "apple", "cherry"};

    auto sort_generic = [](auto& container) { std::sort(container.begin(), container.end()); };
    sort_generic(ints);
    sort_generic(strs);

    assert(ints[0] == 1 && ints[4] == 5);
    assert(strs[0] == "apple");

    std::cout << "  PASS\n";
}

// ============================================================
// 4. C++20 template lambdas
// ============================================================

static void demo_template_lambdas() {
    std::cout << "[4] C++20 template lambdas\n";

    // Explicit template parameter: both args must be same type
    auto add_same = []<typename T>(T a, T b) { return a + b; };
    assert(add_same(1, 2) == 3);
    assert(add_same(1.5, 2.5) == 4.0);
    // add_same(1, 2.0) would fail: int and double are different

    // Template lambda with concept constraint
    auto sum_range = []<typename Range>(const Range& r) {
        using T = typename Range::value_type;
        return std::accumulate(r.begin(), r.end(), T{});
    };

    std::vector<int>    vi = {1, 2, 3, 4, 5};
    std::vector<double> vd = {1.1, 2.2, 3.3};
    assert(sum_range(vi) == 15);
    assert(sum_range(vd) > 6.5);

    // Non-type template parameter
    auto get_nth = []<std::size_t N>(const auto& arr) -> const auto& {
        return arr[N];
    };
    int arr[] = {10, 20, 30};
    assert((get_nth.operator()<1>(arr)) == 20);

    std::cout << "  PASS\n";
}

// ============================================================
// 5. IIFE (Immediately Invoked Function Expression)
// ============================================================

static void demo_iife() {
    std::cout << "[5] IIFE\n";

    // Initialise a const with complex conditional logic
    const int result = [&]() -> int {
        int x = 5;
        if (x > 3) return x * 2;
        return x;
    }();
    assert(result == 10);

    // Complex const initialisation in class-like context
    const std::string greeting = [](bool formal) -> std::string {
        if (formal) return "Good day";
        return "Hi";
    }(false);
    assert(greeting == "Hi");

    // IIFE to limit scope of temporaries
    std::vector<int> sorted_unique = []{
        std::vector<int> v = {3, 1, 4, 1, 5, 9, 2, 6, 5};
        std::sort(v.begin(), v.end());
        v.erase(std::unique(v.begin(), v.end()), v.end());
        return v;
    }();
    assert((sorted_unique == std::vector<int>{1, 2, 3, 4, 5, 6, 9}));

    std::cout << "  PASS\n";
}

// ============================================================
// 6. Higher-order functions
// ============================================================

// map: apply f to each element, return new vector
template<typename T, typename F>
auto map(const std::vector<T>& v, F f) {
    using R = decltype(f(v[0]));
    std::vector<R> result;
    result.reserve(v.size());
    for (const auto& x : v) result.push_back(f(x));
    return result;
}

// filter: keep elements satisfying predicate
template<typename T, typename Pred>
std::vector<T> filter(const std::vector<T>& v, Pred pred) {
    std::vector<T> result;
    std::copy_if(v.begin(), v.end(), std::back_inserter(result), pred);
    return result;
}

// reduce: fold with initial value
template<typename T, typename R, typename F>
R reduce(const std::vector<T>& v, R init, F f) {
    return std::accumulate(v.begin(), v.end(), init, f);
}

// compose: f(g(x))
template<typename F, typename G>
auto compose(F f, G g) {
    return [f, g](auto x) { return f(g(x)); };
}

static void demo_higher_order() {
    std::cout << "[6] Higher-order functions\n";

    std::vector<int> nums = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10};

    // Map: square each element
    auto squares = map(nums, [](int x) { return x * x; });
    assert(squares[0] == 1 && squares[9] == 100);

    // Filter: keep even numbers
    auto evens = filter(nums, [](int x) { return x % 2 == 0; });
    assert((evens == std::vector<int>{2, 4, 6, 8, 10}));

    // Reduce: sum
    int total = reduce(nums, 0, [](int acc, int x) { return acc + x; });
    assert(total == 55);

    // Compose: square then add one
    auto sq_plus_one = compose([](int x){ return x + 1; }, [](int x){ return x * x; });
    assert(sq_plus_one(4) == 17);   // 4*4 + 1

    // Pipeline: even squares
    auto even_squares_sum = reduce(
        map(filter(nums, [](int x){ return x % 2 == 0; }),
            [](int x){ return x * x; }),
        0,
        std::plus<int>{}
    );
    assert(even_squares_sum == 4 + 16 + 36 + 64 + 100);

    std::cout << "  PASS\n";
}

// ============================================================
// 7. Recursive lambdas
// ============================================================

// Y-combinator: allows recursive generic lambdas without std::function
template<typename F>
struct YCombinator {
    F f;
    template<typename... Args>
    decltype(auto) operator()(Args&&... args) const {
        return f(*this, std::forward<Args>(args)...);
    }
};
template<typename F>
YCombinator(F) -> YCombinator<F>;

static void demo_recursive_lambdas() {
    std::cout << "[7] Recursive lambdas\n";

    // Option 1: std::function (easy, but heap allocation + virtual dispatch)
    std::function<int(int)> fib_fn = [&fib_fn](int n) -> int {
        return n <= 1 ? n : fib_fn(n-1) + fib_fn(n-2);
    };
    assert(fib_fn(10) == 55);

    // Option 2: pass self as parameter (zero overhead)
    auto fib_self = [](auto& self, int n) -> int {
        return n <= 1 ? n : self(self, n-1) + self(self, n-2);
    };
    assert(fib_self(fib_self, 10) == 55);

    // Option 3: Y-combinator (zero overhead, clean call site)
    auto fib = YCombinator{[](auto& self, int n) -> int {
        return n <= 1 ? n : self(n-1) + self(n-2);
    }};
    assert(fib(10) == 55);

    // Recursive lambda: flatten nested vectors
    auto flatten = YCombinator{[](auto& self, const std::vector<int>& nested) {
        // simplified: just sum all elements recursively
        int total = 0;
        for (int x : nested) total += x;
        (void)self;
        return total;
    }};
    assert(flatten(std::vector<int>{1,2,3,4,5}) == 15);

    std::cout << "  PASS\n";
}

// ============================================================
// 8. Overloaded visitor for std::variant
// ============================================================

template<typename... Ts>
struct Overloaded : Ts... {
    using Ts::operator()...;
};
template<typename... Ts>
Overloaded(Ts...) -> Overloaded<Ts...>;

static void demo_variant_visitor() {
    std::cout << "[8] std::variant overloaded visitor\n";

    using Value = std::variant<int, double, std::string>;

    auto describe = Overloaded{
        [](int i)              { return std::string("int:") + std::to_string(i); },
        [](double d)           { return std::string("double:") + std::to_string(d); },
        [](const std::string&s){ return std::string("string:") + s; },
    };

    Value v1 = 42;
    Value v2 = 3.14;
    Value v3 = std::string("hello");

    assert(std::visit(describe, v1) == "int:42");
    assert(std::visit(describe, v2).substr(0, 7) == "double:");
    assert(std::visit(describe, v3) == "string:hello");

    // Visitor that extracts a numeric representation
    auto to_double = Overloaded{
        [](int i)              { return static_cast<double>(i); },
        [](double d)           { return d; },
        [](const std::string&) { return 0.0; },
    };

    assert(std::visit(to_double, v1) == 42.0);
    assert(std::visit(to_double, v2) == 3.14);

    std::cout << "  PASS\n";
}

// ============================================================
// 9. Lambdas with STL algorithms
// ============================================================

static void demo_stl_algorithms() {
    std::cout << "[9] Lambdas with STL algorithms\n";

    // sort with custom comparator
    std::vector<std::string> words = {"banana", "apple", "cherry", "date"};
    std::sort(words.begin(), words.end(),
        [](const std::string& a, const std::string& b) {
            return a.size() < b.size();  // ascending by length
        });
    assert(words[0] == "date" || words[0] == "apple");

    // find_if
    std::vector<int> nums = {1, 3, 5, 4, 7};
    auto it = std::find_if(nums.begin(), nums.end(),
        [](int x) { return x % 2 == 0; });
    assert(it != nums.end() && *it == 4);

    // count_if
    int odds = std::count_if(nums.begin(), nums.end(),
        [](int x){ return x % 2 != 0; });
    assert(odds == 4);

    // transform_reduce (C++17)
    std::vector<int> a = {1, 2, 3};
    std::vector<int> b = {4, 5, 6};
    int dot = std::transform_reduce(a.begin(), a.end(), b.begin(), 0,
        std::plus<int>{},
        std::multiplies<int>{});
    assert(dot == 1*4 + 2*5 + 3*6);  // 32

    // partition
    std::vector<int> v = {1, 2, 3, 4, 5, 6};
    auto mid = std::partition(v.begin(), v.end(), [](int x){ return x % 2 == 0; });
    // All even numbers before mid, odd after
    for (auto it2 = v.begin(); it2 != mid; ++it2) assert(*it2 % 2 == 0);

    std::cout << "  PASS\n";
}

// ============================================================
// 10. Returning lambdas from functions
// ============================================================

// Returning a lambda: must use auto return type (C++14)
auto make_adder(int n) {
    return [n](int x) { return x + n; };
}

// Returning a stateful predicate
auto make_range_checker(int lo, int hi) {
    return [lo, hi](int x) { return x >= lo && x <= hi; };
}

// Returning a memoised function (cache in closure)
auto make_memoised_fib() {
    // Shared state via shared_ptr (captured by value)
    auto cache = std::make_shared<std::map<int,int>>();
    // Cannot use a simple recursive lambda easily here, so use std::function
    auto fib_ptr = std::make_shared<std::function<int(int)>>();
    *fib_ptr = [cache, fib_ptr](int n) -> int {
        if (n <= 1) return n;
        auto it = cache->find(n);
        if (it != cache->end()) return it->second;
        int result = (*fib_ptr)(n-1) + (*fib_ptr)(n-2);
        (*cache)[n] = result;
        return result;
    };
    return *fib_ptr;
}

static void demo_returning_lambdas() {
    std::cout << "[10] Returning lambdas from functions\n";

    auto add5 = make_adder(5);
    assert(add5(10) == 15);
    assert(add5(-3) == 2);

    auto in_range = make_range_checker(1, 10);
    assert( in_range(5));
    assert(!in_range(0));
    assert(!in_range(11));

    auto mfib = make_memoised_fib();
    assert(mfib(10) == 55);
    assert(mfib(20) == 6765);  // cached, fast

    std::cout << "  PASS\n";
}

// ============================================================
// main
// ============================================================

int main() {
    std::cout << "=== Lambda Expression Patterns ===\n\n";

    demo_capture_modes();
    demo_mutable();
    demo_generic_lambdas();
    demo_template_lambdas();
    demo_iife();
    demo_higher_order();
    demo_recursive_lambdas();
    demo_variant_visitor();
    demo_stl_algorithms();
    demo_returning_lambdas();

    std::cout << "\nAll demos passed.\n";
    return 0;
}
