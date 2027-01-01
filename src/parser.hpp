// Copyright (c) 2026-2027 r10nw7fd3
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <vector>
#include <iostream>
#include <optional>
#include <unordered_map>
#include <set>
#include "ptrs.hpp"
#include "lexer.hpp"

#define FOR_EACH_AST_NODE \
	AST_NODE_ENUMERATOR(SCOPE, Scope) \
	AST_NODE_ENUMERATOR(FN_DECL, FnDecl) \
	AST_NODE_ENUMERATOR(ARITHMETIC_OP, ArithmeticOp) \
	AST_NODE_ENUMERATOR(COMPARISON_OP, ComparisonOp) \
	AST_NODE_ENUMERATOR(NUMBER, Number) \
	AST_NODE_ENUMERATOR(FN_CALL, FnCall) \
	AST_NODE_ENUMERATOR(VAR_ASSIGNMENT, VarAssignment) \
	AST_NODE_ENUMERATOR(FN_CALL_OR_VAR_LOOKUP, FnCallOrVarLookup) \
	AST_NODE_ENUMERATOR(VAR_LOOKUP, VarLookup) \
	AST_NODE_ENUMERATOR(IF, If) \
	AST_NODE_ENUMERATOR(ELSE, Else) \
	AST_NODE_ENUMERATOR(WHILE, While) \
	AST_NODE_ENUMERATOR(CAST, Cast) \
	AST_NODE_ENUMERATOR(BUILTIN_FN_CALL, BuiltinFnCall) \
	AST_NODE_ENUMERATOR(VAR_DECLARATION, VarDeclaration) \
	AST_NODE_ENUMERATOR(TO, To) \
	AST_NODE_ENUMERATOR(AT, At) \
	AST_NODE_ENUMERATOR(BITWISE_OP, BitwiseOp) \
	AST_NODE_ENUMERATOR(SWITCH, Switch)

// Strictly speaking some of these nodes do not directly represent the syntax
struct ASTNode {
	enum class Type {
#define AST_NODE_ENUMERATOR(x, y) x,
FOR_EACH_AST_NODE
#undef AST_NODE_ENUMERATOR
	};

	ASTNode(Type typ, int lin)
		: type(typ), line(lin) {}

	Type type;
	int line;

	void print(int indent = 0);
	virtual void print_impl(int indent) = 0;

	virtual ~ASTNode() {}
};

struct VarDeclOrDefASTNode: public ASTNode {
	using ASTNode::ASTNode;

	std::string name;

	// Attributed by either TypeChecker for var assignments,
	// or directly in the parser for var declarations
	std::optional<RefPtr<DataType>> data_type;
};

struct ScopeASTNode: public ASTNode {
	ScopeASTNode(int line)
		: ASTNode(Type::SCOPE, line) {}

	virtual void print_impl(int indent) override;

	std::vector<OwnPtr<ASTNode>> nodes;

	// Attributed in misc_semantics
	std::unordered_map<std::string_view, VarDeclOrDefASTNode&> var_decls;
};

struct FnDeclASTNode: public ASTNode {
	FnDeclASTNode(int line)
		: ASTNode(Type::FN_DECL, line) {}

	enum class Attribute {
		EXTERNAL
	};

	virtual void print_impl(int indent) override;

	inline void add_attribute(Attribute attrib) { attributes.insert(attrib); }
	inline bool has_attribute(Attribute attrib) { return attributes.contains(attrib); }

	std::string name;
	std::vector<RefPtr<DataType>> arg_types;
	std::vector<RefPtr<DataType>> ret_types;
	std::set<Attribute> attributes;
	OwnPtr<ScopeASTNode> body;
};

struct ArithmeticOpASTNode: public ASTNode {
	ArithmeticOpASTNode(int line)
		: ASTNode(Type::ARITHMETIC_OP, line) {}

	virtual void print_impl(int indent) override;

	enum class OpType {
		ADD,
		SUB,
		MUL,
		DIV
	};

	OpType op_type;

	// Attributed by TypeChecker
	std::optional<RefPtr<DataType>> operands_type;
};

struct ComparisonOpASTNode: public ASTNode {
	ComparisonOpASTNode(int line)
		: ASTNode(Type::COMPARISON_OP, line) {}

	virtual void print_impl(int indent) override;

	enum class OpType {
		LESS,
		LESS_OR_EQUAL,
		GREATER,
		GREATER_OR_EQUAL,
		EQUAL,
		NOT_EQUAL
	};

	OpType op_type;

	// Attributed by TypeChecker
	std::optional<RefPtr<DataType>> operands_type;
};

struct NumberASTNode: public ASTNode {
	NumberASTNode(int line)
		: ASTNode(Type::NUMBER, line) {}

	virtual void print_impl(int indent) override;

	long long value;
};

struct FnCallASTNode: public ASTNode {
	FnCallASTNode(int line)
		: ASTNode(Type::FN_CALL, line) {}

	virtual void print_impl(int indent) override;

	std::string name;
};

struct VarAssignmentASTNode: public VarDeclOrDefASTNode {
	VarAssignmentASTNode(int line)
		: VarDeclOrDefASTNode(Type::VAR_ASSIGNMENT, line) {}

	virtual void print_impl(int indent) override;
};

struct FnCallOrVarLookupASTNode: public ASTNode {
	FnCallOrVarLookupASTNode(int line)
		: ASTNode(Type::FN_CALL_OR_VAR_LOOKUP, line) {}

	virtual void print_impl(int indent) override;

	std::string name;
};

struct VarLookupASTNode: public ASTNode {
	VarLookupASTNode(int line)
		: ASTNode(Type::VAR_LOOKUP, line) {}

	virtual void print_impl(int indent) override;

	std::string name;

	// Attributed by TypeChecker
	//std::optional<DataType> var_type;
};

struct IfASTNode: public ASTNode {
	IfASTNode(int line)
		: ASTNode(Type::IF, line) {}

	virtual void print_impl(int indent) override;

	OwnPtr<ScopeASTNode> body;

	// Attributed by TypeChecker
	std::vector<RefPtr<DataType>> type_stack_before_if;
	std::vector<RefPtr<DataType>> resulting_type_stack;
};

struct ElseASTNode: public ASTNode {
	ElseASTNode(int line)
		: ASTNode(Type::ELSE, line) {}

	virtual void print_impl(int indent) override;

	OwnPtr<ScopeASTNode> body;
	IfASTNode* if_node;
};

struct WhileASTNode: public ASTNode {
	WhileASTNode(int line)
		: ASTNode(Type::WHILE, line) {}

	virtual void print_impl(int indent) override;

	OwnPtr<ScopeASTNode> condition;
	OwnPtr<ScopeASTNode> body;
};

struct CastASTNode: public ASTNode {
	CastASTNode(int line)
		: ASTNode(Type::CAST, line) {}

	virtual void print_impl(int indent) override;

	RefPtr<DataType> data_type;

	// Attributed by TypeChecker
	std::optional<RefPtr<DataType>> source_type;
};

struct BuiltinFnCallASTNode: public ASTNode {
	BuiltinFnCallASTNode(int line)
		: ASTNode(Type::BUILTIN_FN_CALL, line) {}

	virtual void print_impl(int indent) override;

	BuiltinFnType fn;

	// Attributed by TypeChecker
	std::optional<RefPtr<DataType>> source_type;
};

struct VarDeclarationASTNode: public VarDeclOrDefASTNode {
	VarDeclarationASTNode(int line)
		: VarDeclOrDefASTNode(Type::VAR_DECLARATION, line) {}

	virtual void print_impl(int indent) override;
};

struct ToASTNode: public ASTNode {
	ToASTNode(int line)
		: ASTNode(Type::TO, line) {}

	virtual void print_impl(int indent) override;

	// Attributed during type checking
	std::optional<RefPtr<DataType>> array_type;
};

struct AtASTNode: public ASTNode {
	AtASTNode(int line)
		: ASTNode(Type::AT, line) {}

	virtual void print_impl(int indent) override;

	// Attributed during type checking
	std::optional<RefPtr<DataType>> array_type;
};

struct BitwiseOpASTNode: public ASTNode {
	BitwiseOpASTNode(int line)
		: ASTNode(Type::BITWISE_OP, line) {}

	virtual void print_impl(int indent) override;

	enum class OpType {
		AND,
		OR,
		NOT,
		LSHIFT,
		RSHIFT,
		XOR
	};

	OpType op_type;

	// Attributed during type checking
	std::optional<RefPtr<DataType>> op1_type;
	std::optional<RefPtr<DataType>> op2_type;
};

struct SwitchASTNode: public ASTNode {
	SwitchASTNode(int line)
		: ASTNode(Type::SWITCH, line) {}

	virtual void print_impl(int indent) override;

	struct Branch {
		OwnPtr<NumberASTNode> value;
		OwnPtr<ScopeASTNode> scope;
		int line;
	};

	std::vector<Branch> branches;
	OwnPtr<ScopeASTNode> d3fault;
	int default_line;

	// Attributed during type checking
	std::optional<RefPtr<DataType>> condition_data_type;
};

class Parser {
public:
	Parser(std::string_view code, std::string_view filename, bool print_tokens)
		: lexer_(code), filename_(filename), print_tokens_(print_tokens) {}

	OwnPtr<ScopeASTNode> parse();

private:
	OwnPtr<DataType> parse_data_type();
	OwnPtr<VarAssignmentASTNode> parse_var_assignment();
	OwnPtr<ArithmeticOpASTNode> parse_arithmetic_op();
	OwnPtr<ComparisonOpASTNode> parse_comparison_op();
	OwnPtr<NumberASTNode> parse_number();
	OwnPtr<ScopeASTNode> parse_scope();
	OwnPtr<FnDeclASTNode> parse_fn_decl();
	OwnPtr<IfASTNode> parse_if();
	OwnPtr<ElseASTNode> parse_else();
	OwnPtr<WhileASTNode> parse_while();
	OwnPtr<CastASTNode> parse_as();
	OwnPtr<VarDeclarationASTNode> parse_declare();
	OwnPtr<BitwiseOpASTNode> parse_bitwise_op();
	OwnPtr<SwitchASTNode> parse_switch();

	inline void next() {
		tok_ = lexer_.next();
		if(print_tokens_)
			tok_.print();
	}

	bool expect(Token::Type type);
	bool expect_next(Token::Type type);

	inline void err() { std::cerr << filename_ << ':' << tok_.line << ": Error: "; }

	Lexer lexer_;
	Token tok_;
	std::string_view filename_;
	bool print_tokens_;
};
