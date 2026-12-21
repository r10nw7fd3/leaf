// Copyright (c) 2026 r10nw7fd3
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
void CTranspiler::write(T& value) {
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

typedef int32_t i32; typedef uint32_t u32; typedef int16_t i16; typedef uint16_t u16; typedef int64_t i64; typedef uint64_t u64;
typedef union { i32 as_i32; u32 as_u32; i16 as_i16; u16 as_u16; i64 as_i64; u64 as_u64; } Value;
Value g_stack[1024];
Value* sp = g_stack;
void push(Value val) { assert(sp < g_stack + 1024); *sp++ = val; }
Value pop(void) { assert(sp > g_stack); return *--sp; })?");
	newline();
}

void CTranspiler::print_builtin_functions() {
	out_ << R"?(void swap(void) {
Value op1, op2;
op1 = pop(); op2 = pop();
push(op1); push(op2);
})?" << std::endl;

	out_ << R"?(void drop(void) {
pop();
})?" << std::endl;

	out_ << R"?(void print_i32(void) {
printf("%d\n", pop().as_i32);
})?" << std::endl;

}

void CTranspiler::print_value_access(const char* var_name, const DataType& type) {
	out_ << var_name << '.';
	switch(type.kind) {
		case DataTypeKind::I32:
			out_ << "as_i32";
			break;
		case DataTypeKind::U32:
			out_ << "as_u32";
			break;
		case DataTypeKind::I16:
			out_ << "as_i16";
			break;
		case DataTypeKind::U16:
			out_ << "as_u16";
			break;
		case DataTypeKind::I64:
			out_ << "as_i64";
			break;
		case DataTypeKind::U64:
			out_ << "as_u64";
			break;
		default:
			assert(0);
	}
}

void CTranspiler::print_numeric_op(NumericOpASTNode& node) {
	out_ << "op1 = pop(); op2 = pop();" << std::endl;
	print_value_access("op1", *node.operands_type.value());
	out_ << " = ";
	print_value_access("op2", *node.operands_type.value());
	switch(node.op_type) {
		case NumericOpASTNode::OpType::ADD: out_ << " + "; break;
		case NumericOpASTNode::OpType::SUB: out_ << " - "; break;
		case NumericOpASTNode::OpType::MUL: out_ << " * "; break;
		case NumericOpASTNode::OpType::DIV: out_ << " / "; break;
		default: assert(0);
	}
	print_value_access("op1", *node.operands_type.value());
	out_ << "; push(op1);" << std::endl;
}

void CTranspiler::print_number(NumberASTNode& node) {
	out_ << "op1.as_i32 = " << node.value << ";" << std::endl;
	out_ << "push(op1);" << std::endl;
}

void CTranspiler::print_fn_call(FnCallASTNode& node) {
	out_ << node.name << "();" << std::endl;
}

void CTranspiler::print_var_bind(VarBindASTNode& node) {
	out_ << node.name << " = pop();" << std::endl;
}

void CTranspiler::print_var_lookup(VarLookupASTNode& node) {
	out_ << "push(" << node.name << ");" << std::endl;
}

void CTranspiler::print_scope_var_decls(ScopeASTNode& scope) {
	for(auto& [name, node] : scope.var_decls) {
		out_ << "Value " << name << ';' << std::endl;
	}
}

void CTranspiler::print_if(IfASTNode& node) {
	out_ << "if(pop().as_u32) {" << std::endl;
	print_scope(*node.body);
	out_ << "}" << std::endl;
}

void CTranspiler::print_else(ElseASTNode& node) {
	out_ << "else {" << std::endl;
	print_scope(*node.body);
	out_ << "}" << std::endl;
}

void CTranspiler::print_while(WhileASTNode& node) {
	out_ << "while(1) {" << std::endl;
	out_ << "{ ";
	print_scope(*node.condition);
	out_ << " if(!pop().as_u32) break; }" << std::endl;
	print_scope(*node.body);
	out_ << "}" << std::endl;
}

// Generally this is not needed but it is UB to access member
// that wasn't most recently assigned to
void CTranspiler::print_cast(CastASTNode& node) {
	out_ << "op1 = pop();" << std::endl;
	print_value_access("op1", *node.data_type);
	out_ << " = (" << node.data_type->stringify() << ") ";
	print_value_access("op1", *node.source_type.value());
	out_ << ";" << std::endl;
	out_ << "push(op1);" << std::endl;
}

void CTranspiler::print_builtin_fn_call(BuiltinFnCallASTNode& node) {
	out_ << stringify_builtin_fn_type(node.fn) << "();" << std::endl;
}

void CTranspiler::print_scope(ScopeASTNode& scope, bool print_var_decls) {
	if(print_var_decls)
		print_scope_var_decls(scope);
	for(auto& node : scope.nodes) {
		switch(node->type) {
			case ASTNode::Type::NUMERIC_OP:
				print_numeric_op(static_cast<NumericOpASTNode&>(*node));
				break;
			case ASTNode::Type::NUMBER:
				print_number(static_cast<NumberASTNode&>(*node));
				break;
			case ASTNode::Type::FN_CALL:
				print_fn_call(static_cast<FnCallASTNode&>(*node));
				break;
			case ASTNode::Type::VAR_BIND:
				print_var_bind(static_cast<VarBindASTNode&>(*node));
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
			default:
				node->print();
				assert(0);
		}
	}
}

void CTranspiler::print_global_scope(ScopeASTNode& root) {
	print_scope_var_decls(root);
	out_ << std::endl << "int main(void) {" << std::endl;
	out_ << "Value op1, op2;" << std::endl;
	print_scope(root, false);
	out_ << "}" << std::endl << std::endl;
}

void CTranspiler::print_functions(std::vector<FnDeclASTNode*>& fns) {
	for(auto val : fns) {
		assert(val->type == ASTNode::Type::FN_DECL);
		auto& node = static_cast<FnDeclASTNode&>(*val);
		if(node.has_attribute(FnDeclASTNode::Attribute::EXTERNAL))
			continue;

		out_ << "void " << node.name << "(void) {" << std::endl;
		out_ << "Value op1, op2;" << std::endl;
		print_scope(*node.body);
		out_ << "}" << std::endl << std::endl;
	}
}

bool CTranspiler::transpile(ScopeASTNode& root) {
	std::vector<FnDeclASTNode*> fns;
	for(auto& node : root.nodes) {
		if(node->type == ASTNode::Type::FN_DECL)
			fns.push_back(static_cast<FnDeclASTNode*>(node.get()));
	}

	print_prologue();
	out_ << std::endl;
	print_builtin_functions();
	out_ << std::endl;

	for(auto* val : fns)
		out_ << "void " << val->name << "(void);" << std::endl;
	out_ << std::endl;

	print_global_scope(root);
	print_functions(fns);

	return false;
}
