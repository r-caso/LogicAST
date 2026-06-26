#pragma once

#include <cassert>
#include <memory>
#include <stdexcept>
#include <string>
#include <string_view>
#include <unordered_set>
#include <vector>

namespace iif_sadaf::talk::LogicAST {

    /// Visitor helper
    template<class... Ts>
    struct overloaded : Ts... { using Ts::operator()...; };

    // ---------------------------------------------------------------------------
    // Type registry
    // 
    /// Holds a validated set of type tags for one category (terms, operators,
    /// quantifiers). All registration happens before parsing; lookups are O(1).
    /// Tags are case-sensitive, non-empty strings, e.g. "VARIABLE", "NECESSITY".
    class TypeRegistry {
    public:
        void register_type(std::string tag) {
            if (tag.empty())
                throw std::invalid_argument("Type tag must be non-empty.");
            tags_.insert(std::move(tag));
        }

        [[nodiscard]] bool is_registered(std::string_view tag) const {
            return tags_.count(std::string(tag)) > 0;
        }

        void validate(std::string_view tag, std::string_view category) const {
            if (!is_registered(tag))
                throw std::invalid_argument(
                    std::string(category) + ": unknown type tag \"" +
                    std::string(tag) + "\".");
        }

    private:
        std::unordered_set<std::string> tags_;
    };

    /// Describes a logical/modal operator.
    ///
    /// `name`    is the semantic identity (e.g. "NEGATION", "NECESSITY",
    ///           "MATERIAL_CONDITIONAL").
    struct Operator {
        std::string name;

        [[nodiscard]] bool operator==(const Operator&) const = default;
    };

    // ---------------------------------------------------------------------------
    // Term
    /// A logical term: constant, variable, pronoun, trace, or any extension.
    ///
    /// The open type tag lives in `type`; use `is_type()` for portable queries
    /// instead of hardcoded string comparisons at call sites.
    struct Term {
        std::string literal;
        std::string type; ///< Validated against TermRegistry at construction.

        [[nodiscard]] bool is_type(std::string_view tag) const {
            return type == tag;
        }

        [[nodiscard]] bool operator==(const Term&) const = default;
        [[nodiscard]] std::string to_string() const { return literal; }
    };

    // ---------------------------------------------------------------------------
    // Quantifier
    /// A logical quantifier, e.g. universal, existential, generalised, etc.
    ///
    /// Like Operator, only the semantic identity is stored.
    struct Quantifier {
        std::string name; ///< e.g. "UNIVERSAL", "EXISTENTIAL", "MOST"

        [[nodiscard]] bool operator==(const Quantifier&) const = default;
    };

    // ---------------------------------------------------------------------------
    // Forward declarations for recursive Expression variant
    // ---------------------------------------------------------------------------

    struct Atomic;
    struct Identity;
    struct Predication;
    struct Unary;
    struct Binary;
    struct Quantification;

    // ---------------------------------------------------------------------------
    // Expression
    // ---------------------------------------------------------------------------

    /// The central recursive type.
    ///
    /// Atomic is stored by value because it is a leaf with no sub-expressions;
    /// all other nodes are behind unique_ptr to keep the variant size bounded and
    /// to make the recursive definition well-formed.
    ///
    /// Consequence: Expression is move-only.  If you need value semantics,
    /// replace unique_ptr with shared_ptr or add an explicit deep_copy().
    using Expression = std::variant<
        std::unique_ptr<Atomic>,
        std::unique_ptr<Identity>,
        std::unique_ptr<Predication>,
        std::unique_ptr<Unary>,
        std::unique_ptr<Binary>,
        std::unique_ptr<Quantification>
    >;

    // ---------------------------------------------------------------------------
    // AST node definitions
    // ---------------------------------------------------------------------------

    struct Atomic {
        explicit Atomic(std::string literal)
            : literal(std::move(literal))
        {}

        std::string literal;

        [[nodiscard]] std::string to_string() const { return literal; }
    };

    struct Identity {
        Identity(Term lhs, Term rhs)
            : lhs(std::move(lhs)), rhs(std::move(rhs))
        {}

        Term lhs;
        Term rhs;
    };

    struct Predication {
        Predication(std::string predicate, std::vector<Term> arguments)
            : predicate(std::move(predicate)), arguments(std::move(arguments))
        {}

        std::string predicate;
        std::vector<Term> arguments;
    };

    struct Unary {
        Unary(Operator op, Expression&& scope)
            : op(std::move(op)), scope(std::move(scope))
        {}

        Operator   op;
        Expression scope;
    };

    struct Binary {
        Binary(Operator op, Expression&& lhs, Expression&& rhs)
            : op(std::move(op)), lhs(std::move(lhs)), rhs(std::move(rhs))
        {}

        Operator   op;
        Expression lhs;
        Expression rhs;
    };

    struct Quantification {
        /// `variable` must carry the type tag that the caller's TypeRegistry
        /// treats as a bindable variable (e.g. "VARIABLE").  The precondition
        /// is stated here but cannot be checked without a registry reference;
        /// enforce it in the factory below.
        Quantification(Quantifier quantifier, Term variable, Expression&& scope)
            : quantifier(std::move(quantifier))
            , variable(std::move(variable))
            , scope(std::move(scope))
        {}

        Quantifier quantifier;
        Term       variable;
        Expression scope;
    };

    // ---------------------------------------------------------------------------
    // Factory
    // ---------------------------------------------------------------------------

    /// Validates inputs against the supplied registries and constructs AST nodes.
    /// All construction should go through here so that type-tag errors are caught
    /// at the point of construction, not discovered later during inference.
    class ExpressionFactory {
    public:
        ExpressionFactory(
            const TypeRegistry& term_types,
            const TypeRegistry& operator_names,
            const TypeRegistry& quantifier_names,
            std::string         variable_tag   ///< The tag that marks bindable vars.
        )
            : term_types_(term_types)
            , operator_names_(operator_names)
            , quantifier_names_(quantifier_names)
            , variable_tag_(std::move(variable_tag))
        {}

        // -- Leaves --------------------------------------------------------------

        [[nodiscard]] Expression make_atomic(std::string literal) const {
            return std::make_unique<Atomic>(std::move(literal));
        }

        [[nodiscard]] Expression make_term_expression(Term term) const {
            validate_term(term);
            // Terms are not standalone Expressions in this grammar, but expose
            // validation so callers building Predication etc. can use it.
            return make_atomic(term.literal); // adjust if Term nodes are added.
        }

        // -- Compound nodes ------------------------------------------------------

        [[nodiscard]] Expression make_identity(Term lhs, Term rhs) const {
            validate_term(lhs);
            validate_term(rhs);
            return std::make_unique<Identity>(std::move(lhs), std::move(rhs));
        }

        [[nodiscard]] Expression make_predication(
            std::string        predicate,
            std::vector<Term>  arguments) const
        {
            for (const auto& arg : arguments)
                validate_term(arg);
            return std::make_unique<Predication>(
                std::move(predicate), std::move(arguments));
        }

        [[nodiscard]] Expression make_unary(
            Operator   op,
            Expression scope) const
        {
            validate_operator(op);
            return std::make_unique<Unary>(
                std::move(op), std::move(scope));
        }

        [[nodiscard]] Expression make_binary(
            Operator   op,
            Expression lhs,
            Expression rhs) const
        {
            validate_operator(op);
            return std::make_unique<Binary>(
                std::move(op), std::move(lhs), std::move(rhs));
        }

        [[nodiscard]] Expression make_quantification(
            Quantifier quantifier,
            Term       variable,
            Expression scope) const
        {
            validate_quantifier(quantifier);
            validate_term(variable);
            if (!variable.is_type(variable_tag_))
                throw std::invalid_argument(
                    "Quantification requires a bindable variable (type \"" +
                    variable_tag_ + "\"), got \"" + variable.type + "\".");
            return std::make_unique<Quantification>(
                std::move(quantifier), std::move(variable), std::move(scope));
        }

    private:
        const TypeRegistry& term_types_;
        const TypeRegistry& operator_names_;
        const TypeRegistry& quantifier_names_;
        std::string         variable_tag_;

        void validate_term(const Term& t) const {
            term_types_.validate(t.type, "Term");
        }
        void validate_operator(const Operator& op) const {
            operator_names_.validate(op.name, "Operator");
        }
        void validate_quantifier(const Quantifier& q) const {
            quantifier_names_.validate(q.name, "Quantifier");
        }
    };

} // namespace iif_sadaf::talk::LogicAST