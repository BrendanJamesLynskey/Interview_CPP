# Concepts and Ranges (C++20)

## Overview

C++20 introduced two major features that change how templates and algorithms are written: **concepts** (constrained generic programming) and **ranges** (a unified, composable view of sequences). Together, they make modern C++ code cleaner, more expressive, and easier to reason about. Both are frequent topics in senior C++ interviews.

---

## Tier 1 — Fundamentals

### Q1. What are concepts and why were they added to C++20?

**Answer:**

**Concepts** are named, compile-time predicates on types. They let you constrain template parameters in a way that:

1. **Documents requirements.** The constraint is part of the API.
2. **Improves error messages.** When a type fails a constraint, the compiler reports "type X does not satisfy Concept Y", not a 200-line SFINAE error.
3. **Enables overloading on constraints.** Pick different implementations based on what a type satisfies.

**Example:**

```cpp
#include <concepts>

template<std::integral T>
T add(T a, T b) { return a + b; }

add(1, 2);       // OK — int satisfies integral
add(1.0, 2.0);   // error: double does not satisfy integral
```

**Before concepts:**

```cpp
template<typename T>
typename std::enable_if<std::is_integral<T>::value, T>::type
add(T a, T b) { return a + b; }
```

Hideously verbose SFINAE. Concepts make this one keyword.

**Key standard concepts:**

- `std::integral<T>`, `std::floating_point<T>`
- `std::same_as<T, U>`, `std::convertible_to<T, U>`
- `std::equality_comparable<T>`
- `std::copyable<T>`, `std::movable<T>`
- `std::invocable<F, Args...>`
- `std::derived_from<T, U>`

### Q2. How do you define your own concept?

**Answer:**

Concepts are defined with the `concept` keyword and a `requires` expression.

```cpp
template<typename T>
concept Addable = requires(T a, T b) {
    { a + b } -> std::convertible_to<T>;
};

template<Addable T>
T sum(T a, T b) { return a + b; }
```

**`requires` clause forms:**

1. **Simple requirements:** expressions that must be valid.
   ```cpp
   requires(T x) { x.size(); }
   ```

2. **Type requirements:** `typename T::value_type;`
3. **Compound requirements:** `{ expr } -> type_constraint;`
4. **Nested requirements:** `requires std::integral<T>;`

**Example — a full concept:**

```cpp
template<typename C>
concept Container = requires(C c) {
    typename C::value_type;
    typename C::iterator;
    { c.begin() } -> std::same_as<typename C::iterator>;
    { c.end() }   -> std::same_as<typename C::iterator>;
    { c.size() }  -> std::convertible_to<size_t>;
};
```

This concept requires any type claiming to be a `Container` to have the typical container interface.

### Q3. What are ranges and what problem do they solve?

**Answer:**

**Ranges** are a generalisation of iterators — a single object representing a sequence. They unify algorithms, allow composition via "views", and eliminate many of the iterator-based idioms.

**Before ranges:**

```cpp
std::vector<int> v = {1, 2, 3, 4, 5};
std::vector<int> squared;
std::transform(v.begin(), v.end(), std::back_inserter(squared),
               [](int x) { return x * x; });

int sum = std::accumulate(squared.begin(), squared.end(), 0);
```

**With ranges:**

```cpp
#include <ranges>

auto v = std::vector{1, 2, 3, 4, 5};
auto sum = std::ranges::fold_left(
    v | std::views::transform([](int x) { return x * x; }),
    0, std::plus{});
```

**Benefits:**

1. **Composition via `|` (pipe operator).** Chain views and algorithms.
2. **Lazy evaluation.** Views don't materialise intermediate collections.
3. **Cleaner syntax.** No iterator pair boilerplate.
4. **Better type safety.** The whole range is one object.

### Q4. What is the difference between a range and a view?

**Answer:**

**Range:** anything you can iterate over — a container, an array, or a view. The standard requires `begin()` and `end()` methods.

**View:** a lightweight, composable "range adapter" that lazily transforms another range. Views don't own their elements; they're cheap to copy.

**Examples of views:**

- `std::views::filter` — only elements matching a predicate.
- `std::views::transform` — apply a function to each element.
- `std::views::take(N)` — first N elements.
- `std::views::drop(N)` — skip first N.
- `std::views::reverse` — reverse iteration.
- `std::views::iota(start, end)` — integer range.
- `std::views::zip` (C++23) — zip multiple ranges.

**Example — chaining views:**

```cpp
auto result = v
    | std::views::filter([](int x) { return x > 0; })
    | std::views::transform([](int x) { return x * 2; })
    | std::views::take(5);
```

This creates a lazy pipeline: filter → transform → take 5. No intermediate vectors; each element flows through the pipeline as it's needed.

**Materialisation:**

To get a concrete container, use `std::ranges::to` (C++23) or manual copying:

```cpp
auto vec = std::ranges::to<std::vector>(result);
```

### Q5. How do concepts improve error messages?

**Answer:**

Consider:

```cpp
template<typename T>
T add(T a, T b) { return a + b; }

struct Foo {};
add(Foo{}, Foo{});  // T = Foo, + is undefined
```

**Error (pre-concepts):**

```
error: no match for 'operator+' (operand types are 'Foo' and 'Foo')
  return a + b;
         ^~~~
In substituted template ... (thousand lines follow)
```

**With concepts:**

```cpp
template<typename T>
concept Addable = requires(T a, T b) { { a + b } -> std::same_as<T>; };

template<Addable T>
T add(T a, T b) { return a + b; }

add(Foo{}, Foo{});
```

**Error:**

```
error: constraint not satisfied: Foo is not Addable
```

Clear and immediate. The compiler doesn't instantiate the body, so you don't see errors from inside the implementation.

---

## Tier 2 — Intermediate

### Q6. Explain the `requires` clause vs. `requires` expression.

**Answer:**

These are two different but related syntactic constructs:

**`requires` clause:** constrains a template parameter.

```cpp
template<typename T>
requires std::integral<T>
T add(T a, T b) { return a + b; }
```

Equivalent to:

```cpp
template<std::integral T>
T add(T a, T b) { return a + b; }
```

**`requires` expression:** an expression that evaluates to `true` or `false` at compile time, based on whether certain statements are valid.

```cpp
template<typename T>
concept Printable = requires(T x) {
    std::cout << x;  // must be valid
};
```

**Combined:**

```cpp
template<typename T>
requires requires(T x) { x.size(); }
auto get_size(T x) { return x.size(); }
```

The outer `requires` is a clause; the inner `requires` is an expression. Ugly but valid.

### Q7. What is the "subsumption" rule for concepts?

**Answer:**

When multiple overloads are constrained, the compiler picks the most *specific* one — the one whose constraints imply the others.

```cpp
template<typename T>
concept Integral = std::is_integral_v<T>;

template<typename T>
concept SignedIntegral = Integral<T> && std::is_signed_v<T>;

void process(Integral auto x) { std::cout << "integer\n"; }
void process(SignedIntegral auto x) { std::cout << "signed int\n"; }

process(5);     // calls process(SignedIntegral auto) — more specific
process(5u);    // calls process(Integral auto) — only this one applies
```

`SignedIntegral` *subsumes* `Integral` because `SignedIntegral<T>` implies `Integral<T>`. The compiler prefers the more specific overload.

**Subtlety:**

Subsumption is textual. Two concepts that are logically equivalent but defined differently may not subsume each other. Compose concepts by reusing them, not rewriting.

### Q8. Explain projection functions in ranges algorithms.

**Answer:**

Many ranges algorithms take an optional **projection** — a function applied to each element before the main operation.

**Without projection:**

```cpp
struct Person { std::string name; int age; };
std::vector<Person> people = {...};

std::sort(people.begin(), people.end(), [](auto& a, auto& b) {
    return a.age < b.age;
});
```

**With projection:**

```cpp
std::ranges::sort(people, {}, &Person::age);
```

The third argument is the comparator (default `<`); the fourth is the projection. Here, the projection extracts `.age` from each element, and the sort compares projected values.

**Pros:**

1. **Concise.** No lambda needed for the common "sort by field" case.
2. **Clearer intent.** "Sort by age" is more readable than a lambda.
3. **Composable with member pointers.** `&Type::field` syntactic sugar.

**More examples:**

```cpp
std::ranges::find(people, "Alice", &Person::name);
std::ranges::max_element(people, {}, &Person::age);
std::ranges::count_if(people, [](int a) { return a > 30; }, &Person::age);
```

### Q9. What is `std::ranges::borrowed_range` and why does it matter?

**Answer:**

A **borrowed range** is one whose iterators remain valid even if the range object is destroyed. A typical example: a `std::string_view` or `std::span` — the range is a view into external storage, not an owner.

**Why it matters:**

Consider:

```cpp
std::ranges::find(std::vector{1, 2, 3}, 2);  // temporary vector
```

The return value of `find` is an iterator into the temporary vector. The temporary is destroyed at the end of the expression. The iterator is now dangling — UB.

**Ranges' solution:** non-borrowed-range algorithms return `std::ranges::dangling` (a sentinel type) instead of an iterator when called on a temporary. Using the dangling value triggers a compile error:

```cpp
auto it = std::ranges::find(std::vector{1, 2, 3}, 2);
// it is std::ranges::dangling
*it;  // compile error
```

Borrowed ranges (like `std::string_view`) opt in via `std::ranges::enable_borrowed_range<T>`:

```cpp
template<>
inline constexpr bool std::ranges::enable_borrowed_range<MyView> = true;
```

### Q10. Explain the "sentinel" generalisation in C++20 iterators.

**Answer:**

**Traditional iterator pairs:** `begin` and `end` are the same type. Usable with `==` to check for end.

**C++20 iterator/sentinel:** `end` can be a DIFFERENT type — a sentinel. The sentinel provides a comparison operator with the iterator but doesn't have to be an iterator itself.

**Why:**

1. **Cheaper end representation.** A sentinel doesn't need to store the full iterator state. For a null-terminated C string, the sentinel is simply "iterator sees `'\0'`" — no position needed.
2. **Infinite ranges.** An infinite range (like `std::views::iota` with no upper bound) uses `std::unreachable_sentinel` — comparing any iterator to it always returns false.
3. **Range-specific optimisations.** Custom sentinel types can encode range-specific conditions.

**Example:**

```cpp
struct CStringIterator { const char *p; /* ... */ };
struct CStringSentinel {};

bool operator==(CStringIterator it, CStringSentinel) {
    return *it.p == '\0';
}

for (auto c : CStringRange{"hello"}) {
    std::cout << c;
}
```

No upfront length computation; iteration stops at NUL.

**Standard sentinels:**

- `std::default_sentinel_t` — generic sentinel used by many range factories.
- `std::unreachable_sentinel_t` — never compares equal to any iterator.

---

## Tier 3 — Advanced

### Q11. How do concepts interact with template specialisation and overload resolution?

**Answer:**

Concepts participate in overload resolution as constraints. When multiple constrained templates match, the compiler picks the most-constrained (subsuming) one.

**Example:**

```cpp
template<typename T>
void serialize(T x);  // unconstrained

template<std::integral T>
void serialize(T x);  // more constrained

template<std::signed_integral T>
void serialize(T x);  // even more constrained

serialize(5);  // calls signed_integral version
serialize(5u); // calls integral version
serialize(3.14); // calls unconstrained version
```

**With specialisation:**

Class template specialisation can use constraints:

```cpp
template<typename T>
struct Serializer { /* default */ };

template<std::integral T>
struct Serializer<T> { /* integer-specific */ };
```

This is effectively partial specialisation by concept.

**Gotcha — ambiguous constraints:**

Two concepts that don't subsume each other create ambiguity:

```cpp
template<Integral T>      void f(T);
template<SignedType T>    void f(T);

f(5);  // ambiguous if neither subsumes the other
```

Resolve by making the constraints explicit (e.g., require both: `Integral && SignedType`).

### Q12. What are "views" internally, and why are they cheap to copy?

**Answer:**

A view is typically a small struct holding references or iterators to an underlying range, plus configuration (e.g., a predicate for filter). Views have `O(1)` copy and move because they don't own data.

**Typical view implementation:**

```cpp
template<std::ranges::range R, std::predicate<std::ranges::range_reference_t<R>> F>
class filter_view : public std::ranges::view_interface<filter_view<R, F>> {
    R range_;
    F pred_;
public:
    filter_view(R range, F pred) : range_(std::move(range)), pred_(std::move(pred)) {}

    auto begin() { /* find first matching element */ }
    auto end() { return std::ranges::end(range_); }
};
```

**Key properties:**

1. **Typically O(1) space.** Holds a copy of the underlying range (often a reference or view itself, not an owned container).
2. **Lazy.** Methods compute on demand.
3. **Copyable.** Cheap to duplicate.

**Why they compose:**

Since views are just small objects with begin/end, you can pass them to other views. `filter(transform(v, f), p)` creates nested views, each with `O(1)` overhead.

**`view_interface`:**

A CRTP base class that provides default implementations of common methods (`size`, `front`, `back`, `empty`, etc.) based on begin/end. Inherit from it to get a full view for free.

### Q13. Explain `std::ranges::fold_left` and the newer ranges algorithms in C++23.

**Answer:**

C++20 shipped ranges but lacked a canonical fold/reduce operation. C++23 fixed this with the `fold_*` family:

```cpp
#include <ranges>

auto v = std::vector{1, 2, 3, 4, 5};
int sum = std::ranges::fold_left(v, 0, std::plus{});  // 15
int product = std::ranges::fold_left(v, 1, std::multiplies{});  // 120
```

**Variants:**

- **`fold_left(r, init, op)`** — left fold with initial value.
- **`fold_right(r, init, op)`** — right fold.
- **`fold_left_first(r, op)`** — uses first element as the initial value, returns `optional<T>`.
- **`fold_left_with_iter(r, init, op)`** — returns fold result + iterator to the end.

**Why `fold_left` matters:**

Before C++23, you used `std::accumulate`, which is not a ranges algorithm (uses iterator pairs). Ranges `fold_left` integrates with views and projections.

**Other C++23 ranges additions:**

- **`views::zip`** — combine multiple ranges into a tuple.
- **`views::enumerate`** — index + value pairs.
- **`views::join_with`** — flatten with a separator.
- **`views::chunk`, `views::slide`** — windowed views.
- **`views::chunk_by`** — group consecutive elements by a predicate.
- **`ranges::to<Container>()`** — materialise a view into a container.

**C++26 and beyond** will likely continue adding composable algorithms.

### Q14. Why might you use concepts instead of type traits (`is_integral_v<T>`)?

**Answer:**

Concepts and type traits both test properties of types, but concepts have advantages:

1. **Cleaner syntax.** `std::integral<T>` vs. `std::is_integral_v<T>`.
2. **First-class support in templates.** `template<Integral T>` is cleaner than SFINAE.
3. **Composable.** Concepts can be combined with `&&`, `||`, `!`.
4. **Subsumption.** Compiler uses concept definitions to rank overloads.
5. **Better errors.** "Not Integral" vs. mangled SFINAE diagnostics.

**When to prefer type traits:**

1. **Non-template contexts.** `if constexpr (std::is_integral_v<T>)` inside a template body.
2. **Metaprogramming.** Traits are values; concepts are declarations.
3. **Compatibility with older code.** Pre-C++20 codebases.

**Relationship:**

Most concepts are defined in terms of type traits:

```cpp
template<typename T>
concept integral = std::is_integral_v<T>;
```

The concept is a thin wrapper around the trait, offering the template-constraint syntax.

### Q15. What is the "forwarding reference" in ranges, and why does it matter?

**Answer:**

Ranges algorithms often take ranges by forwarding reference:

```cpp
template<std::ranges::range R>
auto process(R&& range);
```

`R&&` is a forwarding reference — it binds to lvalues (preserving their lvalue-ness) or rvalues (preserving their rvalue-ness).

**Why:**

1. **Accept anything.** Works with containers, views, temporary vectors, etc.
2. **Avoid unnecessary copies.** If `range` is an lvalue, `R` deduces as `std::vector<int>&`; no copy.
3. **Enable move-only views.** Some views (like `views::filter` with a move-only lambda) can only be moved, not copied.

**Gotcha with temporaries:**

```cpp
auto result = std::ranges::find(std::vector{1, 2, 3}, 2);
```

The temporary vector is moved into the algorithm. But the iterator returned would dangle. Ranges handle this via the `dangling` sentinel for non-borrowed ranges.

**Forwarding in user-defined algorithms:**

```cpp
template<std::ranges::input_range R>
auto count_evens(R&& range) {
    return std::ranges::count_if(
        std::forward<R>(range),
        [](int x) { return x % 2 == 0; });
}
```

`std::forward<R>` preserves the value category, passing lvalues as lvalues and rvalues as rvalues.

---

## Interview Tips

- **Concepts are trendy.** Senior C++ interviews often ask about them, especially for library code or modern codebases.
- **Ranges will dominate.** C++23 and later make ranges the primary way to express sequences. Know the common views and how to compose them.
- **Contrast with older idioms.** Show you understand why SFINAE and explicit iterator pairs were replaced.
- **Mention compile times.** Heavy use of concepts and ranges can slow builds. Modern compilers are improving.
- **Real-world usage.** Not all codebases have adopted C++20 yet. Embedded and older codebases often stick to C++11/14. Know what's portable.

Concepts and ranges represent a maturation of C++ templates — from arcane metaprogramming to a genuinely usable generic programming system. Understanding them is essential for modern C++ work.
