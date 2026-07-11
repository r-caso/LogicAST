#include <gtest/gtest.h>

#include <memory>
#include <variant>

#include <LogicAST/LogicAST.hpp>

namespace ast = iif_sadaf::talk::LogicAST; // the header lives in namespace ast

// ---------------------------------------------------------------------------
// Test fixture — builds a ParseContext wired for a standard FOL+modal setup.
// Individual tests can construct their own context if they need different tags.
// ---------------------------------------------------------------------------

class LogicASTTest : public ::testing::Test {
protected:
    ast::ParseContext ctx;

    void SetUp() override {
        ctx.term_types.register_type("CONSTANT");
        ctx.term_types.register_type("VARIABLE");
        ctx.term_types.register_type("PRONOUN");

        ctx.operator_names.register_type("NEGATION");
        ctx.operator_names.register_type("CONJUNCTION");
        ctx.operator_names.register_type("DISJUNCTION");
        ctx.operator_names.register_type("CONDITIONAL");
        ctx.operator_names.register_type("NECESSITY");
        ctx.operator_names.register_type("POSSIBILITY");

        ctx.quantifier_names.register_type("UNIVERSAL");
        ctx.quantifier_names.register_type("EXISTENTIAL");

        ctx.variable_tag = "VARIABLE";
    }

    // Convenience shorthands matching the old enum-style names.
    static ast::Operator NEGATION()    { return {"NEGATION",    "¬"}; }
    static ast::Operator CONJUNCTION() { return {"CONJUNCTION", "∧"}; }
    static ast::Quantifier UNIVERSAL() { return {"UNIVERSAL",   "∀"}; }
};

// ---------------------------------------------------------------------------
// 1. Term
// ---------------------------------------------------------------------------

TEST_F(LogicASTTest, TermProperties) {
    ast::Term const_term{"c", "CONSTANT"};
    EXPECT_TRUE(const_term.is_type("CONSTANT"));
    EXPECT_FALSE(const_term.is_type("VARIABLE"));
    EXPECT_FALSE(const_term.is_type("PRONOUN"));
    EXPECT_EQ(const_term.to_string(), "c");

    ast::Term var_term{"x", "VARIABLE"};
    EXPECT_FALSE(var_term.is_type("CONSTANT"));
    EXPECT_TRUE(var_term.is_type("VARIABLE"));
    EXPECT_FALSE(var_term.is_type("PRONOUN"));
    EXPECT_EQ(var_term.to_string(), "x");
}

// ---------------------------------------------------------------------------
// 2. Atomic
// ---------------------------------------------------------------------------

TEST_F(LogicASTTest, AtomicExpressionCreation) {
    auto expr = ast::make_atomic("p");
    ASSERT_TRUE(std::holds_alternative<std::unique_ptr<ast::Atomic>>(expr));
    EXPECT_EQ(std::get<std::unique_ptr<ast::Atomic>>(expr)->literal, "p");
    EXPECT_EQ(std::get<std::unique_ptr<ast::Atomic>>(expr)->to_string(), "p");
}

// ---------------------------------------------------------------------------
// 3. Unary
// ---------------------------------------------------------------------------

TEST_F(LogicASTTest, UnaryExpressionCreation) {
    auto expr = ast::make_unary(ctx, NEGATION(), ast::make_atomic("p"));

    ASSERT_TRUE(std::holds_alternative<std::unique_ptr<ast::Unary>>(expr));
    const auto& unary = std::get<std::unique_ptr<ast::Unary>>(expr);

    EXPECT_EQ(unary->op, NEGATION());
    ASSERT_TRUE(std::holds_alternative<std::unique_ptr<ast::Atomic>>(unary->scope));
    EXPECT_EQ(std::get<std::unique_ptr<ast::Atomic>>(unary->scope)->literal, "p");
}

// ---------------------------------------------------------------------------
// 4. Binary
// ---------------------------------------------------------------------------

TEST_F(LogicASTTest, BinaryExpressionCreation) {
    auto expr = ast::make_binary(
        ctx, CONJUNCTION(), ast::make_atomic("p"), ast::make_atomic("q"));

    ASSERT_TRUE(std::holds_alternative<std::unique_ptr<ast::Binary>>(expr));
    const auto& binary = std::get<std::unique_ptr<ast::Binary>>(expr);

    EXPECT_EQ(binary->op, CONJUNCTION());

    ASSERT_TRUE(std::holds_alternative<std::unique_ptr<ast::Atomic>>(binary->lhs));
    EXPECT_EQ(std::get<std::unique_ptr<ast::Atomic>>(binary->lhs)->literal, "p");

    ASSERT_TRUE(std::holds_alternative<std::unique_ptr<ast::Atomic>>(binary->rhs));
    EXPECT_EQ(std::get<std::unique_ptr<ast::Atomic>>(binary->rhs)->literal, "q");
}

// ---------------------------------------------------------------------------
// 5. Predication
// ---------------------------------------------------------------------------

TEST_F(LogicASTTest, PredicationExpressionCreation) {
    ast::Term x{"x", "VARIABLE"};
    ast::Term y{"y", "VARIABLE"};
    auto expr = ast::make_predication(ctx, "P", {x, y});

    ASSERT_TRUE(std::holds_alternative<std::unique_ptr<ast::Predication>>(expr));
    const auto& pred = std::get<std::unique_ptr<ast::Predication>>(expr);

    EXPECT_EQ(pred->predicate, "P");
    ASSERT_EQ(pred->arguments.size(), 2u);
    EXPECT_EQ(pred->arguments[0].literal, "x");
    EXPECT_EQ(pred->arguments[1].literal, "y");
}

// ---------------------------------------------------------------------------
// 6. Identity
// ---------------------------------------------------------------------------

TEST_F(LogicASTTest, IdentityExpressionCreation) {
    ast::Term x{"x", "VARIABLE"};
    ast::Term c{"c", "CONSTANT"};
    auto expr = ast::make_identity(ctx, x, c);

    ASSERT_TRUE(std::holds_alternative<std::unique_ptr<ast::Identity>>(expr));
    const auto& ident = std::get<std::unique_ptr<ast::Identity>>(expr);

    EXPECT_EQ(ident->lhs.literal, "x");
    EXPECT_TRUE(ident->lhs.is_type("VARIABLE"));
    EXPECT_EQ(ident->rhs.literal, "c");
    EXPECT_TRUE(ident->rhs.is_type("CONSTANT"));
}

// ---------------------------------------------------------------------------
// 7. Quantification
// ---------------------------------------------------------------------------

TEST_F(LogicASTTest, QuantificationExpressionCreation) {
    ast::Term x{"x", "VARIABLE"};
    auto expr = ast::make_quantification(ctx, UNIVERSAL(), x, ast::make_atomic("p"));

    ASSERT_TRUE(std::holds_alternative<std::unique_ptr<ast::Quantification>>(expr));
    const auto& quant = std::get<std::unique_ptr<ast::Quantification>>(expr);

    EXPECT_EQ(quant->quantifier, UNIVERSAL());
    EXPECT_EQ(quant->variable.literal, "x");
    ASSERT_TRUE(std::holds_alternative<std::unique_ptr<ast::Atomic>>(quant->scope));
    EXPECT_EQ(std::get<std::unique_ptr<ast::Atomic>>(quant->scope)->literal, "p");
}

// ---------------------------------------------------------------------------
// 8. Registry validation — unknown tags must throw
// ---------------------------------------------------------------------------

TEST_F(LogicASTTest, UnknownTermTypeThrows) {
    ast::Term bad{"t", "TRACE"}; // not registered
    EXPECT_THROW(ast::make_identity(ctx, bad, bad), std::invalid_argument);
}

TEST_F(LogicASTTest, UnknownOperatorNameThrows) {
    ast::Operator bad{"BELIEF", "B"};
    EXPECT_THROW(ast::make_unary(ctx, bad, ast::make_atomic("p")), std::invalid_argument);
}

TEST_F(LogicASTTest, NonVariableInQuantificationThrows) {
    ast::Term c{"c", "CONSTANT"};
    EXPECT_THROW(
        ast::make_quantification(ctx, UNIVERSAL(), c, ast::make_atomic("p")),
        std::invalid_argument);
}

// ---------------------------------------------------------------------------
// 9. Visitor / overloaded pattern
// ---------------------------------------------------------------------------

TEST_F(LogicASTTest, ExpressionVisitorPatternMatching) {
    auto expr = ast::make_unary(ctx, NEGATION(), ast::make_atomic("p"));

    auto formatter = [](auto& self, const ast::Expression& e) -> std::string {
        return std::visit(ast::overloaded{
            [](const std::unique_ptr<ast::Atomic>& node) {
                return node->literal;
            },
            [&self](const std::unique_ptr<ast::Unary>& node) {
                return node->op.literal + self(self, node->scope);
            },
            [](const auto&) -> std::string {
                return "unhandled";
            }
        }, e);
    };

    EXPECT_EQ(formatter(formatter, expr), "¬p");
}

// ---------------------------------------------------------------------------
// 10. Extended term type (open-type extensibility check)
// ---------------------------------------------------------------------------

TEST_F(LogicASTTest, ExtendedTermTypeRegistration) {
    ctx.term_types.register_type("TRACE");

    ast::Term trace{"t_i", "TRACE"};
    ast::Term x{"x", "VARIABLE"};

    // A trace can appear as an argument without throwing.
    EXPECT_NO_THROW(ast::make_predication(ctx, "Move", {trace, x}));
    EXPECT_TRUE(trace.is_type("TRACE"));
    EXPECT_FALSE(trace.is_type("VARIABLE"));
}
