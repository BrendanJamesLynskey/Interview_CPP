# Interview_CPP

![C++](https://img.shields.io/badge/C%2B%2B-17%2F20%2F23-blue)
![License](https://img.shields.io/badge/license-MIT-green)

A comprehensive guide to preparing for C++ technical interviews, focusing on modern C++ (C++17, C++20, C++23), advanced templates, metaprogramming, and industry-standard idioms.

## Overview

This repository contains structured study materials and coding challenges covering the core topics expected in senior-level C++ interviews. Each section progresses from foundational concepts to advanced techniques, with practical coding challenges and quiz questions to reinforce learning.

## Table of Contents

- [01 Fundamentals](#01-fundamentals)
- [02 Modern C++](#02-modern-cpp)
- [03 Templates and Metaprogramming](#03-templates-and-metaprogramming)
- [04 Concurrency](#04-concurrency)
- [05 STL and Idioms](#05-stl-and-idioms)
- [06 Quizzes](#06-quizzes)
- [How to Use](#how-to-use)
- [Contributing](#contributing)

### 01 Fundamentals

Core C++ concepts that form the foundation of the language:

- **references_and_pointers.md** - Understanding references, pointers, and their differences
- **classes_and_constructors.md** - Class design, constructor patterns, and initialization
- **inheritance_and_polymorphism.md** - Virtual functions, inheritance hierarchies, and polymorphic behavior
- **operator_overloading.md** - Overloading operators correctly and idiomatically
- **coding_challenges/** - Three practical challenges covering smart pointers, string implementations, and the Rule of Five

### 02 Modern C++

Modern language features introduced in C++17, C++20, and beyond:

- **move_semantics_and_rvalues.md** - Move semantics, rvalue references, and perfect forwarding
- **smart_pointers.md** - unique_ptr, shared_ptr, and memory management patterns
- **lambda_expressions.md** - Lambda syntax, closures, and functional programming patterns
- **auto_and_decltype.md** - Type deduction and decltype usage
- **structured_bindings.md** - Structured bindings and tuple decomposition
- **concepts_and_ranges.md** - C++20 concepts, requires clauses, and the ranges library
- **coding_challenges/** - Challenges on move-aware containers, lambda patterns, and optional/expected types

### 03 Templates and Metaprogramming

Template programming and compile-time computation:

- **template_basics.md** - Function and class templates, specialization, and instantiation
- **sfinae_and_concepts.md** - SFINAE, C++20 Concepts, and constraint-based design
- **variadic_templates.md** - Variadic templates and parameter packs
- **constexpr_and_compile_time.md** - Compile-time evaluation and constexpr programming
- **coding_challenges/** - Type traits implementation, compile-time computation, and CRTP patterns

### 04 Concurrency

Thread safety and concurrent programming:

- **threads_and_mutexes.md** - Thread creation, synchronization, and deadlock prevention
- **atomics_and_memory_model.md** - Atomic operations and the C++ memory model
- **async_and_futures.md** - Asynchronous execution and futures
- **coding_challenges/** - Thread-safe queue, reader-writer locks, and lock-free data structures

### 05 STL and Idioms

Standard library usage and C++ idioms:

- **containers_and_algorithms.md** - STL containers, algorithms, and their complexity
- **ranges_and_views.md** - C++20 ranges and lazy evaluation with views
- **common_idioms.md** - RAII, PIMPL, copy-and-swap, and other essential idioms
- **design_patterns_cpp.md** - Design patterns in C++ and their implementation

### 06 Quizzes

Assessment materials to test your understanding:

- **quiz_fundamentals.md** - Questions on pointers, inheritance, and object model
- **quiz_modern_cpp.md** - Questions on move semantics, smart pointers, and modern features
- **quiz_templates.md** - Questions on templates, metaprogramming, and type traits
- **quiz_tricky_outputs.md** - Tricky output prediction questions and gotchas

## How to Use

This repository is structured to support multiple learning approaches:

1. **Structured Learning Path**: Start with 01_fundamentals and progress sequentially. Each section builds on previous knowledge.

2. **Topic-Based Study**: Use the table of contents to jump to specific topics you need to review.

3. **Coding Practice**: Work through the challenges in each section's `coding_challenges/` directory. These are designed to be solved independently but reference the material in the corresponding markdown files.

4. **Self-Assessment**: Use the quiz materials in `06_quizzes/` to test your knowledge. Try to answer without looking at solutions, then review explanations.

5. **Interview Preparation**: Review high-value topics (move semantics, smart pointers, templates, and concurrency) thoroughly before interviews.

## Suggested Study Schedule

- **Week 1**: Fundamentals (references, pointers, classes, inheritance)
- **Week 2**: Modern C++ basics (move semantics, smart pointers)
- **Week 3**: Advanced Modern C++ (lambdas, auto, structured bindings)
- **Week 4**: Templates and metaprogramming (basics, SFINAE, Concepts)
- **Week 5**: Advanced templates (variadic, constexpr)
- **Week 6**: Concurrency (threads, atomics, async)
- **Week 7**: STL and idioms (containers, algorithms, design patterns)
- **Week 8**: Review and quizzes

## Prerequisites

- Basic understanding of C++ syntax
- Familiarity with pointer and reference concepts
- Compiler: GCC 11+, Clang 14+, or MSVC 2022+ for C++17/20 support

## Resources for Deeper Learning

- "C++ Primer" by Lippman, Lajoie, Moo (5th edition for C++11/14, pending C++20 edition)
- "Effective Modern C++" by Scott Meyers
- "C++ Concurrency in Action" by Anthony Williams
- CppReference (https://en.cppreference.com/)
- C++ Standards Committee papers (https://open-std.org/jtc1/sc22/wg21/)

## Related Repositories

- **[C++ Performance Models with SystemC TLM-2.0](https://brendanjameslynskey.github.io/SimEng_03_SystemC_TLM_Models/)** — modern C++17 applied to a SystemC TLM-2.0 accelerator model, with GoogleTest and sanitizers; code in [SystemC_Accelerator_Model](https://github.com/BrendanJamesLynskey/SystemC_Accelerator_Model) ([Simulation Engineering Toolkit](https://github.com/BrendanJamesLynskey/SimEng_Hub_Toolkit))

## Contributing

Contributions are welcome! If you find errors, have suggestions for additional topics, or want to add coding challenges:

1. Fork the repository
2. Create a feature branch (`git checkout -b feature/improvement`)
3. Make your changes with clear commit messages
4. Ensure markdown files are well-formatted and code examples compile
5. Submit a pull request with a description of your changes

Please follow these guidelines:

- Markdown should be clear, concise, and well-structured
- Code examples should compile and run on modern C++ compilers (C++17 minimum)
- Include explanations of key concepts, not just code snippets
- Quote authoritative sources where appropriate
- Test any additions before submitting

## License

This project is licensed under the MIT License - see the [LICENSE](LICENSE) file for details.

---

Last updated: March 30, 2026
