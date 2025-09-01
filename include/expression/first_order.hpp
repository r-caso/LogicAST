#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "core.hpp"

namespace iif_sadaf::talk::LogicAST {
    struct Term {
        enum class Type : uint8_t {
            CONSTANT,
            VARIABLE
        };

        std::string literal;
        Type type;
    };

    enum class Quantifier : uint8_t {
        EXISTENTIAL,
        UNIVERSAL
    };

    struct QuantificationNode : public ExpressionNode {
        QuantificationNode(Quantifier quantifier, Term variable, Expression scope);
        void accept(ExpressionVisitor& visitor) const override;

        Quantifier quantifier;
        Term variable;
        Expression scope;
    };

    struct IdentityNode : public ExpressionNode {
        IdentityNode(Term lhs, Term rhs);
        void accept(ExpressionVisitor& visitor) const override;

        Term lhs;
        Term rhs;
    };

    struct PredicationNode : public ExpressionNode {
        PredicationNode(std::string predicate, std::vector<Term> arguments);
        void accept(ExpressionVisitor& visitor) const override;

        std::string predicate;
        std::vector<Term> arguments;
    };

    Expression make_quantification(Quantifier quantifier, Term variable, Expression scope);
    Expression make_identity(Term lhs, Term rhs);
    Expression make_predication(std::string predicate, std::vector<Term> arguments);
} // namespace iif_sadaf::talk::LogicAST