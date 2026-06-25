#include <gtest/gtest.h>
#include <LogicAST/LogicAST.hpp>
#include <variant>
#include <memory>

namespace talk = iif_sadaf::talk::LogicAST;

// 1. Tests for Term struct
TEST(LogicASTTest, TermProperties) {
    talk::Term const_term{"c", talk::Term::Type::CONSTANT};
    EXPECT_TRUE(const_term.is_constant());
    EXPECT_FALSE(const_term.is_variable());
    EXPECT_FALSE(const_term.is_pronoun());
    EXPECT_EQ(const_term.to_string(), "c");

    talk::Term var_term{"x", talk::Term::Type::VARIABLE};
    EXPECT_FALSE(var_term.is_constant());
    EXPECT_TRUE(var_term.is_variable());
    EXPECT_FALSE(var_term.is_pronoun());
    EXPECT_EQ(var_term.to_string(), "x");
}

// 2. Tests for Atomic expressions
TEST(LogicASTTest, AtomicExpressionCreation) {
    auto expr = talk::make_atomic("p");
    ASSERT_TRUE(std::holds_alternative<talk::Atomic>(expr));
    EXPECT_EQ(std::get<talk::Atomic>(expr).literal, "p");
    EXPECT_EQ(std::get<talk::Atomic>(expr).to_string(), "p");
}

// 3. Tests for Unary expressions
TEST(LogicASTTest, UnaryExpressionCreation) {
    auto p = talk::make_atomic("p");
    auto expr = talk::make_unary(talk::Operator::NEGATION, std::move(p));
    
    ASSERT_TRUE(std::holds_alternative<std::unique_ptr<talk::Unary>>(expr));
    const auto& unary = std::get<std::unique_ptr<talk::Unary>>(expr);
    
    EXPECT_EQ(unary->op, talk::Operator::NEGATION);
    ASSERT_TRUE(std::holds_alternative<talk::Atomic>(unary->scope));
    EXPECT_EQ(std::get<talk::Atomic>(unary->scope).literal, "p");
}

// 4. Tests for Binary expressions
TEST(LogicASTTest, BinaryExpressionCreation) {
    auto p = talk::make_atomic("p");
    auto q = talk::make_atomic("q");
    auto expr = talk::make_binary(talk::Operator::CONJUNCTION, std::move(p), std::move(q));
    
    ASSERT_TRUE(std::holds_alternative<std::unique_ptr<talk::Binary>>(expr));
    const auto& binary = std::get<std::unique_ptr<talk::Binary>>(expr);
    
    EXPECT_EQ(binary->op, talk::Operator::CONJUNCTION);
    
    ASSERT_TRUE(std::holds_alternative<talk::Atomic>(binary->lhs));
    EXPECT_EQ(std::get<talk::Atomic>(binary->lhs).literal, "p");
    
    ASSERT_TRUE(std::holds_alternative<talk::Atomic>(binary->rhs));
    EXPECT_EQ(std::get<talk::Atomic>(binary->rhs).literal, "q");
}

// 5. Tests for Predication expressions
TEST(LogicASTTest, PredicationExpressionCreation) {
    talk::Term x{"x", talk::Term::Type::VARIABLE};
    talk::Term y{"y", talk::Term::Type::VARIABLE};
    auto expr = talk::make_predication("P", {x, y});
    
    ASSERT_TRUE(std::holds_alternative<std::unique_ptr<talk::Predication>>(expr));
    const auto& pred = std::get<std::unique_ptr<talk::Predication>>(expr);
    
    EXPECT_EQ(pred->predicate, "P");
    ASSERT_EQ(pred->arguments.size(), 2);
    EXPECT_EQ(pred->arguments[0].literal, "x");
    EXPECT_EQ(pred->arguments[1].literal, "y");
}

// 6. Tests for Identity expressions
TEST(LogicASTTest, IdentityExpressionCreation) {
    talk::Term x{"x", talk::Term::Type::VARIABLE};
    talk::Term c{"c", talk::Term::Type::CONSTANT};
    auto expr = talk::make_identity(x, c);
    
    ASSERT_TRUE(std::holds_alternative<std::unique_ptr<talk::Identity>>(expr));
    const auto& ident = std::get<std::unique_ptr<talk::Identity>>(expr);
    
    EXPECT_EQ(ident->lhs.literal, "x");
    EXPECT_TRUE(ident->lhs.is_variable());
    EXPECT_EQ(ident->rhs.literal, "c");
    EXPECT_TRUE(ident->rhs.is_constant());
}

// 7. Tests for Quantification expressions
TEST(LogicASTTest, QuantificationExpressionCreation) {
    talk::Term x{"x", talk::Term::Type::VARIABLE};
    auto p = talk::make_atomic("p");
    auto expr = talk::make_quantification(talk::Quantifier::UNIVERSAL, x, std::move(p));
    
    ASSERT_TRUE(std::holds_alternative<std::unique_ptr<talk::Quantification>>(expr));
    const auto& quant = std::get<std::unique_ptr<talk::Quantification>>(expr);
    
    EXPECT_EQ(quant->quantifier, talk::Quantifier::UNIVERSAL);
    EXPECT_EQ(quant->variable.literal, "x");
    ASSERT_TRUE(std::holds_alternative<talk::Atomic>(quant->scope));
    EXPECT_EQ(std::get<talk::Atomic>(quant->scope).literal, "p");
}

// 8. Test compile-time visitation (overloaded lambda visitor)
TEST(LogicASTTest, ExpressionVisitorPatternMatching) {
    auto expr = talk::make_unary(talk::Operator::NEGATION, talk::make_atomic("p"));
    
    // Using a recursive lambda to format the expression
    auto formatter = [](auto& self, const talk::Expression& e) -> std::string {
        return std::visit(talk::overloaded {
            [](const talk::Atomic& node) {
                return node.literal;
            },
            [&self](const std::unique_ptr<talk::Unary>& node) {
                std::string op = (node->op == talk::Operator::NEGATION) ? "¬" : "";
                return op + self(self, node->scope);
            },
            [](const auto&) -> std::string {
                return "unhandled";
            }
        }, e);
    };
    
    std::string formatted = formatter(formatter, expr);
    EXPECT_EQ(formatted, "¬p");
}
