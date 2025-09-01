#pragma once

#include <memory>

namespace iif_sadaf::talk::LogicAST {
    enum class Operator : uint8_t {
        NEGATION,
        CONJUNCTION,
        DISJUNCTION,
        DISJUNCTION_INCLUSIVE,
        DISJUNCTION_EXCLUSIVE,
        CONDITIONAL,
        CONDITIONAL_MATERIAL,
        CONDITIONAL_STRICT,
        CONDITIONAL_INDICATIVE,
        CONDITIONAL_DEFEASIBLE,
        BICONDITIONAL,
        BICONDITIONAL_MATERIAL,
        BICONDITIONAL_STRICT,

        MOOD_DECL,
        MOOD_INT,
        MOOD_IMP,

        TENSE_PAST,
        TENSE_PRESENT,
        TENSE_FUTURE,

        ASPECT_PERFECTIVE,
        ASPECT_IMPERFECTIVE,
        ASPECT_PROGRESSIVE,
        ASPECT_PERFECT,
        ASPECT_PROSPECTIVE,
        ASPECT_HABITUAL,
        ASPECT_INCEPTIVE,
        ASPECT_TERMINATIVE,

        COUNTERFACTUAL,

        MODAL_NECESSITY,
        MODAL_NECESSITY_EPISTEMIC,
        MODAL_NECESSITY_EPISTEMIC_STRONG,
        MODAL_NECESSITY_EPISTEMIC_WEAK,
        MODAL_NECESSITY_DEONTIC,
        MODAL_NECESSITY_DEONTIC_STRONG,
        MODAL_NECESSITY_DEONTIC_WEAK,
        MODAL_POSSIBILITY,
        MODAL_POSSIBILITY_EPISTEMIC,
        MODAL_POSSIBILITY_DEONTIC,
    };

    struct ExpressionVisitor;
    struct ExpressionNode {
        virtual ~ExpressionNode() = default;
        virtual void accept(ExpressionVisitor& visitor) const = 0;
    };

    struct UnaryNode;
    struct BinaryNode;
    struct AtomicNode;
    struct QuantificationNode;
    struct PredicationNode;
    struct IdentityNode;

    struct ExpressionVisitor {
        virtual ~ExpressionVisitor() = default;

        virtual void visit(const UnaryNode&) = 0;
        virtual void visit(const BinaryNode&) = 0;

        virtual void visit(const AtomicNode&) {};
        virtual void visit(const PredicationNode&) {};
        virtual void visit(const IdentityNode&) {};
        virtual void visit(const QuantificationNode&) {};
    };

    using Expression = std::shared_ptr<ExpressionNode>;

    struct UnaryNode : public ExpressionNode {
        UnaryNode(Operator op, Expression scope);
        void accept(ExpressionVisitor& visitor) const override;

        Operator op;
        Expression scope;
    };

    struct BinaryNode : public ExpressionNode {
        BinaryNode(Operator op, Expression lhs, Expression rhs);
        void accept(ExpressionVisitor& visitor) const override;

        Operator op;
        Expression lhs;
        Expression rhs;
    };

    Expression make_unary(Operator op, Expression scope);
    Expression make_binary(Operator op, Expression lhs, Expression rhs);
} // namespace iif_sadaf::talk::LogicAST