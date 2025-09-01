#include "expression/propositional.hpp"

namespace iif_sadaf::talk::LogicAST {
    AtomicNode::AtomicNode(std::string literal)
        : literal(std::move(literal))
    { }

    void AtomicNode::accept(ExpressionVisitor& visitor) const
    {
        visitor.visit(*this);
    }

    Expression make_atomic(std::string name) {
        return std::make_shared<AtomicNode>(std::move(name));
    }
} // namespace iif_sadaf::talk::LogicAST