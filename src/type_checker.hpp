// Copyright (c) 2026-2027 r10nw7fd3
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <string_view>
#include <unordered_map>
#include <vector>
#include "common.hpp"
#include "data_type.hpp"
#include "ptrs.hpp"
#include "forward.hpp"

class TypeChecker {
public:
	TypeChecker(RefPtr<ScopeASTNode> root, std::string_view filename);
	bool type_check();

private:
	using ScopeInfo = std::vector<VarDeclOrDefASTNode*>;
	using TypeStack = std::vector<RefPtr<DataType>>; 

	RefPtr<ScopeASTNode> root_;
	TypeStack type_stack_;
	std::vector<ScopeInfo> scope_stack_;
	std::unordered_map<std::string_view, FnDeclASTNode&> functions_;
	std::string_view filename_;

	void err(int line);
	void note(int line);

	void collect_functions();
	bool type_check(ASTNode& node);

	bool type_check_scope(ScopeASTNode& node, bool scope_is_global = false);
	bool type_check_fn_call(FnCallASTNode& node);
	bool type_check_arithmetic_op(ArithmeticOpASTNode& node);
	bool type_check_comparison_op(ComparisonOpASTNode& node);
	bool type_check_var_assignment(VarAssignmentASTNode& node);
	bool type_check_var_lookup(VarLookupASTNode& node);
	bool type_check_if(IfASTNode& node);
	bool type_check_else(ElseASTNode& node);
	bool type_check_while(WhileASTNode& node);
	bool type_check_cast(CastASTNode& node);
	bool type_check_builtin_fn_call(BuiltinFnCallASTNode& node);
	bool type_check_var_declaration(VarDeclarationASTNode& node);
	bool type_check_to(ToASTNode& node);
	bool type_check_at(AtASTNode& node);
	bool type_check_bitwise_op(BitwiseOpASTNode& node);
	bool type_check_switch(SwitchASTNode& node);

	bool type_check_function(FnDeclASTNode& node);
	bool type_check_functions();
};
