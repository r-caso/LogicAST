#pragma once

#include <memory>
#include <stdexcept>
#include <string>
#include <string_view>
#include <unordered_set>
#include <variant>
#include <vector>

namespace iif_sadaf::talk::LogicAST {

// ---------------------------------------------------------------------------
// Utilities
// ---------------------------------------------------------------------------

/// Composes lambdas into a single callable for use with std::visit.
template<class... Ts>
struct overloaded : Ts... { using Ts::operator()...; };

// ---------------------------------------------------------------------------
// Registries
// ---------------------------------------------------------------------------

/// Holds a validated, open-ended set of type tags for one syntactic category.
/// Register all valid tags before parsing begins; any unknown tag then throws
/// at node-construction time rather than silently propagating into inference.
///
/// Tags are case-sensitive non-empty strings, e.g. "VARIABLE", "NECESSITY".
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

    /// Throws std::invalid_argument if the tag is not registered.
    void validate(std::string_view tag, std::string_view category) const {
        if (!is_registered(tag))
            throw std::invalid_argument(
                std::string(category) + ": unknown type tag \"" +
                std::string(tag) + "\".");
    }

private:
    std::unordered_set<std::string> tags_;
};

/// Bundles the three per-category registries and the variable tag together so
/// factory functions receive a single context argument.
struct ParseContext {
    TypeRegistry term_types;
    TypeRegistry operator_names;
    TypeRegistry quantifier_names;
    std::string  variable_tag; ///< The tag that marks bindable variables.
};

// ---------------------------------------------------------------------------
// Operator
// ---------------------------------------------------------------------------

/// A logical or modal operator.
///
/// `name`    carries the semantic identity (e.g. "NEGATION", "NECESSITY",
///           "MATERIAL_CONDITIONAL"). Arity is encoded by the AST node
///           (Unary vs Binary), not stored here.
/// `literal` is the surface symbol (e.g. "¬", "□", "→"). It belongs to the
///           presentation layer; it is kept here for round-tripping but plays
///           no role in inference or tree structure.
struct Operator {
    std::string name;
    std::string literal;

    [[nodiscard]] bool operator==(const Operator&) const = default;
};

// ---------------------------------------------------------------------------
// Term
// ---------------------------------------------------------------------------

/// A logical term: constant, variable, pronoun, trace, or any extension.
///
/// `literal` is the surface form and the identity of the term — two terms
///           with different literals are different terms even if same type.
/// `type`    is an open tag validated against ParseContext::term_types.
///           Use is_type() at call sites rather than raw string comparison.
struct Term {
    std::string literal;
    std::string type;

    [[nodiscard]] bool is_type(std::string_view tag) const {
        return type == tag;
    }

    [[nodiscard]] bool operator==(const Term&) const = default;
    [[nodiscard]] std::string to_string() const { return literal; }
};

// ---------------------------------------------------------------------------
// Quantifier
// ---------------------------------------------------------------------------

/// A logical quantifier (universal, existential, generalised, etc.).
///
/// `name`    is the semantic identity (e.g. "UNIVERSAL", "MOST").
/// `literal` is the surface symbol, kept for round-tripping only.
struct Quantifier {
    std::string name;
    std::string literal;

    [[nodiscard]] bool operator==(const Quantifier&) const = default;
};

// ---------------------------------------------------------------------------
// Forward declarations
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

/// The central recursive sum type.
///
/// Atomic is stored by value (it is a leaf; no sub-expressions).
/// All other nodes are behind unique_ptr to keep sizeof(Expression) bounded
/// and to make the recursive definition well-formed.
///
/// Expression is therefore move-only. For value semantics, replace
/// unique_ptr with shared_ptr or implement an explicit deep_copy().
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

/// A propositional atom or any other leaf formula (e.g. "P", "rain").
struct Atomic {
    Atomic(std::string literal);

    [[nodiscard]] std::string to_string() const { return literal; }

    std::string literal;
};

/// t1 = t2
struct Identity {
    Identity(Term lhs, Term rhs);

    Term lhs;
    Term rhs;
};

/// P(t1, t2, ..., tn)
struct Predication {
    Predication(std::string predicate, std::vector<Term> arguments);

    std::string       predicate;
    std::vector<Term> arguments;
};

/// op φ  (negation, modal box/diamond, etc.)
struct Unary {
    Unary(Operator op, Expression&& scope);

    Operator   op;
    Expression scope;
};

/// φ op ψ  (conjunction, disjunction, conditional, etc.)
struct Binary {
    Binary(Operator op, Expression&& lhs, Expression&& rhs);

    Operator   op;
    Expression lhs;
    Expression rhs;
};

/// Q x . φ
struct Quantification {
    Quantification(Quantifier quantifier, Term variable, Expression&& scope);

    Quantifier quantifier;
    Term       variable;   ///< Guaranteed to carry ParseContext::variable_tag.
    Expression scope;
};

inline Atomic::Atomic(std::string literal)
    : literal(std::move(literal))
{}

inline Identity::Identity(Term lhs, Term rhs)
    : lhs(std::move(lhs)), rhs(std::move(rhs))
{}

inline Predication::Predication(std::string predicate, std::vector<Term> arguments)
    : predicate(std::move(predicate)), arguments(std::move(arguments))
{}

inline Unary::Unary(Operator op, Expression&& scope)
    : op(std::move(op)), scope(std::move(scope))
{}

inline Binary::Binary(Operator op, Expression&& lhs, Expression&& rhs)
    : op(std::move(op)), lhs(std::move(lhs)), rhs(std::move(rhs))
{}

inline Quantification::Quantification(Quantifier quantifier, Term variable, Expression&& scope)
    : quantifier(std::move(quantifier))
    , variable(std::move(variable))
    , scope(std::move(scope))
{}

// ---------------------------------------------------------------------------
// Factory function definitions
// ---------------------------------------------------------------------------

inline Expression make_atomic(std::string literal)
{
    return std::make_unique<Atomic>(std::move(literal));
}

inline Expression make_identity(const ParseContext& ctx, Term lhs, Term rhs)
{
    ctx.term_types.validate(lhs.type, "Term");
    ctx.term_types.validate(rhs.type, "Term");
    return std::make_unique<Identity>(std::move(lhs), std::move(rhs));
}

inline Expression make_predication(
    const ParseContext& ctx,
    std::string         predicate,
    std::vector<Term>   arguments)
{
    for (const auto& arg : arguments)
        ctx.term_types.validate(arg.type, "Term");
    return std::make_unique<Predication>(std::move(predicate), std::move(arguments));
}

inline Expression make_unary(
    const ParseContext& ctx, Operator op, Expression scope)
{
    ctx.operator_names.validate(op.name, "Operator");
    return std::make_unique<Unary>(std::move(op), std::move(scope));
}

inline Expression make_binary(
    const ParseContext& ctx, Operator op, Expression lhs, Expression rhs)
{
    ctx.operator_names.validate(op.name, "Operator");
    return std::make_unique<Binary>(std::move(op), std::move(lhs), std::move(rhs));
}

inline Expression make_quantification(
    const ParseContext& ctx, Quantifier quantifier, Term variable, Expression scope)
{
    ctx.quantifier_names.validate(quantifier.name, "Quantifier");
    ctx.term_types.validate(variable.type, "Term");
    if (!variable.is_type(ctx.variable_tag))
        throw std::invalid_argument(
            "Quantification requires a bindable variable (type \"" +
            ctx.variable_tag + "\"), got \"" + variable.type + "\".");
    return std::make_unique<Quantification>(
        std::move(quantifier), std::move(variable), std::move(scope));
	// ---------------------------------------------------------------------------
	// Query functions
	// ---------------------------------------------------------------------------

	inline bool is_atomic(const Expression& expr)
	{
		return std::holds_alternative<std::unique_ptr<Atomic>>(expr);
	}

	inline bool is_predication(const Expression& expr)
	{
		return std::holds_alternative<std::unique_ptr<Predication>>(expr);
	}

	inline bool is_identity(const Expression& expr)
	{
		return std::holds_alternative<std::unique_ptr<Identity>>(expr);
	}

	inline bool is_unary(const Expression& expr)
	{
		return std::holds_alternative<std::unique_ptr<Unary>>(expr);
	}

	inline bool is_binary(const Expression& expr)
	{
		return std::holds_alternative<std::unique_ptr<Binary>>(expr);
	}

	inline bool is_quantification(const Expression& expr)
	{
		return std::holds_alternative<std::unique_ptr<Quantification>>(expr);
}

	// ---------------------------------------------------------------------------
	// Expressiong cloning function
	// ---------------------------------------------------------------------------

	inline Expression clone(const Expression& expression)
	{
		return std::visit(overloaded{
			[&](const std::unique_ptr<Atomic>& a) -> Expression {
				return std::make_unique<Atomic>(a->literal);
			},
			[&](const std::unique_ptr<Identity>& i) -> Expression {
				return std::make_unique<Identity>(i->lhs, i->rhs);
			},
			[&](const std::unique_ptr<Predication>& p) -> Expression {
				return std::make_unique<Predication>(p->predicate, p->arguments);
			},
			[&](const std::unique_ptr<Unary>& u) -> Expression {
				return std::make_unique<Unary>(u->op, clone(u->scope));
			},
			[&](const std::unique_ptr<Binary>& b) -> Expression {
				return std::make_unique<Binary>(b->op, clone(b->lhs), clone(b->rhs));
			},
			[&](const std::unique_ptr<Quantification>& q) -> Expression {
				return std::make_unique<Quantification>(q->quantifier, q->variable, clone(q->scope));
			}
		}, expression);
	}
} // namespace iif_sadaf::talk::LogicAST
