// Copyright (c) 2026-2027 r10nw7fd3
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <fstream>
#include <vector>
#include <string_view>
#include "forward.hpp"
#include "data_type.hpp"

class CTranspiler {
public:
	CTranspiler(const char* output, bool log);

	bool transpile(ScopeASTNode& roots);
	template<typename T>
	void write(const T& value);
	void newline();

private:
	void print_prologue();
	void print_builtin_functions();
	void print_value_access(const char* var_name, const DataType& type);
	void print_array_storage_to_value_assignments(ScopeASTNode& node);
	void print_array_storage_name(std::string_view array_name);

	void print_arithmetic_op(ArithmeticOpASTNode& node);
	void print_comparison_op(ComparisonOpASTNode& node);
	void print_number(NumberASTNode& node);
	void print_fn_call(FnCallASTNode& node);
	void print_var_assignment(VarAssignmentASTNode& node);
	void print_var_lookup(VarLookupASTNode& node);
	void print_scope_var_decls(ScopeASTNode& scope);
	void print_if(IfASTNode& node);
	void print_else(ElseASTNode& node);
	void print_while(WhileASTNode& node);
	void print_cast(CastASTNode& node);
	void print_builtin_fn_call(BuiltinFnCallASTNode& node);
	void print_to(ToASTNode& node);
	void print_at(AtASTNode& node);
	void print_bitwise_op(BitwiseOpASTNode& node);
	void print_switch(SwitchASTNode& node);
	
	void print_scope(ScopeASTNode& scope, bool print_var_decls = true);
	void print_global_scope(ScopeASTNode& root);
	void print_functions(std::vector<FnDeclASTNode*>& fns);

	std::ofstream out_;
	bool log_;
};
