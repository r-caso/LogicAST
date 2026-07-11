# LogicAST

LogicAST is a C++23 **header-only Abstract Syntax Tree (AST)** library for representing logical expressions.

It represents AST nodes as value types wrapped in a standard `std::variant`, providing strict type safety, zero dynamic polymorphism overhead, and clean compile-time dispatch via `std::visit`.

---

## Features

- **Modern Value Semantics:** Uses `std::variant` and smart pointers (`std::unique_ptr`) to define recursion with strong single-ownership semantics.
- **Open, Runtime-Extensible Type System:** Term types (*variable*, *constant*, *pronoun*, *trace*, …), operator names (*negation*, *necessity*, *belief*, …), and quantifier names (*universal*, *existential*, *most*, …) are registered at runtime via `TypeRegistry`.
- **Validated Construction:** All type tags are validated against their registry at node-construction time. Unknown tags throw `std::invalid_argument` immediately rather than silently propagating into inference.
- **AST Nodes** for:
  - **Atomic Propositions** (`Atomic`)
  - **Identity/Equality Relations** (`Identity`)
  - **Predicates and Terms** (`Predication`, `Term`)
  - **Logical Connectives and Modalities** (`Unary` and `Binary` operators)
  - **Quantified Formulas** (`Quantification`)
- **Extensible Visitor Pattern:** supports custom visitors using compile-time static dispatch (`std::visit` and the built-in `overloaded` utility helper).

---

## Directory Structure

```
LogicAST/
├── include/
│   └── LogicAST/LogicAST.hpp
├── tests/expression_test.cpp
├── cmake/LogicASTConfig.cmake.in
└── CMakeLists.txt
```

---

## Core Concepts

### ParseContext

Before constructing any AST node, create a `ParseContext` and register every type tag your language uses. The context is then passed to all factory functions, which validate their inputs against it.

```cpp
ast::ParseContext ctx;

// Register all term types your language defines.
ctx.term_types.register_type("CONSTANT");
ctx.term_types.register_type("VARIABLE");
ctx.term_types.register_type("PRONOUN");
// Extensions require no changes to the library:
ctx.term_types.register_type("TRACE");

// Register operator semantic names (arity is encoded by Unary vs Binary).
ctx.operator_names.register_type("NEGATION");
ctx.operator_names.register_type("CONJUNCTION");
ctx.operator_names.register_type("NECESSITY");   // modal
ctx.operator_names.register_type("BELIEF");      // epistemic

// Register quantifier names.
ctx.quantifier_names.register_type("UNIVERSAL");
ctx.quantifier_names.register_type("EXISTENTIAL");
ctx.quantifier_names.register_type("MOST");      // generalised

// Declare which term type tag marks a bindable variable.
ctx.variable_tag = "VARIABLE";
```

`ParseContext` is typically a member of your parser class and lives for the duration of parsing.

### Operator and Quantifier

Both are plain structs with two fields:

- `name` — the semantic identity used by inference and tree comparison (e.g. `"NEGATION"`, `"UNIVERSAL"`). This is the field validated against the registry.
- `literal` — the surface symbol kept for pretty-printing and round-tripping (e.g. `"¬"`, `"∀"`). It plays no role in tree structure or inference.

```cpp
ast::Operator negation{"NEGATION", "¬"};
ast::Operator necessity{"NECESSITY", "□"};
ast::Quantifier universal{"UNIVERSAL", "∀"};
```

### Term

A `Term` carries a `literal` (its identity — two terms with different literals are different terms even if they share a type) and an open `type` tag. Use `is_type()` at call sites rather than comparing the string directly.

```cpp
ast::Term x{"x", "VARIABLE"};
ast::Term c{"c", "CONSTANT"};
ast::Term t{"t_i", "TRACE"};   // extended type, registered above

x.is_type("VARIABLE"); // true
x.is_type("TRACE");    // false
```

---

## AST Nodes & Factory Functions

All types live in the `ast` namespace. Node constructors are private; all construction goes through the factory functions below, which validate inputs before constructing.

### The `Expression` Variant

```cpp
using Expression = std::variant<
    std::unique_ptr<Atomic>,
    std::unique_ptr<Identity>,
    std::unique_ptr<Predication>,
    std::unique_ptr<Unary>,
    std::unique_ptr<Binary>,
    std::unique_ptr<Quantification>
>;
```

All recursive nodes are behind `unique_ptr` to keep `sizeof(Expression)` bounded. `Expression` is therefore **move-only**.

### Factory Functions

| Factory | Signature | Description |
|---|---|---|
| `make_atomic` | `make_atomic(std::string literal)` | Leaf proposition. No context needed; atoms carry no type tags. |
| `make_identity` | `make_identity(ctx, Term lhs, Term rhs)` | $t_1 = t_2$. Validates both term types. |
| `make_predication` | `make_predication(ctx, std::string predicate, std::vector<Term> arguments)` | $P(t_1, \ldots, t_n)$. Validates all argument term types. |
| `make_unary` | `make_unary(ctx, Operator op, Expression scope)` | $\mathit{op}\; \varphi$. Validates operator name. |
| `make_binary` | `make_binary(ctx, Operator op, Expression lhs, Expression rhs)` | $\varphi\; \mathit{op}\; \psi$. Validates operator name. |
| `make_quantification` | `make_quantification(ctx, Quantifier q, Term variable, Expression scope)` | $Q\, x.\, \varphi$. Validates quantifier name, term type, and that the variable carries `ctx.variable_tag`. |

All factory functions throw `std::invalid_argument` if any type tag is not registered in `ctx`, or if `make_quantification` receives a non-variable term.

### Query Functions

The library contains query functions for determining the syntactic type wrapped in the `Expression` variant:

- `bool is_atomic(const Expression& expr)`
- `bool is_predication(const Expression& expr)`
- `bool is_identity(const Expression& expr)`
- `bool is_unary(const Expression& expr)`
- `bool is_binary(const Expression& expr)`
- `bool is_quantification(const Expression& expr)`

### Cloning

The library provides a cloning function: `Expression clone(const Expression& expr)`. To clone an expression, just issue:

```cpp
auto cloned = clone(expr); // for expr an Expression
```

---

## Usage Example

The following example constructs the formula $\forall x\, (P(x) \land \neg Q(x))$ and pretty-prints it using a custom visitor:

```cpp
#include <format>
#include <iostream>

#include <LogicAST/LogicAST.hpp>

// Set up language context.
ast::ParseContext ctx;
ctx.term_types.register_type("VARIABLE");
ctx.operator_names.register_type("NEGATION");
ctx.operator_names.register_type("CONJUNCTION");
ctx.quantifier_names.register_type("UNIVERSAL");
ctx.variable_tag = "VARIABLE";

// Define a recursive pretty-printer using std::visit and ast::overloaded.
std::string format_expression(const ast::Expression& expr) {
    return std::visit(ast::overloaded{
        [](const std::unique_ptr<ast::Atomic>& node) {
            return node->literal;
        },
        [](const std::unique_ptr<ast::Identity>& node) {
            return std::format("{} = {}", node->lhs.literal, node->rhs.literal);
        },
        [](const std::unique_ptr<ast::Predication>& node) {
            std::string args;
            for (size_t i = 0; i < node->arguments.size(); ++i) {
                if (i > 0) args += ", ";
                args += node->arguments[i].literal;
            }
            return std::format("{}({})", node->predicate, args);
        },
        [](const std::unique_ptr<ast::Unary>& node) {
            return node->op.literal + format_expression(node->scope);
        },
        [](const std::unique_ptr<ast::Binary>& node) {
            return std::format("({} {} {})",
                format_expression(node->lhs),
                node->op.literal,
                format_expression(node->rhs));
        },
        [](const std::unique_ptr<ast::Quantification>& node) {
            return std::format("{}{} {}",
                node->quantifier.literal,
                node->variable.literal,
                format_expression(node->scope));
        }
    }, expr);
}

int main() {
    ast::Term x{"x", "VARIABLE"};

    auto px      = ast::make_predication(ctx, "P", {x});
    auto qx      = ast::make_predication(ctx, "Q", {x});
    auto not_qx  = ast::make_unary(ctx, {"NEGATION", "¬"}, std::move(qx));
    auto conj    = ast::make_binary(ctx, {"CONJUNCTION", "∧"}, std::move(px), std::move(not_qx));
    auto formula = ast::make_quantification(ctx, {"UNIVERSAL", "∀"}, x, std::move(conj));

    std::cout << "Formula: " << format_expression(formula) << "\n";
    // Output: Formula: ∀x (P(x) ∧ ¬Q(x))
}
```

Notice that the visitor uses `node->op.literal` directly for formatting. There is no switch over operator names; the surface symbol is stored where it belongs — on the operator itself.

---

## Integration and Installation

### Requirements
- **CMake** ≥ 3.21 (optional, only if using CMake/FetchContent/Installation targets)
- **C++23** compatible compiler (MSVC 19.36+, GCC 13+, Clang 16+)

LogicAST is a header-only library, which can be integrated into your project in three different ways:

### 1. FetchContent Integration (CMake)
The easiest way to integrate LogicAST into your CMake project is using `FetchContent`. Add the following to your `CMakeLists.txt`:

```cmake
include(FetchContent)
FetchContent_Declare(
    LogicAST
    GIT_REPOSITORY https://github.com/r-caso/LogicAST.git
    GIT_TAG        v1.1.0
)
FetchContent_MakeAvailable(LogicAST)
```

Then, link against the interface target:

```cmake
target_link_libraries(MyProjectTarget PRIVATE LogicAST::LogicAST)
```

*(Alternatively, you can add the library as a subdirectory via `add_subdirectory(extern/LogicAST)` and link against `LogicAST::LogicAST`)*

### 2. Manual Header Copy
Since LogicAST is a header-only library, you can simply copy the header folder into your project's search path without using CMake:
1. Copy the `include/LogicAST` directory (which contains `LogicAST.hpp`) from this repository to your project's header or third-party include directory (e.g., `include/` or `third_party/`).
2. Make sure this folder is in your compiler's header search paths (e.g., via `target_include_directories(MyProjectTarget PRIVATE third_party/)` in CMake or using the `-I` flag in your compiler options).

The header `LogicAST.hpp` is also provided as an asset of the release.

### 3. System-Wide Installation
Because LogicAST is header-only, no compilation is required. To install the headers system-wide:

```bash
# Configure the project
cmake -B build

# Install the headers
cmake --install build --prefix /usr/local
```

After installation, you can locate and consume the package directly using `find_package` in your project's `CMakeLists.txt`:

```cmake
find_package(LogicAST REQUIRED)
target_link_libraries(MyProjectTarget PRIVATE LogicAST::LogicAST)
```

### 4. Using cmake presets

There are a few presets available for building tests, and for non-system-wide installation. Supported platforms are Windows x64, Linux x64, MacOS arm and x64, and FreeBSD x64. Just issue:

```bash
cmake --preset {PLATFORM}-{BUILD_TYPE}
cmake --install out/build/{PLATFORM}-{BULID_TYPE}
```

For example, to install on Linux to `./out/install/windows-debug`, issue:

```bash
cmake --preset linux-debug
cmake --install out/build/linux-debug
```

---

## Testing

The project includes a GoogleTest-based unit test suite in `tests/expression_test.cpp`.

```bash
# Configure
cmake -B build -S .

# Build
cmake --build build

# Run via CTest
cd build && ctest -C Debug --output-on-failure

# Or run the binary directly
./build/Debug/LogicAST_tests
```

Using presets:

```bash
cmake --preset linux-debug
cmake --build --preset linux-debug
ctest --perset linux-debug
```

---

## License

This project is licensed under the [BSD-3-Clause License](LICENSE).
