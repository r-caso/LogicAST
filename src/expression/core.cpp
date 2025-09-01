#include "expression/core.hpp"

namespace iif_sadaf::talk::LogicAST {
    UnaryNode::UnaryNode(Operator op, Expression scope)
        : op(op), scope(std::move(scope))
    { }

    void UnaryNode::accept(ExpressionVisitor& visitor) const
    {
        visitor.visit(*this);
    }

    BinaryNode::BinaryNode(Operator op, Expression lhs, Expression rhs)
        : op(op), lhs(std::move(lhs)), rhs(std::move(rhs))
    { }

    void BinaryNode::accept(ExpressionVisitor& visitor) const
    {
        visitor.visit(*this);
    }

    Expression make_unary(Operator op, Expression scope)
    {
        return std::make_shared<UnaryNode>(op, scope);
    }

    Expression make_binary(Operator op, Expression lhs, Expression rhs)
    {
        return std::make_shared<BinaryNode>(op, lhs, rhs);
    }
} // namespace iif_sadaf::talk::LogicAST