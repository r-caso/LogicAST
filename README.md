# LogicAST

LogicAST is a C++23 **header-only Abstract Syntax Tree (AST)** library for representing logical expressions. 

It represents AST nodes as value types wrapped in a standard `std::variant`, providing strict type safety, zero dynamic polymorphism overhead, and clean compile-time dispatch via `std::visit`.

---

## Features

- **Pure Header-Only Library:** Trivial integration, zero compiled symbol linkage or DLL export issues.
- **Modern Value Semantics:** Uses `std::variant` and smart pointers (`std::unique_ptr`) to define recursion with strong single-ownership semantics.
- **AST Nodes** for:
  - **Atomic Propositions** (`Atomic`)
  - **Identity/Equality Relations** (`Identity`)
  - **Predicates and Terms** (`Predication`, `Term`)
  - **Logical Connectives and Modalities** (`Unary` and `Binary` operators)
  - **Quantified Formulas** (`Quantification` using universal/existential quantifiers)
- **Extensible Visitor Pattern:** No boilerplate base classes; write custom visitor engines easily using compile-time static dispatch (`std::visit` and the built-in `overloaded` utility helper).

---

## Directory Structure

```
LogicAST/
├── include/
│   └── LogicAST/
│       ├── LogicAST.hpp
│       └── expression/expression.hpp
├── tests/expression_test.cpp
├── cmake/LogicASTConfig.cmake.in
└── CMakeLists.txt
```

---

## AST Nodes & Factory Functions

All expression nodes are defined under the namespace `iif_sadaf::talk::LogicAST`.

### 1. The `Expression` Variant
An expression is a sum type represented as a variant of concrete structs (or pointers to them to enable recursion):
```cpp
using Expression = std::variant<
    Atomic,
    std::unique_ptr<Identity>,
    std::unique_ptr<Predication>,
    std::unique_ptr<Unary>,
    std::unique_ptr<Binary>,
    std::unique_ptr<Quantification>
>;
```

### 2. Available Nodes and Factories

| Node Struct | Constructor & Description | Factory Function |
|---|---|---|
| `Atomic` | `Atomic(std::string literal)`<br>Represents an atomic proposition (e.g., $p$, $q$). | `make_atomic(std::string name)` |
| `Unary` | `Unary(Operator op, Expression scope)`<br>One operator scope (e.g., negation, tense, modality). | `make_unary(Operator op, Expression scope)` |
| `Binary` | `Binary(Operator op, Expression lhs, Expression rhs)`<br>Two operand scopes (e.g., conjunction, disjunction, conditionals). | `make_binary(Operator op, Expression lhs, Expression rhs)` |
| `Predication` | `Predication(std::string predicate, std::vector<Term> arguments)`<br>Relational predicate with terms. | `make_predication(std::string predicate, std::vector<Term> arguments)` |
| `Identity` | `Identity(Term lhs, Term rhs)`<br>Equality relation between terms. | `make_identity(Term lhs, Term rhs)` |
| `Quantification` | `Quantification(Quantifier quantifier, Term variable, Expression scope)`<br>Quantifies a term over a scope. | `make_quantification(Quantifier quantifier, Term variable, Expression scope)` |

---

## Usage Example

The following example demonstrates how to construct the formula $\forall x (P(x) \land \neg Q(x))$ and write a custom external formatter to print it:

```cpp
#include <iostream>
#include <format>
#include <numeric>
#include <LogicAST/LogicAST.hpp>

namespace talk = iif_sadaf::talk::LogicAST;

// Define a simple custom printer using std::visit and talk::overloaded
std::string format_expression(const talk::Expression& expr) {
    return std::visit(talk::overloaded {
        [](const talk::Atomic& node) {
            return node.literal;
        },
        [](const std::unique_ptr<talk::Identity>& node) {
            return std::format("{} = {}", node->lhs.literal, node->rhs.literal);
        },
        [](const std::unique_ptr<talk::Predication>& node) {
            std::string args;
            for (size_t i = 0; i < node->arguments.size(); ++i) {
                if (i > 0) args += ", ";
                args += node->arguments[i].literal;
            }
            return std::format("{}({})", node->predicate, args);
        },
        [](const std::unique_ptr<talk::Unary>& node) {
            std::string op_str = (node->op == talk::Operator::NEGATION) ? "¬" : "[OP]";
            return std::format("{}{}", op_str, format_expression(node->scope));
        },
        [](const std::unique_ptr<talk::Binary>& node) {
            std::string op_str;
            switch(node->op) {
                case talk::Operator::CONJUNCTION: op_str = " ∧ "; break;
                case talk::Operator::DISJUNCTION: op_str = " ∨ "; break;
                case talk::Operator::CONDITIONAL: op_str = " → "; break;
                default: op_str = " ? "; break;
            }
            return std::format("({}{}{})", 
                               format_expression(node->lhs), 
                               op_str, 
                               format_expression(node->rhs));
        },
        [](const std::unique_ptr<talk::Quantification>& node) {
            std::string q_str = (node->quantifier == talk::Quantifier::UNIVERSAL) ? "∀" : "∃";
            return std::format("{}{} {}", q_str, node->variable.literal, format_expression(node->scope));
        }
    }, expr);
}

int main() {
    // 1. Build: ∀x (P(x) ∧ ¬Q(x))
    auto x = talk::Term{"x", talk::Term::Type::VARIABLE};
    
    auto px = talk::make_predication("P", { x });
    auto qx = talk::make_predication("Q", { x });
    auto not_qx = talk::make_unary(talk::Operator::NEGATION, std::move(qx));
    
    auto conj = talk::make_binary(talk::Operator::CONJUNCTION, std::move(px), std::move(not_qx));
    auto formula = talk::make_quantification(talk::Quantifier::UNIVERSAL, x, std::move(conj));

    // 2. Format and print
    std::cout << "Formula: " << format_expression(formula) << "\n";
    // Output: Formula: ∀x (P(x) ∧ ¬Q(x))
}
```

---

## Integration and Installation

### Requirements
- **CMake** $\ge$ 3.25
- **C++23** compatible compiler (MSVC 19.36+, GCC 13+, Clang 16+)

### Subdirectory Integration (CMake)
You can drop the repository into your project (e.g. as a Git submodule under `extern/LogicAST`) and link against it:

```cmake
add_subdirectory(extern/LogicAST)
target_link_libraries(MyProjectTarget PRIVATE LogicAST::LogicAST)
```

### Installation
To install the headers system-wide:

```bash
mkdir build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
cmake --build .
cmake --install . --prefix /usr/local
```

### Package Integration (CMake)
After installation, find and consume the package directly:

```cmake
find_package(LogicAST REQUIRED)
target_link_libraries(MyProjectTarget PRIVATE LogicAST::LogicAST)
```

---

## Testing

The project includes a GoogleTest-based unit test suite located in `tests/expression_test.cpp`. The test build target is configured to run automatically if the library is compiling as the top-level project.

### Build and Run Tests
Run the following commands from the project root directory:

```bash
# 1. Configure and generate build files
cmake -B build -S .

# 2. Build the tests executable
cmake --build build

# 3. Run the test suite using CTest
cd build && ctest -C Debug --output-on-failure
```

You can also run the test binary directly after building:
```bash
./build/Debug/LogicAST_tests.exe
```

---

## License

This project is licensed under the [BSD-3-Clause License](LICENSE).
