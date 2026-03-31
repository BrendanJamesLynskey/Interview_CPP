// Challenge 03: CRTP Patterns
//
// Demonstrates the Curiously Recurring Template Pattern (CRTP) for:
//   1. Static polymorphism (clone, draw, area) — no vtable
//   2. Comparison operators mixin (Comparable<Derived>)
//   3. Clone mixin (Cloneable<Derived>)
//   4. Stringifiable mixin (Printable<Derived>)
//   5. Counter mixin — counting instances of each derived type
//   6. Enable shared_from_this-like CRTP
//   7. Policy-based design combining multiple CRTP mixins
//   8. Benchmark: CRTP vs virtual dispatch
//
// Compile: g++ -std=c++20 -Wall -Wextra -O2 -o challenge_03 challenge_03_crtp_patterns.cpp
// Run:     ./challenge_03

#include <iostream>
#include <cassert>
#include <string>
#include <vector>
#include <memory>
#include <sstream>
#include <algorithm>
#include <chrono>
#include <numeric>
#include <type_traits>

// ============================================================
// 1. Static polymorphism: Shape hierarchy without virtual
// ============================================================

// CRTP base: calls Derived::area_impl() and Derived::name_impl()
template<typename Derived>
class Shape {
public:
    double area() const {
        return static_cast<const Derived*>(this)->area_impl();
    }
    std::string name() const {
        return static_cast<const Derived*>(this)->name_impl();
    }
    void describe() const {
        std::cout << "  " << name() << ": area=" << area() << '\n';
    }
};

class Circle : public Shape<Circle> {
public:
    double r;
    explicit Circle(double radius) : r(radius) {}
    double      area_impl() const { return 3.14159265358979 * r * r; }
    std::string name_impl() const { return "Circle(r=" + std::to_string(r) + ")"; }
};

class Rectangle : public Shape<Rectangle> {
public:
    double w, h;
    Rectangle(double width, double height) : w(width), h(height) {}
    double      area_impl() const { return w * h; }
    std::string name_impl() const { return "Rect(" + std::to_string(w) + "x" + std::to_string(h) + ")"; }
};

class Triangle : public Shape<Triangle> {
public:
    double base, height;
    Triangle(double b, double h) : base(b), height(h) {}
    double      area_impl() const { return 0.5 * base * height; }
    std::string name_impl() const { return "Tri(b=" + std::to_string(base) + ")"; }
};

// Generic algorithm that works with ANY Shape<Derived> via template
template<typename S>
void print_area(const Shape<S>& shape) {
    shape.describe();
}

// ============================================================
// 2. Comparable<Derived> — operators from a single less_than
// ============================================================

template<typename Derived>
struct Comparable {
    bool operator< (const Derived& o) const { return self().less_than(o); }
    bool operator> (const Derived& o) const { return o < self(); }
    bool operator==(const Derived& o) const { return !self().less_than(o) && !o.less_than(self()); }
    bool operator!=(const Derived& o) const { return !(self() == o); }
    bool operator<=(const Derived& o) const { return !(self() > o); }
    bool operator>=(const Derived& o) const { return !(self() < o); }
private:
    const Derived& self() const { return *static_cast<const Derived*>(this); }
};

struct Temperature : Comparable<Temperature> {
    double celsius;
    explicit Temperature(double c) : celsius(c) {}
    bool less_than(const Temperature& o) const { return celsius < o.celsius; }
};

struct Priority : Comparable<Priority> {
    int level;
    explicit Priority(int l) : level(l) {}
    bool less_than(const Priority& o) const { return level < o.level; }
};

// ============================================================
// 3. Cloneable<Derived> — provides a virtual-free clone()
// ============================================================

template<typename Derived>
struct Cloneable {
    Derived clone() const {
        return *static_cast<const Derived*>(this);
    }
    // Also provide a unique_ptr version for heap allocation
    std::unique_ptr<Derived> clone_heap() const {
        return std::make_unique<Derived>(*static_cast<const Derived*>(this));
    }
};

struct Config : Cloneable<Config> {
    std::string server;
    int port;
    Config(std::string s, int p) : server(std::move(s)), port(p) {}
};

// ============================================================
// 4. Printable<Derived> — to_string from describe()
// ============================================================

template<typename Derived>
struct Printable {
    std::string to_string() const {
        std::ostringstream oss;
        static_cast<const Derived*>(this)->describe(oss);
        return oss.str();
    }
    friend std::ostream& operator<<(std::ostream& os, const Derived& d) {
        d.describe(os);
        return os;
    }
};

struct Point3D : Printable<Point3D> {
    double x, y, z;
    Point3D(double x, double y, double z) : x(x), y(y), z(z) {}
    void describe(std::ostream& os) const {
        os << "Point3D(" << x << ", " << y << ", " << z << ")";
    }
};

// ============================================================
// 5. Counter<Derived> — counts live instances of each derived type
// ============================================================

template<typename Derived>
class Counter {
public:
    Counter()              { ++count_; }
    Counter(const Counter&) { ++count_; }
    Counter(Counter&&) noexcept { ++count_; }
    ~Counter()             { --count_; }

    static long long instance_count() { return count_; }

private:
    static long long count_;
};

template<typename Derived>
long long Counter<Derived>::count_ = 0;

struct Widget : Counter<Widget> {
    int id;
    explicit Widget(int i) : id(i) {}
};

struct Gadget : Counter<Gadget> {
    std::string name;
    explicit Gadget(std::string n) : name(std::move(n)) {}
};

// ============================================================
// 6. Policy-based design: combine CRTP mixins
// ============================================================

// A logged numeric type: combines Comparable, Printable, Counter
template<typename T>
class LoggedValue
    : public Comparable<LoggedValue<T>>
    , public Printable<LoggedValue<T>>
    , public Counter<LoggedValue<T>>
{
public:
    T value;
    explicit LoggedValue(T v) : value(v) {}

    // Required by Comparable<Derived>
    bool less_than(const LoggedValue& o) const { return value < o.value; }

    // Required by Printable<Derived>
    void describe(std::ostream& os) const { os << "Logged(" << value << ")"; }
};

using LInt = LoggedValue<int>;

// ============================================================
// 7. CRTP for RAII guards with custom cleanup
// ============================================================

template<typename Derived>
class ScopedResource {
public:
    ScopedResource()  { static_cast<Derived*>(this)->acquire(); }
    ~ScopedResource() { static_cast<Derived*>(this)->release(); }

    // Non-copyable, moveable
    ScopedResource(const ScopedResource&)            = delete;
    ScopedResource& operator=(const ScopedResource&) = delete;
    ScopedResource(ScopedResource&&) noexcept        = default;
};

struct LogGuard : ScopedResource<LogGuard> {
    std::string tag;
    explicit LogGuard(std::string t) : tag(std::move(t)) { acquire(); }
    void acquire() { std::cout << "  [LogGuard] enter: " << tag << '\n'; }
    void release() { std::cout << "  [LogGuard] exit:  " << tag << '\n'; }
};

// ============================================================
// 8. Performance comparison: CRTP vs virtual dispatch
// ============================================================

// Virtual version of Shape
struct VShape {
    virtual double area() const = 0;
    virtual ~VShape() = default;
};
struct VCircle : VShape {
    double r;
    explicit VCircle(double radius) : r(radius) {}
    double area() const override { return 3.14159265 * r * r; }
};

template<std::size_t N = 10'000'000>
void benchmark() {
    std::cout << "\n[Benchmark] N=" << N << " iterations\n";

    // CRTP
    std::vector<Circle> crtp_shapes;
    crtp_shapes.reserve(N);
    for (std::size_t i = 0; i < N; ++i) crtp_shapes.emplace_back(1.0 + i * 1e-9);

    auto t0 = std::chrono::high_resolution_clock::now();
    double sum1 = 0;
    for (const auto& s : crtp_shapes) sum1 += s.area();
    auto t1 = std::chrono::high_resolution_clock::now();

    // Virtual
    std::vector<std::unique_ptr<VShape>> virt_shapes;
    virt_shapes.reserve(N);
    for (std::size_t i = 0; i < N; ++i) virt_shapes.push_back(std::make_unique<VCircle>(1.0 + i * 1e-9));

    auto t2 = std::chrono::high_resolution_clock::now();
    double sum2 = 0;
    for (const auto& p : virt_shapes) sum2 += p->area();
    auto t3 = std::chrono::high_resolution_clock::now();

    auto crtp_ms = std::chrono::duration_cast<std::chrono::milliseconds>(t1 - t0).count();
    auto virt_ms = std::chrono::duration_cast<std::chrono::milliseconds>(t3 - t2).count();

    std::cout << "  CRTP:    " << crtp_ms << " ms (sum=" << (long long)sum1 << ")\n";
    std::cout << "  Virtual: " << virt_ms << " ms (sum=" << (long long)sum2 << ")\n";
    std::cout << "  (Virtual includes heap allocation overhead in this benchmark)\n";
}

// ============================================================
// Tests
// ============================================================

static void test_static_polymorphism() {
    std::cout << "[1] Static polymorphism\n";

    Circle    c(5.0);
    Rectangle r(4.0, 3.0);
    Triangle  t(6.0, 4.0);

    assert(std::abs(c.area() - 78.54) < 0.01);
    assert(r.area() == 12.0);
    assert(t.area() == 12.0);

    print_area(c);
    print_area(r);
    print_area(t);
    std::cout << "  PASS\n";
}

static void test_comparable() {
    std::cout << "[2] Comparable mixin\n";

    Temperature cold(0.0), warm(20.0), hot(37.0);
    assert(cold < warm);
    assert(hot  > warm);
    assert(warm == Temperature(20.0));
    assert(cold != warm);
    assert(cold <= cold);
    assert(hot  >= warm);

    std::vector<Temperature> temps = {hot, cold, warm};
    std::sort(temps.begin(), temps.end());
    assert(temps[0].celsius == 0.0 && temps[2].celsius == 37.0);

    Priority low(1), high(5);
    assert(low < high);
    assert(high > low);
    std::cout << "  PASS\n";
}

static void test_cloneable() {
    std::cout << "[3] Cloneable mixin\n";

    Config original("example.com", 8080);
    Config copy = original.clone();
    copy.port = 9090;

    assert(original.port == 8080);  // original unchanged
    assert(copy.port == 9090);

    auto heap_copy = original.clone_heap();
    heap_copy->server = "other.com";
    assert(original.server == "example.com");
    std::cout << "  PASS\n";
}

static void test_printable() {
    std::cout << "[4] Printable mixin\n";

    Point3D p(1.0, 2.0, 3.0);
    std::string s = p.to_string();
    assert(s.find("Point3D") != std::string::npos);
    std::cout << "  " << p << '\n';
    std::cout << "  PASS\n";
}

static void test_counter() {
    std::cout << "[5] Counter mixin\n";

    assert(Widget::instance_count() == 0);
    {
        Widget a(1), b(2);
        assert(Widget::instance_count() == 2);
        Widget c = a;
        assert(Widget::instance_count() == 3);
    }
    assert(Widget::instance_count() == 0);

    assert(Gadget::instance_count() == 0);
    { Gadget g("foo"); assert(Gadget::instance_count() == 1); }
    assert(Gadget::instance_count() == 0);

    // Widget and Gadget have INDEPENDENT counters
    Widget w1(99);
    Gadget g1("bar");
    assert(Widget::instance_count() == 1);
    assert(Gadget::instance_count() == 1);
    std::cout << "  PASS\n";
}

static void test_policy_based() {
    std::cout << "[6] Policy-based (multiple CRTP mixins)\n";

    LInt a(10), b(20), c(10);
    assert(a < b);
    assert(b > a);
    assert(a == c);
    assert(a != b);

    std::cout << "  " << a << " " << b << '\n';

    assert(LInt::instance_count() == 3);
    {
        LInt temp(5);
        assert(LInt::instance_count() == 4);
    }
    assert(LInt::instance_count() == 3);
    std::cout << "  PASS\n";
}

static void test_scoped_resource() {
    std::cout << "[7] CRTP RAII guard\n";
    {
        LogGuard g("test_scope");
    }  // release called here
    std::cout << "  PASS\n";
}

int main() {
    std::cout << "=== CRTP Patterns ===\n\n";

    test_static_polymorphism();
    test_comparable();
    test_cloneable();
    test_printable();
    test_counter();
    test_policy_based();
    test_scoped_resource();

    benchmark<1'000'000>();

    std::cout << "\nAll tests passed.\n";
    return 0;
}
