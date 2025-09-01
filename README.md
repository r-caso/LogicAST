# LogicAST

LogicAST is a C++ **Abstract Syntax Tree (AST)** library for representing logical expressions.  

It supports **propositional logic**, **first-order logic**, and **modal/aspect/tense operators** with a clean separation between syntax and operations via the **Visitor pattern**.

## Features

- **AST Nodes** for:
  - Propositional logic (atomic formulas, unary and binary operators)
  - First-order logic (quantification, predication, identity)
  - Rich set of operators, including tense, aspect, modality, and conditionals
- **Visitor-based architecture** for:
  - Formatting expressions
  - Extending with new operations (evaluation, serialization, transformation)
- **Factory functions** for building AST nodes without direct `new` usage
- **Formatters** for:
  - Core expressions (`CoreFormatter`)
  - Propositional logic (`PropositionalFormatter`)
  - First-order logic (`FirstOrderFormatter`)
- Ready for extension to other logics or domains

## Project Structure

```
LogicAST/
├── include/
│   ├── expression/
│   │   ├── core.hpp           # Core AST types, operators, and visitor interface
│   │   ├── propositional.hpp  # Propositional logic AST nodes
│   │   └── first_order.hpp    # First-order logic AST nodes
│   └── formatter/
│       └── formatters.hpp     # Expression formatters
└── src/
```

## Core Concepts

### 1. **Operators**
Defined in `core.hpp` as an `enum class Operator`, including:

- **Logical connectives**: negation, conjunction, disjunction, conditional, biconditional
- **Sentence Mood**: declarative, interrogative, imperative
- **Tense and Aspect**: past, present, future; perfective, imperfective, etc.
- **Counterfactual**: abstract operator for counterfactual morphology
- **Modalities**: necessity, possibility (epistemic, deontic, etc.)

### 2. **AST Nodes**
All nodes derive from `ExpressionNode` and implement:
```cpp
virtual void accept(ExpressionVisitor& visitor) const = 0;
```

#### Available nodes

| Node type            | Description                      | Header file         |
| -------------------- | -------------------------------- | ------------------- |
| `UnaryNode`          | One operand (e.g., negation)     | `core.hpp`          |
| `BinaryNode`         | Two operands (e.g., conjunction) | `core.hpp`          |
| `AtomicNode`         | Atomic proposition               | `propositional.hpp` |
| `QuantificationNode` | ∀, ∃ quantifiers                 | `first_order.hpp`   |
| `PredicationNode`    | Predicate with terms             | `first_order.hpp`   |
| `IdentityNode`       | Equality between terms           | `first_order.hpp`   |

### 3. Visitor Pattern

Operations over expressions are implemented by subclassing ExpressionVisitor.

As an example, you can take a look at the formatters in `formatters.hpp`:
```cpp
struct CoreFormatter : public ExpressionVisitor {
    std::expected<std::string, std::string> format(const Expression& expr);
    void visit(const UnaryNode& expr) override;
    void visit(const BinaryNode& expr) override;
};

struct PropositionalFormatter : public CoreFormatter {
    PropositionalFormatter(const std::unordered_map<Operator, std::string>& operatorToString)
        : CoreFormatter(operatorToString)
    {}

    void visit(const AtomicNode& expr) override;
};

struct FirstOrderFormatter : public CoreFormatter {
    FirstOrderFormatter(const std::unordered_map<Operator, std::string>& operatorToString,
                        const std::unordered_map<Quantifier, std::string>& quantifierToString);

    void visit(const IdentityNode& expr) override;
    void visit(const QuantificationNode& expr) override;
    void visit(const PredicationNode& expr) override;

private:
    std::unordered_map<Quantifier, std::string> m_quantifierToString;
};
```

## Building

### Requirements

- **CMake** ≥ 3.25
- **C++23** compatible compiler

### Steps
```bash
git clone https://github.com/yourusername/LogicAST.git
cd LogicAST
mkdir build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
cmake --build .
```

### Install
```bash
cmake --install . --prefix /your/install/path
```

## Usage example
```cpp
#include <iostream>
#include <unordered_map>

#include <LogicAST/expression/core.hpp>
#include <LogicAST/expression/propositional.hpp>
#include <LogicAST/formatters/formatters.hpp>

namespace istk = iif_sadaf::talk;

int main() {
    // Build (p ∧ ¬q)
    auto p = istk::LogicAST::make_atomic("p");
    auto q = istk::LogicAST::make_atomic("q");
    auto not_q = istk::LogicAST::make_unary(istk::LogicAST::Operator::NEGATION, q);
    auto expr = istk::LogicAST::make_binary(istk::LogicAST::Operator::CONJUNCTION, p, not_q);

    // Prepare formatter
    std::unordered_map<istk::LogicAST::Operator, std::string> opStrings = {
        {istk::LogicAST::Operator::NEGATION, "¬"},
        {istk::LogicAST::Operator::CONJUNCTION, "∧"}
    };

    istk::LogicAST::PropositionalFormatter formatter(opStrings);
    auto result = formatter.format(expr);

    if (result) {
        std::cout << "Expression: " << *result << "\n"; // p ∧ ¬q
    } else {
        std::cerr << "Formatting error: " << result.error() << "\n";
    }
}
```
You can also the convenience header `#include <LogicAST/LogicAST.hpp>`, which simply pulls everything in.

The library also contains two convenience functions for formatting:
```cpp
std::expected<std::string, std::string> format_propositional(const Expression& expr, const std::unordered_map<Operator, std::string>& operatorToString = {});
std::expected<std::string, std::string> format_first_order(const Expression& expr, const std::unordered_map<Operator, std::string>& operatorToString = {}, const std::unordered_map<Quantifier, std::string>& quantifierToString = {});
```
They come with their own default ways of spelling out the operators and quantifiers recognized by the library. You can use them by relying on the default spell out, or by providing your own, custom spell-out map:
```cpp
const auto maybe_propositional_format = istk::LogicAST::format_propositional(expr);
const auto maybe_first_order_format = istk::LogicAST::format_first_order(expr, my_operator_map, my_quantifier_map);
```
For reference, the default spell-out maps are the following:

| Operator                               | String  |
|----------------------------------------|---------|
| `Operator::NEGATION`                   | ¬       |
| `Operator::CONJUNCTION`                | ∧       |
| `Operator::DISJUNCTION`                | ∨       |
| `Operator::DISJUNCTION_INCLUSIVE`      | ∨       |
| `Operator::DISJUNCTION_EXCLUSIVE`      | ⊕       |
| `Operator::CONDITIONAL`                | →       |
| `Operator::CONDITIONAL_MATERIAL`       | ⊃       |
| `Operator::CONDITIONAL_STRICT`         | ⥽       |
| `Operator::CONDITIONAL_INDICATIVE`     | →       |
| `Operator::CONDITIONAL_DEFEASIBLE`     | ⇒       |
| `Operator::BICONDITIONAL`              | ↔       |
| `Operator::BICONDITIONAL_MATERIAL`     | ↔       |
| `Operator::BICONDITIONAL_STRICT`       | ⇔       |
| `Operator::MOOD_DECL`                  | [DECL]    |
| `Operator::MOOD_INT`                   | [INT]     |
| `Operator::MOOD_IMP`                   | [IMP]     |
| `Operator::TENSE_PAST`                 | [PST]     |
| `Operator::TENSE_PRESENT`              | [PRS]     |
| `Operator::TENSE_FUTURE`               | [FUT]     |
| `Operator::ASPECT_PERFECTIVE`          | [PFV]     |
| `Operator::ASPECT_IMPERFECTIVE`        | [IMPF]    |
| `Operator::ASPECT_PROGRESSIVE`         | [PRG]     |
| `Operator::ASPECT_PERFECT`             | [PERF]    |
| `Operator::ASPECT_PROSPECTIVE`         | [PRSP]    |
| `Operator::ASPECT_HABITUAL`            | [HAB]     |
| `Operator::ASPECT_INCEPTIVE`           | [INC]    |
| `Operator::ASPECT_TERMINATIVE`         | [TERM]    |
| `Operator::COUNTERFACTUAL`             | [CF]      |
| `Operator::MODAL_NECESSITY`            | □       |
| `Operator::MODAL_NECESSITY_EPISTEMIC`  | □_e     |
| `Operator::MODAL_NECESSITY_EPISTEMIC_STRONG` | □_es |
| `Operator::MODAL_NECESSITY_EPISTEMIC_WEAK`   | □_ew |
| `Operator::MODAL_NECESSITY_DEONTIC`    | □_d     |
| `Operator::MODAL_NECESSITY_DEONTIC_STRONG`   | □_ds |
| `Operator::MODAL_NECESSITY_DEONTIC_WEAK`     | □_dw |
| `Operator::MODAL_POSSIBILITY`          | ◇       |
| `Operator::MODAL_POSSIBILITY_EPISTEMIC`| ◇_e    |
| `Operator::MODAL_POSSIBILITY_DEONTIC`  | ◇_d     |

| Quantifier                             | String  |
|----------------------------------------|---------|
| `Quantifier::EXISTENTIAL`              | ∃      |
| `Quantifier::UNIVERSAL`                | ∀      |

## Contributing

Contributions are more than welcome. If you want to contribute, please do the following:

1. Fork the repository.
2. Create a new branch: `git checkout -b feature-name`.
3. Make your changes.
4. Push your branch: `git push origin feature-name`.
5. Create a pull request.

### Extending
#### Adding a New Operator
1. Add an entry to enum class Operator in `core.hpp`.
2. Update your `operatorToString` mapping.
3. Handle it in your `ExpressionVisitor` subclass (if needed).

#### Adding a New Node Type
1. Create a new struct inheriting from `ExpressionNode`.
2. Implement `accept(ExpressionVisitor&) const`.
3. Update visitors that need to handle it.

## License

This project is licensed under the [BSD-3-Clause](LICENSE).
