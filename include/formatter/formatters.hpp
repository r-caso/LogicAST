#pragma once

#include <expected>
#include <string>
#include <unordered_map>

#include "expression/core.hpp"
#include "expression/first_order.hpp"
#include "expression/propositional.hpp"

namespace iif_sadaf::talk::LogicAST {
    struct CoreFormatter : public ExpressionVisitor {
        CoreFormatter(const std::unordered_map<Operator, std::string>& operatorToString);
        std::expected<std::string, std::string> format(const Expression& expr);
        void visit(const UnaryNode& expr) override;
        void visit(const BinaryNode& expr) override;

    protected:
        std::unordered_map<Operator, std::string> m_operatorToString;
        std::string m_visitorResult;

        std::expected<std::string, std::string> format_subexpression(const Expression& expr);
    };

    struct PropositionalFormatter : public CoreFormatter {
        PropositionalFormatter(const std::unordered_map<Operator, std::string>& operatorToString);
        void visit(const AtomicNode& expr) override;
    };

    struct FirstOrderFormatter : public CoreFormatter {
        FirstOrderFormatter(const std::unordered_map<Operator, std::string>& operatorToString,
            const std::unordered_map<Quantifier, std::string>& quantifierToString);
        void visit(const QuantificationNode& expr) override;
        void visit(const IdentityNode& expr) override;
        void visit(const PredicationNode& expr) override;

    private:
        std::unordered_map<Quantifier, std::string> m_quantifierToString;
    };

    std::expected<std::string, std::string> format_propositional(const Expression& expr, const std::unordered_map<Operator, std::string>& operatorToString = {});
    std::expected<std::string, std::string> format_first_order(const Expression& expr, const std::unordered_map<Operator, std::string>& operatorToString = {}, const std::unordered_map<Quantifier, std::string>& quantifierToString = {});

} // namespace iif_sadaf::talk::LogicAST