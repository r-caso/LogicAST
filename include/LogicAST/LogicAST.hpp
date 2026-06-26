// SPDX-License-Identifier: BSD-3-Clause
//
// Copyright (C) 2025-2026 Ramiro Caso
#pragma once

#include <cstdint>
#include <format>
#include <memory>
#include <numeric>
#include <string>
#include <variant>
#include <vector>

namespace iif_sadaf::talk::LogicAST {
	template<class... Ts> struct overloaded : Ts... { using Ts::operator()...; };

	enum class Operator : uint8_t {
		NEGATION,
		CONJUNCTION,
		DISJUNCTION,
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

		T_PAST,
		T_PRESENT,
		T_FUTURE,

		ASP_PERFECTIVE,
		ASP_IMPERFECTIVE,
		ASP_PROGRESSIVE,
		ASP_PERFECT,
		ASP_PROSPECTIVE,
		ASP_HABITUAL,
		ASP_INCEPTIVE,
		ASP_TERMINATIVE,

		MOD_NECESSITY,
		MOD_NECESSITY_EPISTEMIC,
		MOD_NECESSITY_EPISTEMIC_STRONG,
		MOD_NECESSITY_EPISTEMIC_WEAK,
		MOD_NECESSITY_DEONTIC,
		MOD_NECESSITY_DEONTIC_STRONG,
		MOD_NECESSITY_DEONTIC_WEAK,
		MOD_POSSIBILITY,
		MOD_POSSIBILITY_EPISTEMIC,
		MOD_POSSIBILITY_DEONTIC,
	};

	struct Term {
		enum class Type : uint8_t {
			CONSTANT,
			VARIABLE,
			PRONOUN
		};

		std::string literal;
		Type type;

		bool is_constant() const { return type == Type::CONSTANT; }
		bool is_variable() const { return type == Type::VARIABLE; }
		bool is_pronoun() const { return type == Type::PRONOUN; }
		std::string to_string() const { return literal; }
	};

	enum class Quantifier : uint8_t {
		EXISTENTIAL,
		UNIVERSAL
	};

	struct Atomic;
	struct Identity;
	struct Predication;
	struct Unary;
	struct Binary;
	struct Quantification;

	using Expression = std::variant<
		Atomic,
		std::unique_ptr<Identity>,
		std::unique_ptr<Predication>,
		std::unique_ptr<Unary>,
		std::unique_ptr<Binary>,
		std::unique_ptr<Quantification>
	>;

	struct Atomic {
		Atomic(std::string literal)
			: literal(std::move(literal))
		{}

		std::string literal;

		std::string to_string() const { return literal; }
	};

	struct Identity {
		Identity(Term lhs, Term rhs)
			: lhs(std::move(lhs)), rhs(std::move(rhs))
		{}

		Term lhs;
		Term rhs;
	};

	struct Predication {
		Predication(std::string predicate, std::vector<Term> arguments)
			: predicate(std::move(predicate)), arguments(std::move(arguments))
		{}

		std::string predicate;
		std::vector<Term> arguments;
	};

	struct Unary {
		Unary(Operator op, Expression scope)
			: op(op), scope(std::move(scope))
		{}

		Operator op;
		Expression scope;
	};

	struct Binary {
		Binary(Operator op, Expression lhs, Expression rhs)
			: op(op), lhs(std::move(lhs)), rhs(std::move(rhs))
		{}

		Operator op;
		Expression lhs;
		Expression rhs;
	};

	struct Quantification {
		Quantification(Quantifier quantifier, Term variable, Expression scope)
			: quantifier(quantifier), variable(std::move(variable)), scope(std::move(scope))
		{}

		Quantifier quantifier;
		Term variable;
		Expression scope;
	};

	inline Expression make_atomic(std::string literal)
	{
		return Atomic(std::move(literal));
	}

	inline Expression make_identity(Term lhs, Term rhs)
	{
		return std::make_unique<Identity>(std::move(lhs), std::move(rhs));
	}

	inline Expression make_predication(std::string predicate, std::vector<Term> arguments)
	{
		return std::make_unique<Predication>(std::move(predicate), std::move(arguments));
	}

	inline Expression make_unary(Operator op, Expression scope)
	{
		return std::make_unique<Unary>(op, std::move(scope));
	}

	inline Expression make_binary(Operator op, Expression lhs, Expression rhs)
	{
		return std::make_unique<Binary>(op, std::move(lhs), std::move(rhs));
	}

	inline Expression make_quantification(Quantifier quantifier, Term variable, Expression scope)
	{
		return std::make_unique<Quantification>(quantifier, std::move(variable), std::move(scope));
	}
} // namespace iif_sadaf::talk::LogicAST
