# Design Patterns in Modern C++

## Overview

Design patterns solve recurring object-oriented design problems. In C++, patterns are often implemented differently from their GoF descriptions: modern C++ features (lambdas, smart pointers, `std::variant`, templates) frequently replace inheritance hierarchies with cleaner, zero-overhead alternatives. This file covers the most interview-relevant patterns with idiomatic C++ implementations.

---

## Tier 1 — Fundamentals

### Q1. How do you implement a thread-safe Singleton in C++?

**Answer:**

The Meyers Singleton (function-local static) is the canonical modern C++ answer. Since C++11, the standard guarantees that function-local statics are initialised exactly once and in a thread-safe manner.

```cpp
// The Meyers Singleton — correct, thread-safe, simple
class Logger {
public:
    // The single, lazily-constructed instance:
    static Logger& instance() {
        static Logger inst;   // Thread-safe since C++11 (6.7/4 of the standard)
        return inst;
    }

    void log(const std::string& msg) {
        std::lock_guard<std::mutex> lock(mtx_);
        std::cout << "[LOG] " << msg << '\n';
    }

    // Prevent copying and assignment:
    Logger(const Logger&) = delete;
    Logger& operator=(const Logger&) = delete;

private:
    Logger() { /* initialise logging backend */ }
    ~Logger() = default;

    std::mutex mtx_;
};

// Usage:
Logger::instance().log("Application started");

// Why the Meyers Singleton is correct:
// The compiler inserts a hidden guard variable and double-checked locking
// using platform-native primitives (pthread_once on Linux, InitOnceExecuteOnce on Windows).
// You cannot implement this more efficiently yourself.
```

**What NOT to do:**

```cpp
// WRONG: non-thread-safe (data race on instance_)
class BadSingleton {
    static BadSingleton* instance_;
public:
    static BadSingleton* get() {
        if (!instance_) instance_ = new BadSingleton();  // race!
        return instance_;
    }
};

// WRONG: hand-rolled DCLP without atomics (broken pre-C++11)
// Even with atomics, prefer the Meyers Singleton.

// When to avoid Singleton entirely:
// - Singletons make code hard to test (hidden global state).
// - Prefer dependency injection: pass the service as a parameter.
// - Use Singleton only for truly global, non-testable resources (e.g., log sink).
```

---

### Q2. Implement the Factory Method pattern in modern C++.

**Answer:**

The Factory Method pattern delegates object creation to a function or derived class, decoupling client code from concrete types.

```cpp
#include <memory>
#include <string>
#include <stdexcept>
#include <unordered_map>
#include <functional>

// Abstract product:
class Button {
public:
    virtual ~Button() = default;
    virtual void render() const = 0;
    virtual std::string type() const = 0;
};

// Concrete products:
class WindowsButton : public Button {
public:
    void render() const override { std::cout << "[Win32 Button]\n"; }
    std::string type() const override { return "Windows"; }
};

class MacButton : public Button {
public:
    void render() const override { std::cout << "[Cocoa Button]\n"; }
    std::string type() const override { return "Mac"; }
};

class LinuxButton : public Button {
public:
    void render() const override { std::cout << "[GTK Button]\n"; }
    std::string type() const override { return "Linux"; }
};

// Simple factory function (not a class):
std::unique_ptr<Button> make_button(const std::string& platform) {
    if (platform == "windows") return std::make_unique<WindowsButton>();
    if (platform == "mac")     return std::make_unique<MacButton>();
    if (platform == "linux")   return std::make_unique<LinuxButton>();
    throw std::invalid_argument("Unknown platform: " + platform);
}

// Registration-based factory (extensible without modifying factory code):
class ButtonRegistry {
public:
    using Creator = std::function<std::unique_ptr<Button>()>;

    static ButtonRegistry& instance() {
        static ButtonRegistry reg;
        return reg;
    }

    void register_type(const std::string& name, Creator creator) {
        creators_[name] = std::move(creator);
    }

    std::unique_ptr<Button> create(const std::string& name) const {
        auto it = creators_.find(name);
        if (it == creators_.end())
            throw std::invalid_argument("Unknown button type: " + name);
        return it->second();
    }

private:
    std::unordered_map<std::string, Creator> creators_;
};

// Registration at startup (static initialisation):
struct RegisterWindows {
    RegisterWindows() {
        ButtonRegistry::instance().register_type("windows",
            []{ return std::make_unique<WindowsButton>(); });
    }
} reg_windows;

// Usage:
auto btn = ButtonRegistry::instance().create("windows");
btn->render();
```

**Template-based factory for compile-time selection:**

```cpp
// When the type is known at compile time:
template<typename Product, typename... Args>
std::unique_ptr<Product> make(Args&&... args) {
    return std::make_unique<Product>(std::forward<Args>(args)...);
}
```

---

### Q3. Implement the Builder pattern for constructing complex objects.

**Answer:**

The Builder pattern separates construction of a complex object from its representation. In C++, this commonly appears as a fluent interface with method chaining.

```cpp
#include <string>
#include <vector>
#include <stdexcept>

class HttpRequest {
public:
    struct Config {
        std::string url;
        std::string method = "GET";
        std::vector<std::pair<std::string,std::string>> headers;
        std::string body;
        int timeout_ms = 5000;
        bool follow_redirects = true;
    };

    // Builder as nested class:
    class Builder {
    public:
        explicit Builder(std::string url) {
            config_.url = std::move(url);
        }

        Builder& method(std::string m) {
            config_.method = std::move(m);
            return *this;
        }

        Builder& header(std::string key, std::string value) {
            config_.headers.emplace_back(std::move(key), std::move(value));
            return *this;
        }

        Builder& body(std::string b) {
            config_.body = std::move(b);
            return *this;
        }

        Builder& timeout(int ms) {
            if (ms <= 0) throw std::invalid_argument("Timeout must be positive");
            config_.timeout_ms = ms;
            return *this;
        }

        Builder& no_redirects() {
            config_.follow_redirects = false;
            return *this;
        }

        // build() validates and constructs the final object:
        HttpRequest build() {
            if (config_.url.empty())
                throw std::invalid_argument("URL is required");
            return HttpRequest{std::move(config_)};
        }

    private:
        Config config_;
    };

    // Accessors:
    const std::string& url() const { return config_.url; }
    const std::string& method() const { return config_.method; }
    int timeout() const { return config_.timeout_ms; }

    void execute() const {
        std::cout << config_.method << " " << config_.url
                  << " (timeout=" << config_.timeout_ms << "ms)\n";
    }

private:
    explicit HttpRequest(Config config) : config_(std::move(config)) {}
    Config config_;
};

// Fluent usage — reads like a description:
auto request = HttpRequest::Builder("https://api.example.com/data")
    .method("POST")
    .header("Content-Type", "application/json")
    .header("Authorization", "Bearer token123")
    .body(R"({"key":"value"})")
    .timeout(10000)
    .build();

request.execute();
```

**When to use Builder:**
- Many optional parameters (avoids telescoping constructors or confusing parameter orders).
- Object construction involves validation logic.
- You need to construct the same representation step-by-step in different orders.

---

### Q4. Implement the Observer pattern with support for multiple event types.

**Answer:**

```cpp
#include <functional>
#include <unordered_map>
#include <vector>
#include <typeindex>
#include <any>

// Type-safe event dispatcher using type_index:
class EventBus {
public:
    template<typename Event>
    using Handler = std::function<void(const Event&)>;

    // Subscribe a handler for a specific event type:
    template<typename Event>
    void subscribe(Handler<Event> handler) {
        auto& handlers = handlers_[std::type_index(typeid(Event))];
        handlers.push_back([h = std::move(handler)](const std::any& e) {
            h(std::any_cast<const Event&>(e));
        });
    }

    // Publish an event to all subscribers:
    template<typename Event>
    void publish(const Event& event) {
        auto it = handlers_.find(std::type_index(typeid(Event)));
        if (it != handlers_.end()) {
            for (auto& handler : it->second) {
                handler(event);
            }
        }
    }

private:
    std::unordered_map<
        std::type_index,
        std::vector<std::function<void(const std::any&)>>
    > handlers_;
};

// Events (plain data types — no inheritance required):
struct UserLoggedIn  { std::string username; };
struct OrderPlaced   { int order_id; double amount; };
struct PageViewed    { std::string url; };

// Usage:
EventBus bus;

bus.subscribe<UserLoggedIn>([](const UserLoggedIn& e) {
    std::cout << "Welcome, " << e.username << "!\n";
});

bus.subscribe<OrderPlaced>([](const OrderPlaced& e) {
    std::cout << "Order " << e.order_id << ": $" << e.amount << "\n";
});

bus.subscribe<OrderPlaced>([](const OrderPlaced& e) {
    std::cout << "[ANALYTICS] Order value: " << e.amount << "\n";
});

bus.publish(UserLoggedIn{"alice"});     // triggers one handler
bus.publish(OrderPlaced{42, 199.99});   // triggers two handlers
bus.publish(PageViewed{"/home"});       // no handlers — silent
```

**Classic typed Observer (simpler, stronger typing):**

```cpp
template<typename Event>
class Observable {
public:
    using Handler = std::function<void(const Event&)>;

    void subscribe(Handler h) { observers_.push_back(std::move(h)); }

    void notify(const Event& e) {
        for (auto& h : observers_) h(e);
    }

private:
    std::vector<Handler> observers_;
};

class PriceTracker : public Observable<double> {
public:
    void set_price(double price) {
        if (price != price_) {
            price_ = price;
            notify(price_);  // alert all subscribers
        }
    }
private:
    double price_ = 0.0;
};
```

---

## Tier 2 — Intermediate

### Q5. Implement the Strategy pattern using templates instead of virtual dispatch.

**Answer:**

The Strategy pattern defines a family of algorithms, encapsulates each one, and makes them interchangeable. In C++, this can be done with virtual functions (runtime) or templates (compile-time, zero overhead).

```cpp
#include <algorithm>
#include <vector>
#include <functional>

// RUNTIME Strategy (classic):
class Sorter {
public:
    virtual ~Sorter() = default;
    virtual void sort(std::vector<int>& v) const = 0;
};

class BubbleSorter : public Sorter {
public:
    void sort(std::vector<int>& v) const override {
        for (size_t i = 0; i < v.size(); ++i)
            for (size_t j = 0; j + 1 < v.size() - i; ++j)
                if (v[j] > v[j+1]) std::swap(v[j], v[j+1]);
    }
};

class StdSorter : public Sorter {
public:
    void sort(std::vector<int>& v) const override {
        std::sort(v.begin(), v.end());
    }
};

// COMPILE-TIME Strategy (template parameter — zero overhead):
template<typename SortStrategy>
class DataProcessor {
public:
    explicit DataProcessor(SortStrategy strategy = {})
        : strategy_(std::move(strategy)) {}

    void process(std::vector<int>& data) {
        strategy_(data);   // call the strategy as a callable
        // ... further processing ...
    }

private:
    SortStrategy strategy_;
};

// Strategies as simple callables:
struct AscendingSort {
    void operator()(std::vector<int>& v) const {
        std::sort(v.begin(), v.end());
    }
};

struct DescendingSort {
    void operator()(std::vector<int>& v) const {
        std::sort(v.begin(), v.end(), std::greater<int>{});
    }
};

// Usage:
DataProcessor<AscendingSort>  asc_processor;
DataProcessor<DescendingSort> desc_processor;

std::vector<int> data{5, 3, 1, 4, 2};
asc_processor.process(data);   // {1,2,3,4,5}
desc_processor.process(data);  // {5,4,3,2,1}

// For runtime-switchable strategies, use std::function:
class RuntimeDataProcessor {
public:
    using Strategy = std::function<void(std::vector<int>&)>;

    explicit RuntimeDataProcessor(Strategy s) : strategy_(std::move(s)) {}

    void set_strategy(Strategy s) { strategy_ = std::move(s); }
    void process(std::vector<int>& data) { strategy_(data); }

private:
    Strategy strategy_;
};

RuntimeDataProcessor proc{AscendingSort{}};
std::vector<int> v{5,3,1,4,2};
proc.process(v);
proc.set_strategy(DescendingSort{});  // switch at runtime
proc.process(v);
```

---

### Q6. Implement the Visitor pattern with `std::variant` (open-closed without inheritance).

**Answer:**

The classic Visitor requires a visitor base class and `accept()` on every element type. With `std::variant` and `std::visit`, the same result is achieved without any inheritance.

```cpp
#include <variant>
#include <string>
#include <vector>
#include <iostream>
#include <sstream>

// AST node types — plain structs, no inheritance:
struct NumberLit { double value; };
struct StringLit { std::string value; };
struct BinaryOp  {
    char op;
    std::shared_ptr<struct Expr> left, right;
};
struct UnaryOp   {
    char op;
    std::shared_ptr<struct Expr> operand;
};

// Recursive variant for the AST:
struct Expr {
    std::variant<NumberLit, StringLit, BinaryOp, UnaryOp> node;
};

// Helper: overloaded visitors
template<typename... Ts>
struct overloaded : Ts... { using Ts::operator()...; };
template<typename... Ts>
overloaded(Ts...) -> overloaded<Ts...>;

// VISITOR 1: Pretty printer
std::string print_expr(const Expr& e);

std::string print_expr(const Expr& e) {
    return std::visit(overloaded{
        [](const NumberLit& n) {
            return std::to_string(n.value);
        },
        [](const StringLit& s) {
            return '"' + s.value + '"';
        },
        [](const BinaryOp& b) {
            return "(" + print_expr(*b.left) + " "
                       + b.op + " "
                       + print_expr(*b.right) + ")";
        },
        [](const UnaryOp& u) {
            return std::string(1, u.op) + print_expr(*u.operand);
        }
    }, e.node);
}

// VISITOR 2: Evaluator
double eval_expr(const Expr& e) {
    return std::visit(overloaded{
        [](const NumberLit& n) { return n.value; },
        [](const StringLit&)   -> double { throw std::runtime_error("Can't eval string"); },
        [](const BinaryOp& b) {
            double lv = eval_expr(*b.left);
            double rv = eval_expr(*b.right);
            switch (b.op) {
                case '+': return lv + rv;
                case '-': return lv - rv;
                case '*': return lv * rv;
                case '/': return lv / rv;
                default: throw std::runtime_error("Unknown op");
            }
        },
        [](const UnaryOp& u) {
            double v = eval_expr(*u.operand);
            return u.op == '-' ? -v : v;
        }
    }, e.node);
}

// Build (3 + 4) * 2:
auto make_num = [](double v) { return std::make_shared<Expr>(Expr{NumberLit{v}}); };
auto make_binop = [](char op, std::shared_ptr<Expr> l, std::shared_ptr<Expr> r) {
    return std::make_shared<Expr>(Expr{BinaryOp{op, l, r}});
};

auto three_plus_four = make_binop('+', make_num(3), make_num(4));
auto expr = make_binop('*', three_plus_four, make_num(2));

std::cout << print_expr(*expr) << " = " << eval_expr(*expr) << '\n';
// Output: ((3.000000 + 4.000000) * 2.000000) = 14
```

**Adding a new visitor (e.g., type checker) requires only writing a new `std::visit` call — no changes to existing types.** This is the "expression problem" solved in the direction of easy operation addition.

---

### Q7. Implement the State pattern.

**Answer:**

The State pattern allows an object to change its behaviour when its internal state changes. In C++, the classic approach uses virtual functions; the modern approach uses `std::variant` or `std::function`.

```cpp
#include <variant>
#include <iostream>
#include <string>

// Traffic light using std::variant states:
struct RedState   {};
struct GreenState {};
struct YellowState{};

using TrafficLightState = std::variant<RedState, GreenState, YellowState>;

class TrafficLight {
public:
    TrafficLight() : state_(RedState{}) {}

    void advance() {
        state_ = std::visit(overloaded{
            [](RedState)    -> TrafficLightState { return GreenState{}; },
            [](GreenState)  -> TrafficLightState { return YellowState{}; },
            [](YellowState) -> TrafficLightState { return RedState{}; }
        }, state_);
    }

    std::string color() const {
        return std::visit(overloaded{
            [](RedState)    { return std::string("Red"); },
            [](GreenState)  { return std::string("Green"); },
            [](YellowState) { return std::string("Yellow"); }
        }, state_);
    }

    bool can_go() const {
        return std::holds_alternative<GreenState>(state_);
    }

private:
    TrafficLightState state_;
};

// Virtual-based State pattern (runtime polymorphism):
class VendingMachine;

class VMState {
public:
    virtual ~VMState() = default;
    virtual void insert_coin(VendingMachine&) = 0;
    virtual void press_button(VendingMachine&) = 0;
    virtual std::string name() const = 0;
};

class IdleState : public VMState {
public:
    void insert_coin(VendingMachine& vm) override;  // transitions to HasCoin
    void press_button(VendingMachine&) override {
        std::cout << "Insert a coin first!\n";
    }
    std::string name() const override { return "Idle"; }
};

class HasCoinState : public VMState {
public:
    void insert_coin(VendingMachine&) override {
        std::cout << "Already has a coin!\n";
    }
    void press_button(VendingMachine& vm) override;  // dispenses and transitions
    std::string name() const override { return "HasCoin"; }
};

class VendingMachine {
public:
    VendingMachine() : state_(std::make_unique<IdleState>()) {}

    void set_state(std::unique_ptr<VMState> s) { state_ = std::move(s); }
    void insert_coin()  { state_->insert_coin(*this); }
    void press_button() { state_->press_button(*this); }
    std::string state_name() const { return state_->name(); }

private:
    std::unique_ptr<VMState> state_;
};

void IdleState::insert_coin(VendingMachine& vm) {
    std::cout << "Coin inserted.\n";
    vm.set_state(std::make_unique<HasCoinState>());
}

void HasCoinState::press_button(VendingMachine& vm) {
    std::cout << "Dispensing item.\n";
    vm.set_state(std::make_unique<IdleState>());
}
```

---

### Q8. How does the Decorator pattern work and how is it implemented with templates?

**Answer:**

The Decorator pattern adds behaviour to an object dynamically by wrapping it. Templates enable zero-overhead decoration at compile time.

```cpp
// Runtime decorator (classic):
class TextRenderer {
public:
    virtual ~TextRenderer() = default;
    virtual std::string render(const std::string& text) const = 0;
};

class PlainRenderer : public TextRenderer {
public:
    std::string render(const std::string& text) const override { return text; }
};

class BoldDecorator : public TextRenderer {
public:
    explicit BoldDecorator(std::unique_ptr<TextRenderer> inner)
        : inner_(std::move(inner)) {}
    std::string render(const std::string& text) const override {
        return "<b>" + inner_->render(text) + "</b>";
    }
private:
    std::unique_ptr<TextRenderer> inner_;
};

class ItalicDecorator : public TextRenderer {
public:
    explicit ItalicDecorator(std::unique_ptr<TextRenderer> inner)
        : inner_(std::move(inner)) {}
    std::string render(const std::string& text) const override {
        return "<i>" + inner_->render(text) + "</i>";
    }
private:
    std::unique_ptr<TextRenderer> inner_;
};

// Build up layers of decoration:
auto renderer = std::make_unique<BoldDecorator>(
    std::make_unique<ItalicDecorator>(
        std::make_unique<PlainRenderer>()
    )
);
std::cout << renderer->render("Hello");  // <b><i>Hello</i></b>

// COMPILE-TIME Decorator using CRTP mixin:
// Each layer is a template wrapping the next:
template<typename Inner>
class Bold {
public:
    explicit Bold(Inner inner) : inner_(std::move(inner)) {}
    std::string render(const std::string& text) const {
        return "<b>" + inner_.render(text) + "</b>";
    }
private:
    Inner inner_;
};

template<typename Inner>
class Italic {
public:
    explicit Italic(Inner inner) : inner_(std::move(inner)) {}
    std::string render(const std::string& text) const {
        return "<i>" + inner_.render(text) + "</i>";
    }
private:
    Inner inner_;
};

struct Plain {
    std::string render(const std::string& text) const { return text; }
};

// Zero-overhead: everything resolved at compile time
Bold<Italic<Plain>> compile_time_renderer{Italic<Plain>{Plain{}}};
std::cout << compile_time_renderer.render("Hello");  // <b><i>Hello</i></b>
```

---

## Tier 3 — Advanced

### Q9. How do you implement the Command pattern with undo/redo support?

**Answer:**

```cpp
#include <functional>
#include <stack>
#include <string>
#include <vector>
#include <iostream>

// Command: pair of (execute, undo) operations
struct Command {
    std::function<void()> execute;
    std::function<void()> undo;
};

class CommandHistory {
public:
    void execute(Command cmd) {
        cmd.execute();
        history_.push(std::move(cmd));
        // Clear redo stack on new action:
        while (!redo_stack_.empty()) redo_stack_.pop();
    }

    bool undo() {
        if (history_.empty()) return false;
        auto cmd = std::move(history_.top());
        history_.pop();
        cmd.undo();
        redo_stack_.push(std::move(cmd));
        return true;
    }

    bool redo() {
        if (redo_stack_.empty()) return false;
        auto cmd = std::move(redo_stack_.top());
        redo_stack_.pop();
        cmd.execute();
        history_.push(std::move(cmd));
        return true;
    }

private:
    std::stack<Command> history_;
    std::stack<Command> redo_stack_;
};

// Document example:
class Document {
public:
    void insert(std::size_t pos, const std::string& text) {
        content_.insert(pos, text);
    }

    void erase(std::size_t pos, std::size_t count) {
        content_.erase(pos, count);
    }

    const std::string& content() const { return content_; }

private:
    std::string content_;
};

// Factory for document commands:
Command make_insert_cmd(Document& doc, std::size_t pos, std::string text) {
    auto sz = text.size();
    return {
        [&doc, pos, t = text]() mutable { doc.insert(pos, t); },
        [&doc, pos, sz]()              { doc.erase(pos, sz); }
    };
}

Command make_erase_cmd(Document& doc, std::size_t pos, std::size_t count) {
    auto erased = doc.content().substr(pos, count);
    return {
        [&doc, pos, count]()       { doc.erase(pos, count); },
        [&doc, pos, e = erased]()  { doc.insert(pos, e); }
    };
}

// Demonstrate:
Document doc;
CommandHistory history;

history.execute(make_insert_cmd(doc, 0, "Hello"));
history.execute(make_insert_cmd(doc, 5, " World"));
std::cout << doc.content() << '\n';  // "Hello World"

history.undo();
std::cout << doc.content() << '\n';  // "Hello"

history.redo();
std::cout << doc.content() << '\n';  // "Hello World"
```

---

### Q10. How do you use templates to implement compile-time dispatch replacing virtual functions (static polymorphism)?

**Answer:**

**Static interface (concept-based dispatch):**

```cpp
#include <concepts>
#include <vector>
#include <iostream>

// Define the interface as a concept:
template<typename T>
concept Drawable = requires(const T& t, int x, int y) {
    { t.draw(x, y) } -> std::same_as<void>;
    { t.bounding_box() } -> std::same_as<std::pair<int,int>>;
};

// No virtual functions — just concrete types:
class Circle {
public:
    explicit Circle(int r) : radius_(r) {}
    void draw(int x, int y) const {
        std::cout << "Circle(" << radius_ << ") at (" << x << "," << y << ")\n";
    }
    std::pair<int,int> bounding_box() const { return {radius_*2, radius_*2}; }
private:
    int radius_;
};

class Square {
public:
    explicit Square(int side) : side_(side) {}
    void draw(int x, int y) const {
        std::cout << "Square(" << side_ << ") at (" << x << "," << y << ")\n";
    }
    std::pair<int,int> bounding_box() const { return {side_, side_}; }
private:
    int side_;
};

// Function constrained by concept:
template<Drawable D>
void render(const D& shape, int x, int y) {
    auto [w, h] = shape.bounding_box();
    if (w > 0 && h > 0) shape.draw(x, y);
}

// Heterogeneous collection using std::variant (known closed set):
using Shape = std::variant<Circle, Square>;

void render_all(const std::vector<Shape>& shapes) {
    int x = 0;
    for (const auto& s : shapes) {
        std::visit([&x](const auto& shape) {
            render(shape, x, 0);  // zero virtual dispatch
        }, s);
        x += 10;
    }
}

// Compile-time selection based on type:
template<typename... Shapes>
class Scene {
public:
    template<typename S>
    void add(S shape) {
        std::get<std::vector<S>>(layers_).push_back(std::move(shape));
    }

    void render_all() const {
        std::apply([](const auto&... layer_vec) {
            (..., (std::for_each(layer_vec.begin(), layer_vec.end(),
                [](const auto& s) { s.draw(0, 0); })));
        }, layers_);
    }

private:
    std::tuple<std::vector<Shapes>...> layers_;
};

Scene<Circle, Square> scene;
scene.add(Circle{5});
scene.add(Square{10});
scene.add(Circle{3});
scene.render_all();
```

---

### Q11. Implement the Proxy pattern with lazy initialisation and access control.

**Answer:**

```cpp
#include <memory>
#include <string>
#include <stdexcept>
#include <iostream>

// Expensive resource:
class DatabaseConnection {
public:
    explicit DatabaseConnection(const std::string& conn_str)
        : conn_str_(conn_str) {
        std::cout << "[DB] Connecting to " << conn_str_ << "...\n";
        // Expensive: open TCP connection, authenticate, etc.
    }
    ~DatabaseConnection() {
        std::cout << "[DB] Disconnecting.\n";
    }

    std::string query(const std::string& sql) const {
        std::cout << "[DB] Executing: " << sql << '\n';
        return "result";
    }
private:
    std::string conn_str_;
};

// LAZY PROXY: delays construction until first use
class LazyDBProxy {
public:
    explicit LazyDBProxy(std::string conn_str)
        : conn_str_(std::move(conn_str)) {}

    std::string query(const std::string& sql) {
        ensure_connected();
        return conn_->query(sql);
    }

private:
    void ensure_connected() {
        if (!conn_) {
            std::cout << "[Proxy] Lazy connect triggered.\n";
            conn_ = std::make_unique<DatabaseConnection>(conn_str_);
        }
    }

    std::string conn_str_;
    std::unique_ptr<DatabaseConnection> conn_;
};

// PROTECTION PROXY: role-based access control
enum class Role { Guest, User, Admin };

class ProtectedDBProxy {
public:
    ProtectedDBProxy(std::unique_ptr<DatabaseConnection> db, Role role)
        : db_(std::move(db)), role_(role) {}

    std::string query(const std::string& sql) {
        if (role_ == Role::Guest)
            throw std::runtime_error("Access denied: guests cannot query");
        return db_->query(sql);
    }

    std::string admin_query(const std::string& sql) {
        if (role_ != Role::Admin)
            throw std::runtime_error("Access denied: admin only");
        return db_->query(sql);
    }

private:
    std::unique_ptr<DatabaseConnection> db_;
    Role role_;
};

// Usage:
LazyDBProxy lazy_proxy{"postgres://localhost/mydb"};
// No connection yet...
auto result = lazy_proxy.query("SELECT 1");  // connects on first call
auto result2 = lazy_proxy.query("SELECT 2"); // reuses existing connection
```

---

### Q12. How do you implement Dependency Injection to make singletons testable?

**Answer:**

Singletons create hidden dependencies and make unit testing difficult. Dependency Injection (DI) removes the hidden global state.

```cpp
#include <memory>
#include <string>
#include <iostream>

// Abstract interface (what consumers need):
class ILogger {
public:
    virtual ~ILogger() = default;
    virtual void log(const std::string& msg) = 0;
};

// Production implementation:
class FileLogger : public ILogger {
public:
    explicit FileLogger(const std::string& path) : path_(path) {}
    void log(const std::string& msg) override {
        // Write to file...
        std::cout << "[FILE:" << path_ << "] " << msg << '\n';
    }
private:
    std::string path_;
};

// Test double (in tests):
class TestLogger : public ILogger {
public:
    void log(const std::string& msg) override { messages_.push_back(msg); }
    const std::vector<std::string>& messages() const { return messages_; }
private:
    std::vector<std::string> messages_;
};

// Consumer receives dependency via constructor injection:
class OrderService {
public:
    explicit OrderService(std::shared_ptr<ILogger> logger)
        : logger_(std::move(logger)) {}

    void place_order(int id, double amount) {
        // Business logic...
        logger_->log("Order placed: id=" + std::to_string(id)
                   + ", amount=" + std::to_string(amount));
    }

private:
    std::shared_ptr<ILogger> logger_;
};

// Production code:
auto prod_logger = std::make_shared<FileLogger>("orders.log");
OrderService prod_service{prod_logger};
prod_service.place_order(1, 99.99);

// Test code — no file system, no singletons:
auto test_logger = std::make_shared<TestLogger>();
OrderService test_service{test_logger};
test_service.place_order(42, 10.00);
assert(test_logger->messages().size() == 1);
assert(test_logger->messages()[0].find("42") != std::string::npos);

// DI with default argument (backward compatible):
class NewOrderService {
public:
    explicit NewOrderService(
        std::shared_ptr<ILogger> logger = std::make_shared<FileLogger>("orders.log"))
        : logger_(std::move(logger)) {}
    // ...
private:
    std::shared_ptr<ILogger> logger_;
};
```

---

### Q13. Implement the Composite pattern for a file system hierarchy.

**Answer:**

The Composite pattern treats individual objects and compositions of objects uniformly through a common interface.

```cpp
#include <memory>
#include <string>
#include <vector>
#include <iostream>
#include <numeric>

// Component: common interface
class FileSystemNode {
public:
    virtual ~FileSystemNode() = default;
    virtual std::string name() const = 0;
    virtual std::size_t size() const = 0;
    virtual void print(int depth = 0) const = 0;
};

// Leaf: a file
class File : public FileSystemNode {
public:
    File(std::string name, std::size_t size)
        : name_(std::move(name)), size_(size) {}

    std::string name() const override { return name_; }
    std::size_t size() const override { return size_; }
    void print(int depth) const override {
        std::cout << std::string(depth * 2, ' ') << name_ << " (" << size_ << "b)\n";
    }

private:
    std::string name_;
    std::size_t size_;
};

// Composite: a directory containing other nodes
class Directory : public FileSystemNode {
public:
    explicit Directory(std::string name) : name_(std::move(name)) {}

    void add(std::unique_ptr<FileSystemNode> node) {
        children_.push_back(std::move(node));
    }

    std::string name() const override { return name_; }

    // Recursive size: sum of all children
    std::size_t size() const override {
        return std::accumulate(children_.begin(), children_.end(),
            std::size_t{0},
            [](std::size_t acc, const auto& child){
                return acc + child->size();
            });
    }

    void print(int depth = 0) const override {
        std::cout << std::string(depth * 2, ' ') << "[" << name_ << "]\n";
        for (const auto& child : children_)
            child->print(depth + 1);
    }

private:
    std::string name_;
    std::vector<std::unique_ptr<FileSystemNode>> children_;
};

// Demonstrate:
auto root = std::make_unique<Directory>("root");
auto src  = std::make_unique<Directory>("src");

src->add(std::make_unique<File>("main.cpp",  2048));
src->add(std::make_unique<File>("utils.cpp", 1024));

root->add(std::move(src));
root->add(std::make_unique<File>("README.md", 512));

root->print();
// [root]
//   [src]
//     main.cpp (2048b)
//     utils.cpp (1024b)
//   README.md (512b)

std::cout << "Total size: " << root->size() << " bytes\n";  // 3584
```

---

### Q14. Implement the Chain of Responsibility pattern using lambdas.

**Answer:**

Chain of Responsibility passes a request along a chain of handlers until one handles it. Modern C++ replaces inheritance chains with composable lambdas.

```cpp
#include <functional>
#include <string>
#include <optional>
#include <iostream>
#include <vector>

// A handler returns an optional result: nullopt = "pass to next"
template<typename Request, typename Response>
class HandlerChain {
public:
    using Handler = std::function<std::optional<Response>(const Request&)>;

    HandlerChain& add(Handler h) {
        handlers_.push_back(std::move(h));
        return *this;
    }

    std::optional<Response> handle(const Request& req) const {
        for (const auto& h : handlers_) {
            if (auto result = h(req))
                return result;  // handled — stop chain
        }
        return std::nullopt;    // unhandled
    }

private:
    std::vector<Handler> handlers_;
};

// Example: HTTP authentication middleware chain
struct HttpRequest { std::string path; std::string token; int user_id = 0; };
struct HttpResponse { int status; std::string body; };

HandlerChain<HttpRequest, HttpResponse> middleware;

middleware
    .add([](const HttpRequest& req) -> std::optional<HttpResponse> {
        // Rate limiter: block if too many requests
        static int count = 0;
        if (++count > 1000)
            return HttpResponse{429, "Too Many Requests"};
        return std::nullopt;  // pass
    })
    .add([](const HttpRequest& req) -> std::optional<HttpResponse> {
        // Auth handler: require token for /api/ paths
        if (req.path.starts_with("/api/") && req.token.empty())
            return HttpResponse{401, "Unauthorized"};
        return std::nullopt;
    })
    .add([](const HttpRequest& req) -> std::optional<HttpResponse> {
        // Route handler: actual business logic
        return HttpResponse{200, "OK: " + req.path};
    });

auto r1 = middleware.handle({"/api/data", "token123"});
std::cout << r1->status << ": " << r1->body << "\n";  // 200: OK: /api/data

auto r2 = middleware.handle({"/api/data", ""});
std::cout << r2->status << ": " << r2->body << "\n";  // 401: Unauthorized
```

---

### Q15. When would you use Abstract Factory vs Factory Method?

**Answer:**

Both patterns create objects without specifying their concrete classes. The distinction is in scope:

- **Factory Method**: one product, one creation method, typically overridden in subclasses.
- **Abstract Factory**: a family of related products, several creation methods grouped together.

```cpp
// FACTORY METHOD: one product type, one creator
class ButtonFactory {
public:
    virtual ~ButtonFactory() = default;
    virtual std::unique_ptr<Button> create_button() const = 0;
    // Client calls create_button() — derived class decides the type
};

class WindowsButtonFactory : public ButtonFactory {
    std::unique_ptr<Button> create_button() const override {
        return std::make_unique<WindowsButton>();
    }
};

// ABSTRACT FACTORY: a family of related products
// (e.g., UI toolkit: Button + Checkbox + TextInput — all matching the same theme)
class UIFactory {
public:
    virtual ~UIFactory() = default;
    virtual std::unique_ptr<Button>    create_button()    const = 0;
    virtual std::unique_ptr<Checkbox>  create_checkbox()  const = 0;
    virtual std::unique_ptr<TextInput> create_textinput() const = 0;
};

class WindowsUIFactory : public UIFactory {
    std::unique_ptr<Button>    create_button()    const override { return std::make_unique<WindowsButton>(); }
    std::unique_ptr<Checkbox>  create_checkbox()  const override { return std::make_unique<WindowsCheckbox>(); }
    std::unique_ptr<TextInput> create_textinput() const override { return std::make_unique<WindowsTextInput>(); }
};

class MacUIFactory : public UIFactory {
    std::unique_ptr<Button>    create_button()    const override { return std::make_unique<MacButton>(); }
    std::unique_ptr<Checkbox>  create_checkbox()  const override { return std::make_unique<MacCheckbox>(); }
    std::unique_ptr<TextInput> create_textinput() const override { return std::make_unique<MacTextInput>(); }
};

// Client only depends on UIFactory — platform selected at startup:
std::unique_ptr<UIFactory> factory;
#ifdef _WIN32
factory = std::make_unique<WindowsUIFactory>();
#else
factory = std::make_unique<MacUIFactory>();
#endif

auto btn = factory->create_button();    // correct platform widget
auto chk = factory->create_checkbox();  // always matching the same platform
```

**Rule of thumb:** If your factory creates multiple products that must work together (same theme, same platform, same protocol version), use Abstract Factory. If you only need to vary one type of product, Factory Method suffices.

---

## Summary Reference

| Pattern | Problem | Modern C++ Approach |
|---|---|---|
| Singleton | One instance, global access | Meyers Singleton (function-local static) |
| Factory | Decouple creation from use | Registration map + `unique_ptr` |
| Builder | Complex object construction | Fluent API with nested Builder class |
| Observer | Publish/subscribe event handling | `EventBus` with `std::function` handlers |
| Strategy | Interchangeable algorithms | Template parameter (compile-time) or `std::function` (runtime) |
| Visitor | Operations on closed type hierarchy | `std::variant` + `std::visit` + overloaded |
| State | Behaviour changes with state | `std::variant` states + state-dispatch |
| Decorator | Add behaviour without subclassing | Template wrapping (compile-time) or RAII wrapper (runtime) |
| Command | Encapsulate actions for undo/redo | `std::function` pairs (execute/undo) |
| Proxy | Controlled access / lazy init | Wrapper with forwarding and guards |

**Golden rules:**
1. Prefer the Meyers Singleton (`static` local variable) — it is thread-safe since C++11.
2. Singletons hide dependencies — replace with DI for testable code.
3. `std::variant` + `std::visit` replaces many inheritance-based patterns with zero overhead.
4. Strategy and Policy patterns should use template parameters for compile-time selection, `std::function` for runtime.
5. Builder pattern prevents bugs from parameter order confusion in constructors with many optional parameters.
6. The Command pattern with `std::function` pairs is the cleanest undo/redo mechanism in modern C++.
