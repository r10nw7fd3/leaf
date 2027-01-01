// Copyright (c) 2026-2027 r10nw7fd3
// SPDX-License-Identifier: GPL-3.0-or-later

#include <cassert>
#include "c_transpiler.hpp"
#include "parser.hpp"
#include "data_type.hpp"

CTranspiler::CTranspiler(const char* output, bool log)
		: out_(output), log_(log) {
	assert(out_ && "Failed to open output file");
}

template<typename T>
void CTranspiler::write(const T& value) {
	if(log_)
		std::cout << value;
	out_ << value;
}

void CTranspiler::newline() {
	if(log_)
		std::cout << std::endl;
	out_ << std::endl;
}

void CTranspiler::print_prologue() {
	write(R"?(#include <assert.h>
#include <stdint.h>
#include <stdio.h>

typedef int32_t i32; typedef uint32_t u32; typedef int16_t i16; typedef uint16_t u16; typedef int64_t i64; typedef uint64_t u64; typedef int8_t i8; typedef uint8_t u8;
typedef union { i32 as_i32; u32 as_u32; i16 as_i16; u16 as_u16; i64 as_i64; u64 as_u64; i8 as_i8; u8 as_u8; void* as_ptr; } Value;
Value g_stack[1024];
Value* sp = g_stack;
void push(Value val) { assert(sp < g_stack + 1024); *sp++ = val; }
Value pop(void) { assert(sp > g_stack); return *--sp; })?");
	newline();
}

void CTranspiler::print_builtin_functions() {
	write(R"?(void swap(void) {
Value op1, op2;
op1 = pop(); op2 = pop();
push(op1); push(op2);
})?");
	newline();

	write(R"?(void drop(void) {
pop();
})?");
	newline();

	write(R"?(void dup(void) {
Value op1;
op1 = pop();
push(op1);
push(op1);
})?");
}

void CTranspiler::print_value_access(const char* var_name, const DataType& type) {
	write(var_name);
	write('.');
	switch(type.kind) {
		case DataTypeKind::I8:
			write("as_i8");
			break;
		case DataTypeKind::U8:
			write("as_u8");
			break;
		case DataTypeKind::I16:
			write("as_i16");
			break;
		case DataTypeKind::U16:
			write("as_u16");
			break;
		case DataTypeKind::I32:
			write("as_i32");
			break;
		case DataTypeKind::U32:
			write("as_u32");
			break;
		case DataTypeKind::I64:
			write("as_i64");
			break;
		case DataTypeKind::U64:
			write("as_u64");
			break;
		case DataTypeKind::ARRAY:
			write("as_ptr");
			break;
		default:
			assert(0);
	}
}

void CTranspiler::print_arithmetic_op(ArithmeticOpASTNode& node) {
	write("op1 = pop(); op2 = pop();");
	newline();
	print_value_access("op1", *node.operands_type.value());
	write(" = ");
	print_value_access("op2", *node.operands_type.value());
	switch(node.op_type) {
		case ArithmeticOpASTNode::OpType::ADD: write(" + "); break;
		case ArithmeticOpASTNode::OpType::SUB: write(" - "); break;
		case ArithmeticOpASTNode::OpType::MUL: write(" * "); break;
		case ArithmeticOpASTNode::OpType::DIV: write(" / "); break;
		default: assert(0);
	}
	print_value_access("op1", *node.operands_type.value());
	write("; push(op1);");
	newline();
}

void CTranspiler::print_comparison_op(ComparisonOpASTNode& node) {
	write("op1 = pop(); op2 = pop();");
	newline();
	write("op1.as_u32 = ");
	print_value_access("op2", *node.operands_type.value());
	switch(node.op_type) {
		case ComparisonOpASTNode::OpType::LESS: write(" < "); break;
		case ComparisonOpASTNode::OpType::LESS_OR_EQUAL: write(" <= "); break;
		case ComparisonOpASTNode::OpType::GREATER: write(" > "); break;
		case ComparisonOpASTNode::OpType::GREATER_OR_EQUAL: write(" >= "); break;
		case ComparisonOpASTNode::OpType::EQUAL: write(" == "); break;
		case ComparisonOpASTNode::OpType::NOT_EQUAL: write(" != "); break;
		default: assert(0);
	}
	print_value_access("op1", *node.operands_type.value());
	write("; push(op1);");
	newline();
}

void CTranspiler::print_number(NumberASTNode& node) {
	write("op1.as_i32 = ");
	write(node.value);
	write(';');
	newline();
	write("push(op1);");
	newline();
}

void CTranspiler::print_fn_call(FnCallASTNode& node) {
	write(node.name);
	write("();");
	newline();
}

void CTranspiler::print_var_assignment(VarAssignmentASTNode& node) {
	write(node.name);
	write(" = pop();");
	newline();
}

void CTranspiler::print_var_lookup(VarLookupASTNode& node) {
	write("push(");
	write(node.name);
	write(");");
	newline();
}

void CTranspiler::print_scope_var_decls(ScopeASTNode& scope) {
	for(auto& [name, node] : scope.var_decls) {
		write("Value ");
		write(name);
		write(';');
		newline();

		if(node.type == ASTNode::Type::VAR_DECLARATION) {
			auto& var_type = *node.data_type.value();
			if(var_type.kind == DataTypeKind::ARRAY) {
				write(var_type.base->stringify());
				write(' ');
				print_array_storage_name(name);
				write('[');
				write(var_type.array_length);
				write("];");
				newline();
			}
		}
	}
}

void CTranspiler::print_if(IfASTNode& node) {
	write("if(pop().as_u32) {");
	newline();
	print_scope(*node.body);
	write('}');
	newline();
}

void CTranspiler::print_else(ElseASTNode& node) {
	write("else {");
	print_scope(*node.body);
	write('}');
	newline();
}

void CTranspiler::print_while(WhileASTNode& node) {
	write("while(1) {");
	newline();
	write("{ ");
	print_scope(*node.condition);
	write(" if(!pop().as_u32) break; }");
	newline();
	print_scope(*node.body);
	write('}');
	newline();
}

// Generally this is not needed but it is UB to access member
// that wasn't most recently assigned to
void CTranspiler::print_cast(CastASTNode& node) {
	write("op1 = pop();");
	newline();
	print_value_access("op1", *node.data_type);
	write(" = (");
	write(node.data_type->stringify());
	write(") ");
	print_value_access("op1", *node.source_type.value());
	write(";");
	newline();
	write("push(op1);");
	newline();
}

void CTranspiler::print_builtin_fn_call(BuiltinFnCallASTNode& node) {
	write(stringify_builtin_fn_type(node.fn));
	write("();");
	newline();
}

void CTranspiler::print_to(ToASTNode& node) {
	// op1 = pop(); // array
	// op2 = pop(); // index
	// ((i32*) op1.as_ptr)[op2.as_u32] = pop().as_i32;

	write("op1 = pop();");
	newline();
	write("op2 = pop();");
	newline();
	write("((");
	write((*node.array_type)->base->stringify());
	write("*) op1.as_ptr)[op2.as_u32] = ");
	print_value_access("pop()", *(*node.array_type)->base);
	write(";");
	newline();
}

void CTranspiler::print_at(AtASTNode& node) {
	// op1 = pop(); // array
	// op2 = pop(); // index
	// op1.as_i32 = ((i32*) op1.as_ptr)[op2.as_u32];
	// push(op1);

	write("op1 = pop();");
	newline();
	write("op2 = pop();");
	newline();
	print_value_access("op1", *(*node.array_type)->base);
	write(" = ((");
	write((*node.array_type)->base->stringify());
	write("*) op1.as_ptr)[op2.as_u32];");
	newline();
	write("push(op1);");
	newline();
}

void CTranspiler::print_bitwise_op(BitwiseOpASTNode& node) {
	write("op1 = pop();");
	newline();

	if(node.op_type == BitwiseOpASTNode::OpType::NOT) {
		print_value_access("op1", **node.op1_type);
		write(" = ~");
		print_value_access("op1", **node.op1_type);
		write(';');
		newline();
		write("push(op1);");
		newline();
		return;
	}

	write("op2 = pop();");
	newline();
	print_value_access("op1", **node.op1_type);
	write(" = ");
	print_value_access("op2", **node.op1_type);
	switch(node.op_type) {
		case BitwiseOpASTNode::OpType::AND: write(" & "); break;
		case BitwiseOpASTNode::OpType::OR: write(" | "); break;
		case BitwiseOpASTNode::OpType::XOR: write(" ^ "); break;
		case BitwiseOpASTNode::OpType::LSHIFT: write(" << "); break;
		case BitwiseOpASTNode::OpType::RSHIFT: write(" >> "); break;
		default: assert(0);
	}

	print_value_access("op1", **node.op2_type);
	write(';');
	newline();
	write("push(op1);");
	newline();
}

void CTranspiler::print_switch(SwitchASTNode& node) {
	write("op1 = pop();");
	newline();
	print_value_access("switch(op1", **node.condition_data_type);
	write(") {");
	newline();

	for(auto& branch : node.branches) {
		write("case (");
		write((*node.condition_data_type)->stringify());
		write(") ");
		write(branch.value->value);
		write(": {");
		newline();
		print_scope(*branch.scope);
		write("} break;");
		newline();
	}

	if(node.d3fault) {
		write("default: {");
		newline();
		print_scope(*node.d3fault);
		write('}');
		newline();
	}

	write('}');
	newline();
}

void CTranspiler::print_scope(ScopeASTNode& scope, bool print_var_decls) {
	if(print_var_decls)
		print_scope_var_decls(scope);
	for(auto& node : scope.nodes) {
		switch(node->type) {
			case ASTNode::Type::ARITHMETIC_OP:
				print_arithmetic_op(static_cast<ArithmeticOpASTNode&>(*node));
				break;
			case ASTNode::Type::COMPARISON_OP:
				print_comparison_op(static_cast<ComparisonOpASTNode&>(*node));
				break;
			case ASTNode::Type::NUMBER:
				print_number(static_cast<NumberASTNode&>(*node));
				break;
			case ASTNode::Type::FN_CALL:
				print_fn_call(static_cast<FnCallASTNode&>(*node));
				break;
			case ASTNode::Type::VAR_ASSIGNMENT:
				print_var_assignment(static_cast<VarAssignmentASTNode&>(*node));
				break;
			case ASTNode::Type::VAR_LOOKUP:
				print_var_lookup(static_cast<VarLookupASTNode&>(*node));
				break;
			case ASTNode::Type::IF:
				print_if(static_cast<IfASTNode&>(*node));
				break;
			case ASTNode::Type::ELSE:
				print_else(static_cast<ElseASTNode&>(*node));
				break;
			case ASTNode::Type::WHILE:
				print_while(static_cast<WhileASTNode&>(*node));
				break;
			case ASTNode::Type::FN_DECL:
				break;
			case ASTNode::Type::CAST:
				print_cast(static_cast<CastASTNode&>(*node));
				break;
			case ASTNode::Type::BUILTIN_FN_CALL:
				print_builtin_fn_call(static_cast<BuiltinFnCallASTNode&>(*node));
				break;
			case ASTNode::Type::VAR_DECLARATION:
				// Var dels are printed by print_scope(),
				// so don't need to do anything here
				break;
			case ASTNode::Type::TO:
				print_to(static_cast<ToASTNode&>(*node));
				break;
			case ASTNode::Type::AT:
				print_at(static_cast<AtASTNode&>(*node));
				break;
			case ASTNode::Type::BITWISE_OP:
				print_bitwise_op(static_cast<BitwiseOpASTNode&>(*node));
				break;
			case ASTNode::Type::SWITCH:
				print_switch(static_cast<SwitchASTNode&>(*node));
				break;
			default:
				node->print();
				assert(0);
		}
	}
}

void CTranspiler::print_array_storage_to_value_assignments(ScopeASTNode& node) {
	for(auto& [name, node] : node.var_decls) {
		if(node.type == ASTNode::Type::VAR_DECLARATION) {
			auto& var_type = *node.data_type.value();
			if(var_type.kind == DataTypeKind::ARRAY) {
				write(name);
				write(".as_ptr = ");
				print_array_storage_name(name);
				write(';');
				newline();
			}
		}
	}
}

void CTranspiler::print_array_storage_name(std::string_view name) {
	write("__");
	write(name);
	write("_storage");
}

void CTranspiler::print_global_scope(ScopeASTNode& root) {
	print_scope_var_decls(root);
	newline();
	write("int main(void) {");
	newline();
	write("Value op1, op2;");
	newline();
	print_array_storage_to_value_assignments(root);
	print_scope(root, false);
	write('}');
	newline();
	newline();
}

void CTranspiler::print_functions(std::vector<FnDeclASTNode*>& fns) {
	for(auto val : fns) {
		assert(val->type == ASTNode::Type::FN_DECL);
		auto& node = static_cast<FnDeclASTNode&>(*val);
		if(node.has_attribute(FnDeclASTNode::Attribute::EXTERNAL))
			continue;

		write("void ");
		write(node.name);
		write("(void) {");
		newline();
		write("Value op1, op2;");
		newline();
		print_scope(*node.body);
		write('}');
		newline();
		newline();
	}
}

bool CTranspiler::transpile(ScopeASTNode& root) {
	std::vector<FnDeclASTNode*> fns;
	for(auto& node : root.nodes) {
		if(node->type == ASTNode::Type::FN_DECL)
			fns.push_back(static_cast<FnDeclASTNode*>(node.get()));
	}

	print_prologue();
	newline();
	print_builtin_functions();
	newline();

	for(auto* val : fns) {
		write("void ");
		write(val->name);
		write("(void);");
		newline();
	}
	newline();

	print_global_scope(root);
	print_functions(fns);

	return false;
}
