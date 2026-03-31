# Quiz: Tricky Outputs and Gotchas

Test your deep understanding of C++ with tricky code snippets and unexpected behavior.

## Instructions

For each code snippet, predict the output without running it. Then explain why the output is what it is. These questions test your understanding of subtle language features and common gotchas.

## Questions

### Type Deduction and References

1. What is the output?
   ```cpp
   int x = 5;
   auto a = x;
   auto& b = x;
   auto* c = &x;
   a = 10;
   std::cout << x;  // What is printed?
   ```

2. What is the output?
   ```cpp
   auto lambda = [](auto x) { return x * 2; };
   int result = lambda(5);
   std::cout << result;
   ```

### Copy and Move

3. What is the output?
   ```cpp
   std::vector<int> v1{1, 2, 3};
   std::vector<int> v2 = std::move(v1);
   std::cout << v1.size() << " " << v2.size();
   ```

4. How many times is the copy constructor called?
   ```cpp
   std::vector<std::vector<int>> matrix;
   std::vector<int> row{1, 2, 3};
   matrix.push_back(row);  // Copy or move?
   matrix.push_back(std::move(row));
   ```

### Template Instantiation

5. Will this code compile?
   ```cpp
   template<typename T>
   void foo(T x) {
       x.bar();  // What if T doesn't have bar()?
   }

   foo(5);  // Called with int
   ```

6. What is printed?
   ```cpp
   template<typename T>
   void print(T x) { std::cout << "T"; }

   template<>
   void print<int>(int x) { std::cout << "int"; }

   print(5);
   print(5.0);
   ```

### Const Correctness

7. Does this compile?
   ```cpp
   const int* const p = new int(5);
   *p = 10;
   ```

### Virtual Functions

8. What is the output?
   ```cpp
   struct Base {
       virtual void foo() { std::cout << "Base"; }
   };

   struct Derived : Base {
       void foo() override { std::cout << "Derived"; }
   };

   Base b;
   b.foo();
   ```

### Operator Overloading

9. What is the output?
   ```cpp
   int x = 5;
   std::cout << ++x << " " << x++;
   ```

10. What is the output?
    ```cpp
    std::string s = "hello";
    std::cout << s[10];  // Is this safe?
    ```

### Initialization

11. What are the values?
    ```cpp
    int arr[3] = {1, 2};  // What is arr[2]?
    std::vector<int> v(3, 5);  // What is v?
    ```

12. What is the output?
    ```cpp
    struct S { int x = 5; };
    S s{};
    std::cout << s.x;
    ```

### Lambda Captures

13. What is the output?
    ```cpp
    int x = 5;
    auto lambda = [=]() { return x; };
    x = 10;
    std::cout << lambda();
    ```

14. Does this compile?
    ```cpp
    auto lambda = [&x]() { return x; };
    int x = 5;
    std::cout << lambda();
    ```

### Smart Pointers

15. What happens?
    ```cpp
    std::unique_ptr<int> p1(new int(5));
    std::unique_ptr<int> p2 = p1;  // Copy or move?
    ```

## Answer Key

[Detailed explanations to be added]

## See Also

- All sections in Interview_CPP
