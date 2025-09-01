#include "formatter/formatters.hpp"

#include <format>

namespace iif_sadaf::talk::LogicAST {
    CoreFormatter::CoreFormatter(const std::unordered_map<Operator, std::string>& operatorToString)
        : m_operatorToString(operatorToString)
    { }

    std::expected<std::string, std::string> CoreFormatter::format(const Expression& expr)
    {
        try {
            m_visitorResult.clear();
            expr->accept(*this);
            return std::move(m_visitorResult);
        }
        catch (const std::runtime_error& e) {
            return std::unexpected(e.what());
        }
    }

    void CoreFormatter::visit(const UnaryNode& expr)
    {
        auto maybe_scope_result = format_subexpression(expr.scope);
        if (!maybe_scope_result) {
            throw std::runtime_error(maybe_scope_result.error());
        }

        if (!m_operatorToString.contains(expr.op)) {
            throw std::runtime_error(std::format("Operator {} not present in map", static_cast<uint8_t>(expr.op)));
        }

        if (auto* identity = dynamic_cast<const IdentityNode*>(expr.scope.get())) {
            if (expr.op == Operator::NEGATION) {
                const std::string::size_type pos = maybe_scope_result.value().find('=');
                if (pos == std::string::npos) {
                    throw std::runtime_error("IdentityNode without '=' during negation formatting");
                }
                std::string scope_result = maybe_scope_result.value();
                scope_result.replace(pos, 1, "≠");
                m_visitorResult = std::move(scope_result);
                return;
            }
        }

        m_visitorResult = std::format("{}{}", m_operatorToString.at(expr.op), maybe_scope_result.value());
    }

    void CoreFormatter::visit(const BinaryNode& expr)
    {
        const auto maybe_lhs_result = format_subexpression(expr.lhs);
        if (!maybe_lhs_result) {
            throw std::runtime_error(maybe_lhs_result.error());
        }

        const auto maybe_rhs_result = format_subexpression(expr.rhs);
        if (!maybe_rhs_result) {
            throw std::runtime_error(maybe_rhs_result.error());
        }

        if (!m_operatorToString.contains(expr.op)) {
            throw std::runtime_error(std::format("Operator {} not present in map", static_cast<uint8_t>(expr.op)));
        }

        m_visitorResult = std::format("({} {} {})", maybe_lhs_result.value(), m_operatorToString.at(expr.op), maybe_rhs_result.value());
    }

    std::expected<std::string, std::string> CoreFormatter::format_subexpression(const Expression& expr) {
        try {
            std::string saved_result = m_visitorResult;
            m_visitorResult.clear();
            expr->accept(*this);
            std::string result = m_visitorResult;
            m_visitorResult = saved_result;
            return result;
        }
        catch (const std::runtime_error& e) {
            return std::unexpected(e.what());
        }
    }

    PropositionalFormatter::PropositionalFormatter(const std::unordered_map<Operator, std::string>& operatorToString)
        : CoreFormatter(operatorToString)
    { }

    void PropositionalFormatter::visit(const AtomicNode& expr)
    {
        m_visitorResult = expr.literal;
    }


    FirstOrderFormatter::FirstOrderFormatter(const std::unordered_map<Operator, std::string>& operatorToString,
        const std::unordered_map<Quantifier, std::string>& quantifierToString)
        : CoreFormatter(operatorToString)
        , m_quantifierToString(quantifierToString)
    { }

    void FirstOrderFormatter::visit(const QuantificationNode& expr)
    {
        const auto maybe_scope_result = format_subexpression(expr.scope);
        if (!maybe_scope_result) {
            throw std::runtime_error(maybe_scope_result.error());
        }

        if (!m_quantifierToString.contains(expr.quantifier)) {
            throw std::runtime_error(std::format("Quantifier {} not present in map", static_cast<uint8_t>(expr.quantifier)));
        }

        m_visitorResult = std::format("{}{} {}", m_quantifierToString[expr.quantifier], expr.variable.literal, maybe_scope_result.value());
    }

    void FirstOrderFormatter::visit(const IdentityNode& expr)
    {
        m_visitorResult = std::format("{} = {}", expr.lhs.literal, expr.rhs.literal);
    }

    void FirstOrderFormatter::visit(const PredicationNode& expr)
    {
        std::string arg_str;

        const size_t arg_count = expr.arguments.size();

        for (size_t i = 0; i < arg_count; ++i) {
            if (i > 0) {
                arg_str += ", ";
            }
            arg_str += expr.arguments[i].literal;
        }

        m_visitorResult = std::format("{}({})", expr.predicate, arg_str);
    }

    namespace {
        const std::unordered_map<Operator, std::string> defaultOperatorToStringMap = {
            { Operator::NEGATION, ""},
            { Operator::CONJUNCTION, "∧"},
            { Operator::DISJUNCTION, "∨"},
            { Operator::DISJUNCTION_INCLUSIVE, "∨"},
            { Operator::DISJUNCTION_EXCLUSIVE, "⊕"},
            { Operator::CONDITIONAL, "→"},
            { Operator::CONDITIONAL_MATERIAL, "⊃"},
            { Operator::CONDITIONAL_STRICT, "⥽"},
            { Operator::CONDITIONAL_INDICATIVE, "→"},
            { Operator::CONDITIONAL_DEFEASIBLE, "⇒"},
            { Operator::BICONDITIONAL, "↔"},
            { Operator::BICONDITIONAL_MATERIAL, "↔"},
            { Operator::BICONDITIONAL_STRICT, "⇔"},
            { Operator::MOOD_DECL, "[DECL]"},
            { Operator::MOOD_INT, "[INT]"},
            { Operator::MOOD_IMP, "[IMP]"},
            { Operator::TENSE_PAST, "[PST]"},
            { Operator::TENSE_PRESENT, "[PRS]"},
            { Operator::TENSE_FUTURE, "[FUT]"},
            { Operator::ASPECT_PERFECTIVE, "[PFV]"},
            { Operator::ASPECT_IMPERFECTIVE, "[IMPF]"},
            { Operator::ASPECT_PROGRESSIVE, "[PRG]"},
            { Operator::ASPECT_PERFECT, "[PERF]"},
            { Operator::ASPECT_PROSPECTIVE, "[PRSP]"},
            { Operator::ASPECT_HABITUAL, "[HAB]"},
            { Operator::ASPECT_INCEPTIVE, "[INC]"},
            { Operator::ASPECT_TERMINATIVE, "[TERM]"},
            { Operator::COUNTERFACTUAL, "[CF]"},
            { Operator::MODAL_NECESSITY, "□"},
            { Operator::MODAL_NECESSITY_EPISTEMIC, "□_e"},
            { Operator::MODAL_NECESSITY_EPISTEMIC_STRONG, "□_es"},
            { Operator::MODAL_NECESSITY_EPISTEMIC_WEAK, "□_ew"},
            { Operator::MODAL_NECESSITY_DEONTIC, "□_d"},
            { Operator::MODAL_NECESSITY_DEONTIC_STRONG, "□_ds"},
            { Operator::MODAL_NECESSITY_DEONTIC_WEAK, "□_dw"},
            { Operator::MODAL_POSSIBILITY, "◇"},
            { Operator::MODAL_POSSIBILITY_EPISTEMIC, "◇_e"},
            { Operator::MODAL_POSSIBILITY_DEONTIC, "◇_d"},
        };

        const std::unordered_map<Quantifier, std::string> defaultQuantifierToStringMap = {
            {Quantifier::EXISTENTIAL, "∃"},
            {Quantifier::UNIVERSAL, "∀"},
        };
    }

    std::expected<std::string, std::string> format_propositional(const Expression& expr, const std::unordered_map<Operator, std::string>& operatorToString)
    {
        const auto& operator_map = operatorToString.empty() ? defaultOperatorToStringMap : operatorToString;
        return PropositionalFormatter(operator_map).format(expr);
    }

    std::expected<std::string, std::string> format_first_order(const Expression& expr, const std::unordered_map<Operator, std::string>& operatorToString, const std::unordered_map<Quantifier, std::string>& quantifierToString)
    {
        const auto& operator_map = operatorToString.empty() ? defaultOperatorToStringMap : operatorToString;
        const auto& quantifier_map = quantifierToString.empty() ? defaultQuantifierToStringMap : quantifierToString;
        return FirstOrderFormatter(operator_map, quantifier_map).format(expr);
    }

} // namespace iif_sadaf::talk::LogicAST