#include "expression/first_order.hpp"

namespace iif_sadaf::talk::LogicAST {
    QuantificationNode::QuantificationNode(Quantifier quantifier, Term variable, Expression scope)
        : quantifier(quantifier), variable(std::move(variable)), scope(std::move(scope))
    { }

    void QuantificationNode::accept(ExpressionVisitor& visitor) const
    {
        visitor.visit(*this);
    }

    IdentityNode::IdentityNode(Term lhs, Term rhs)
        : lhs(std::move(lhs)), rhs(std::move(rhs))
    { }

    void IdentityNode::accept(ExpressionVisitor& visitor) const
    {
        visitor.visit(*this);
    }

    PredicationNode::PredicationNode(std::string predicate, std::vector<Term> arguments)
        : predicate(std::move(predicate)), arguments(std::move(arguments))
    { }

    void PredicationNode::accept(ExpressionVisitor& visitor) const
    {
        visitor.visit(*this);
    }

    Expression make_quantification(Quantifier quantifier, Term variable, Expression scope)
    {
        return std::make_shared<QuantificationNode>(quantifier, std::move(variable), std::move(scope));
    }

    Expression make_identity(Term lhs, Term rhs)
    {
        return std::make_shared<IdentityNode>(std::move(lhs), std::move(rhs));
    }

    Expression make_predication(std::string predicate, std::vector<Term> arguments)
    {
        return std::make_shared<PredicationNode>(std::move(predicate), std::move(arguments));
    }
} // namespace iif_sadaf::talk::LogicAST