// Copyright (c) 2026-2027 r10nw7fd3
// SPDX-License-Identifier: GPL-3.0-or-later

#include <iostream>
#include <algorithm>
#include <ranges>
#include <cassert>
#include "type_checker.hpp"
#include "parser.hpp"

static auto g_deref_equal_to = [](const RefPtr<DataType>& a, const RefPtr<DataType>& b) { return *a == *b; };

TypeChecker::TypeChecker(RefPtr<ScopeASTNode> root, std::string_view filename)
		: root_(root), filename_(filename) {
	collect_functions();
}

void TypeChecker::collect_functions() {
	for(auto& node : root_->nodes) {
		if(node->type == ASTNode::Type::FN_DECL) {
			FnDeclASTNode& fn_decl_node = static_cast<FnDeclASTNode&>(*node);
			functions_.insert({ fn_decl_node.name, fn_decl_node });
		}
	}
}

bool TypeChecker::type_check_function(FnDeclASTNode& node) {
	if(node.has_attribute(FnDeclASTNode::Attribute::EXTERNAL))
		return false;

	for(const auto& data_type : node.arg_types)
		type_stack_.push_back(data_type);

	if(type_check_scope(*node.body))
		return true;

	if(ranges::find_if(node.ret_types, [](auto& type) { return type->kind == DataTypeKind::ARRAY; })
			!= node.ret_types.end()) {
		err(node.line);
		std::cerr << "Functions cannot return arrays" << std::endl;
		return true;
	}

	if(!ranges::equal(type_stack_, node.ret_types, g_deref_equal_to)) {
		err(node.line);
		std::cerr << "Invalid return values in signature of " << node.name << std::endl;
		return true;
	}

	return false;
}

bool TypeChecker::type_check_fn_call(FnCallASTNode& node) {
	auto iter = functions_.find(node.name);
	if(iter == functions_.end()) {
		err(node.line);
		std::cerr << "Could not find function " << node.name << std::endl;
		return true;
	}
	FnDeclASTNode& fn_decl = iter->second;
	TypeStack& arg_types = fn_decl.arg_types;
	size_t n_args = arg_types.size();

	if(type_stack_.size() < n_args) {
		err(node.line);
		std::cerr << "Not enough arguments on the stack to call " << node.name << std::endl;
		return true;
	}

	if(!ranges::equal(type_stack_ | views::drop(type_stack_.size() - n_args), arg_types, g_deref_equal_to)) {
		err(node.line);
		std::cerr << "Invalid arguments when calling " << node.name << std::endl;
		return true;
	}

	while(n_args--)
		type_stack_.pop_back();

	for(const auto& data_type : fn_decl.ret_types) {
		type_stack_.push_back(data_type);
	}

	return false;
}

bool TypeChecker::type_check_arithmetic_op(ArithmeticOpASTNode& node) {
	if(type_stack_.size() < 2) {
		err(node.line);
		std::cerr << "Stack underflow when executing arithmetic operator" << std::endl;
		return true;
	}

	RefPtr<DataType> type1 = std::move(type_stack_.back());
	type_stack_.pop_back();
	RefPtr<DataType> type2 = std::move(type_stack_.back());
	type_stack_.pop_back();

	if(*type1 != *type2) {
		err(node.line);
		std::cerr << "Arguments have different types when executing arithmetic operator" << std::endl;
		return true;
	}

	if(!type1->is_integer()) {
		err(node.line);
		std::cerr << "Arithmetic operators except integer types" << std::endl;
		return true;
	}

	node.operands_type = type1;
	type_stack_.push_back(std::move(type1));

	return false;
}

bool TypeChecker::type_check_comparison_op(ComparisonOpASTNode& node) {
	if(type_stack_.size() < 2) {
		err(node.line);
		std::cerr << "Stack underflow when executing comparison operator" << std::endl;
		return true;
	}

	RefPtr<DataType> type1 = std::move(type_stack_.back());
	type_stack_.pop_back();
	RefPtr<DataType> type2 = std::move(type_stack_.back());
	type_stack_.pop_back();

	if(*type1 != *type2) {
		err(node.line);
		std::cerr << "Arguments have different types when executing comparison operator" << std::endl;
		return true;
	}

	if(!type1->is_integer()) {
		err(node.line);
		std::cerr << "Comparison operators except integer types" << std::endl;
		return true;
	}

	node.operands_type = std::move(type1);
	type_stack_.push_back(own_ptr DataType { DataTypeKind::U32 });

	return false;
}

bool TypeChecker::type_check_var_assignment(VarAssignmentASTNode& node) {
	if(type_stack_.empty()) {
		err(node.line);
		std::cerr << "Tried to assign value to variable " << node.name << " but stack is empty" << std::endl;
		return true;
	}

	if(!node.data_type.has_value()) {
		node.data_type = type_stack_.back();

		for(auto info_iter = scope_stack_.rbegin(); info_iter != scope_stack_.rend(); ++info_iter) {
			ScopeInfo& info = *info_iter;
			auto iter = ranges::find_if(info, [&node](auto* val) { return val->name == node.name; });
			if(iter != info.end()) { // There already is a declaration or a definiton
				DataType& variable_type = *(*iter)->data_type.value();
				if(variable_type != **node.data_type) {
					err(node.line);
					std::cerr << "Cannot assign value of type " << type_stack_.back()->stringify()
						<< " to variable " << node.name << " of type " << variable_type.stringify() << std::endl;
					note((*iter)->line);
					std::cerr << "Declaration of " << node.name << " is here" << std::endl;
					return true;
				}
			}
		}

		scope_stack_.back().push_back(&node);
	}
	else {
		assert("This should be unreachable?" && 0);
		if(*node.data_type.value() != *type_stack_.back()) {
			err(node.line);
			std::cerr << "Cannot assign value to variable " << node.name << " of a different type" << std::endl;
			return true;
		}
	}
	type_stack_.pop_back();

	return false;
}

bool TypeChecker::type_check_var_lookup(VarLookupASTNode& node) {
	for(auto info_iter = scope_stack_.rbegin(); info_iter != scope_stack_.rend(); ++info_iter) {
		ScopeInfo& info = *info_iter;
		auto iter = ranges::find_if(info, [&node](auto* val) { return val->name == node.name; });
		if(iter != info.end()) {
			std::optional<RefPtr<DataType>>& maybe_data_type = (*iter)->data_type;
			assert(maybe_data_type.has_value());
			type_stack_.push_back(*maybe_data_type);
			//node.var_type = *maybe_data_type;
			return false;
		}
	}

	err(node.line);
	std::cerr << "Unbound variable " << node.name << std::endl;
	return true;
}

bool TypeChecker::type_check_if(IfASTNode& node) {
	if(type_stack_.empty()) {
		err(node.line);
		std::cerr << "If statement expects a condition but stack is empty" << std::endl;
		return true;
	}
	type_stack_.pop_back();

	node.type_stack_before_if = type_stack_;
	bool res = type_check_scope(*node.body);
	node.resulting_type_stack = type_stack_;

	return res;
}

bool TypeChecker::type_check_else(ElseASTNode& node) {
	IfASTNode* if_node = node.if_node;
	assert(if_node);

	type_stack_ = if_node->type_stack_before_if; // TODO: Probably don't need to make a copy

	bool res = type_check_scope(*node.body);

	if(!ranges::equal(type_stack_, if_node->resulting_type_stack, g_deref_equal_to)) {
		err(if_node->line);
		std::cerr << "Else and if blocks yield different stack effects" << std::endl;
		return true;
	}

	return res;
}

bool TypeChecker::type_check_while(WhileASTNode& node) {
	auto type_stack_before_while = std::move(type_stack_);
	assert(type_stack_.size() == 0);
	if(type_check_scope(*node.condition))
		return true;

	if(type_stack_.size() != 1 || type_stack_.back()->kind != DataTypeKind::U32) {
		err(node.condition->line);
		std::cerr << "While condition block must leave exactly one u32 on the stack" << std::endl;
		return true;
	}

	type_stack_ = type_stack_before_while;

	if(type_check_scope(*node.body))
		return true;

	if(!ranges::equal(type_stack_, type_stack_before_while, g_deref_equal_to)) {
		err(node.body->line);
		std::cerr << "While body must not yield any stack effects" << std::endl;
		return true;
	}

	return false;
}

bool TypeChecker::type_check_cast(CastASTNode& node) {
	if(type_stack_.back()->is_integer() && node.data_type->is_integer()) {
		node.source_type = type_stack_.back();
		type_stack_.pop_back();
		type_stack_.push_back(node.data_type);
	}
	else {
		err(node.line);
		std::cerr << "Cannot cast " << type_stack_.back()->stringify() << " to " << node.data_type->stringify() << std::endl;
		return true;
	}

	return false;
}

bool TypeChecker::type_check_scope(ScopeASTNode& node, bool scope_is_global) {
	scope_stack_.emplace_back();
	for(auto& val : node.nodes) {
		if(type_check(*val))
			return true;
	}
	if(!scope_is_global)
		scope_stack_.pop_back();
	return false;
}

bool TypeChecker::type_check_builtin_fn_call(BuiltinFnCallASTNode& node) {
	switch(node.fn) {
		case BuiltinFnType::SWAP: {
			if(type_stack_.size() < 2) {
				err(node.line);
				std::cerr << "Swap operation expects two elements on the stack" << std::endl;
				return true;
			}

			RefPtr<DataType> a = std::move(type_stack_.back());
			type_stack_.pop_back();
			RefPtr<DataType> b = std::move(type_stack_.back());
			type_stack_.pop_back();

			type_stack_.push_back(std::move(a));
			type_stack_.push_back(std::move(b));
			break;
		}
		case BuiltinFnType::DROP:
			if(type_stack_.empty()) {
				err(node.line);
				std::cerr << "Drop operation expects an element on the stack" << std::endl;
				return true;
			}
			type_stack_.pop_back();
			break;
		case BuiltinFnType::DUP:
			if(type_stack_.empty()) {
				err(node.line);
				std::cerr << "Dup operation expects an element on the stack" << std::endl;
				return true;
			}
			type_stack_.push_back(type_stack_.back());
			break;
		default:
			assert(0);
	}
	return false;
}

bool TypeChecker::type_check_var_declaration(VarDeclarationASTNode& node) {
	assert(node.data_type);

	for(auto info_iter = scope_stack_.rbegin(); info_iter != scope_stack_.rend(); ++info_iter) {
		ScopeInfo& info = *info_iter;
		auto iter = ranges::find_if(info, [&node](auto* val) { return val->name == node.name; });
		if(iter != info.end()) {
			err(node.line);
			std::cerr << "Redeclaration of variable " << node.name << std::endl;
			note((*iter)->line);
			std::cerr << "Previous declaration is here" << std::endl;
			return true;
		}
	}
	
	scope_stack_.back().push_back(&node);

	return false;
}

bool TypeChecker::type_check_to(ToASTNode& node) {
	if(type_stack_.size() < 3) {
		err(node.line);
		std::cerr << "To operator expects 3 elements on the stack" << std::endl;
		return true;
	}

	if(type_stack_.back()->kind != DataTypeKind::ARRAY) {
		err(node.line);
		std::cerr << "To operator expects an array at the top of the stack" << std::endl;
		return true;
	}
	auto array_type = std::move(type_stack_.back());
	type_stack_.pop_back();

	if(type_stack_.back()->kind != DataTypeKind::U32) {
		err(node.line);
		std::cerr << "Array index must be of type u32, but is " << type_stack_.back()->stringify() << " instead" << std::endl; 
		return true;
	}
	type_stack_.pop_back();

	if(*type_stack_.back() != *array_type->base) {
		err(node.line);
		std::cerr << "Array element type is different from the type of the value on the stack" << std::endl;
		note(node.line);
		std::cerr << "Element type: " << array_type->base->stringify() << ", value type: " << type_stack_.back()->stringify() << std::endl;
		return true;
	}
	type_stack_.pop_back();

	node.array_type = std::move(array_type);

	return false;
}

bool TypeChecker::type_check_at(AtASTNode& node) {
	if(type_stack_.size() < 2) {
		err(node.line);
		std::cerr << "At operator expects 2 elements on the stack" << std::endl;
		return true;
	}

	if(type_stack_.back()->kind != DataTypeKind::ARRAY) {
		err(node.line);
		std::cerr << "At operator expects an array at the top of the stack" << std::endl;
		return true;
	}
	auto array_type = std::move(type_stack_.back());
	type_stack_.pop_back();

	if(type_stack_.back()->kind != DataTypeKind::U32) {
		err(node.line);
		std::cerr << "Array index must be of type u32, but is " << type_stack_.back()->stringify() << " instead" << std::endl;
		return true;
	}
	type_stack_.pop_back();

	type_stack_.push_back(own_ptr DataType { array_type->base->kind });

	node.array_type = std::move(array_type);

	return false;
}

bool TypeChecker::type_check_bitwise_op(BitwiseOpASTNode& node) {
	auto assert_two_elems = [&](const char* op) -> bool {
		if(type_stack_.size() < 2) {
			err(node.line);
			std::cerr << "Bitwise " << op << " operator expects two elements on the stack" << std::endl;
			return true;
		}
		return false;
	};

	auto check_and_or_xor = [&](const char* op) -> bool {
		if(assert_two_elems(op))
			return true;

		auto type1 = std::move(type_stack_.back());
		type_stack_.pop_back();
		auto type2 = std::move(type_stack_.back());
		type_stack_.pop_back();

		if(*type1 != *type2 || !type1->is_integer()) {
			err(node.line);
			std::cerr << "Bitwise " << op << " operator expects two integers of the same type on the stack" << std::endl;
			return true;
		}

		type_stack_.push_back(type1);
		node.op1_type = std::move(type1);
		node.op2_type = std::move(type2);

		return false;
	};

	// TODO: Put more constrains
	auto check_shift = [&](const char* op) -> bool {
		if(assert_two_elems(op))
			return true;

		auto count_type = std::move(type_stack_.back());
		type_stack_.pop_back();
		auto value_type = std::move(type_stack_.back());
		type_stack_.pop_back();

		if(!value_type->is_integer() || !count_type->is_integer()) {
			err(node.line);
			std::cerr << "Bitwise " << op << " operator expects two integers on the stack" << std::endl;
			return true;
		}

		type_stack_.push_back(value_type);
		node.op1_type = std::move(value_type);
		node.op2_type = std::move(count_type);

		return false;
	};

	switch(node.op_type) {
		case BitwiseOpASTNode::OpType::NOT:
			if(type_stack_.size() == 0 || !type_stack_.back()->is_integer()) {
				err(node.line);
				std::cerr << "Bitwise NOT operator expects an integer on the stack" << std::endl;
				return true;
			}
			node.op1_type = type_stack_.back();
			return false;
		case BitwiseOpASTNode::OpType::AND:
			return check_and_or_xor("AND");
		case BitwiseOpASTNode::OpType::OR:
			return check_and_or_xor("OR");
		case BitwiseOpASTNode::OpType::XOR:
			return check_and_or_xor("XOR");
		case BitwiseOpASTNode::OpType::LSHIFT:
			return check_shift("LSHIFT");
		case BitwiseOpASTNode::OpType::RSHIFT:
			return check_shift("RSHIFT");
		default: assert(0);
	}

	return false;
}

bool TypeChecker::type_check_switch(SwitchASTNode& node) {
	if(type_stack_.empty() || !type_stack_.back()->is_integer()) {
		err(node.line);
		std::cerr << "Switch statement expects an integer on the stack" << std::endl;
		return true;
	}

	if(!node.d3fault) {
		err(node.line);
		std::cerr << "Switch statement must include a default branch" << std::endl;
		return true;
	}

	node.condition_data_type = std::move(type_stack_.back());
	type_stack_.pop_back();

	auto stack_before = std::move(type_stack_);
	std::optional<TypeStack> stack_after;
	for(auto& branch : node.branches) {
		type_stack_ = stack_before;
		if(type_check_scope(*branch.scope))
			return true;
		if(stack_after) {
			if(!ranges::equal(type_stack_, *stack_after, g_deref_equal_to)) {
				err(branch.line);
				std::cerr << "Case branch yields different stack effects from those of the previous branch" << std::endl;
				return true;
			}
		}
		else
			stack_after = std::move(type_stack_);
	}

	type_stack_ = std::move(stack_before);
	if(type_check_scope(*node.d3fault))
		return true;
	if(stack_after) {
		if(!ranges::equal(type_stack_, *stack_after, g_deref_equal_to)) {
			err(node.default_line);
			std::cerr << "Default branch yields different stack effects from those of other case branches" << std::endl;
			return true;
		}
	}

	return false;
}

bool TypeChecker::type_check_functions() {
	for(auto& [k, v] : functions_) {
		type_stack_ = {};
		if(type_check_function(v))
			return true;
	}

	return false;
}

bool TypeChecker::type_check(ASTNode& node) {
	switch(node.type) {
		case ASTNode::Type::SCOPE:
			return type_check_scope(static_cast<ScopeASTNode&>(node));
		case ASTNode::Type::NUMBER:
			type_stack_.push_back(ref_ptr DataType { DataTypeKind::I32 });
			break;
		case ASTNode::Type::FN_CALL:
			return type_check_fn_call(static_cast<FnCallASTNode&>(node));
		case ASTNode::Type::ARITHMETIC_OP:
			return type_check_arithmetic_op(static_cast<ArithmeticOpASTNode&>(node));
		case ASTNode::Type::COMPARISON_OP:
			return type_check_comparison_op(static_cast<ComparisonOpASTNode&>(node));
		case ASTNode::Type::VAR_ASSIGNMENT:
			return type_check_var_assignment(static_cast<VarAssignmentASTNode&>(node));
		case ASTNode::Type::VAR_LOOKUP:
			return type_check_var_lookup(static_cast<VarLookupASTNode&>(node));
		case ASTNode::Type::IF:
			return type_check_if(static_cast<IfASTNode&>(node));
		case ASTNode::Type::ELSE:
			return type_check_else(static_cast<ElseASTNode&>(node));
		case ASTNode::Type::FN_DECL:
			break;
		case ASTNode::Type::WHILE:
			return type_check_while(static_cast<WhileASTNode&>(node));
		case ASTNode::Type::CAST:
			return type_check_cast(static_cast<CastASTNode&>(node));
		case ASTNode::Type::BUILTIN_FN_CALL:
			return type_check_builtin_fn_call(static_cast<BuiltinFnCallASTNode&>(node));
		case ASTNode::Type::VAR_DECLARATION:
			return type_check_var_declaration(static_cast<VarDeclarationASTNode&>(node));
		case ASTNode::Type::TO:
			return type_check_to(static_cast<ToASTNode&>(node));
		case ASTNode::Type::AT:
			return type_check_at(static_cast<AtASTNode&>(node));
		case ASTNode::Type::BITWISE_OP:
			return type_check_bitwise_op(static_cast<BitwiseOpASTNode&>(node));
		case ASTNode::Type::SWITCH:
			return type_check_switch(static_cast<SwitchASTNode&>(node));
		default:
			err(node.line);
			std::cerr << "Could not type check node " << std::endl;
			node.print();
			assert(0);
	}
	return false;
}

bool TypeChecker::type_check() {
	return type_check_scope(*root_, true) || type_check_functions();
}

void TypeChecker::err(int line) {
	std::cerr << filename_ << ':' << line << ": Error: ";
}

void TypeChecker::note(int line) {
	std::cerr << filename_ << ":" << line << ": Note: ";
}
