#pragma once

#include <string>

#include "core.hpp"

namespace iif_sadaf::talk::LogicAST {
    struct AtomicNode : public ExpressionNode {
        AtomicNode(std::string literal);
        void accept(ExpressionVisitor& visitor) const override;

        std::string literal;
    };

    Expression make_atomic(std::string name);
} // namespace iif_sadaf::talk::LogicAST