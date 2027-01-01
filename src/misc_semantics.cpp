// Copyright (c) 2026-2027 r10nw7fd3
// SPDX-License-Identifier: GPL-3.0-or-later

#include <algorithm>
#include <cassert>
#include "parser.hpp"

// TODO: All of this should generate a HIR instead of operating on an AST

namespace fn_call_or_var_lookup_rewriting {

static std::vector<std::string*> collect_functions(ScopeASTNode& root) {
	std::vector<std::string*> ret;
	for(auto& node : root.nodes) {
		if(node->type == ASTNode::Type::FN_DECL)
			ret.push_back(&static_cast<FnDeclASTNode&>(*node).name);
	}

	return ret;
}

static void rewrite_node(ScopeASTNode& scope, size_t index, std::vector<std::string*>& functions) {
	assert(scope.nodes[index]->type == ASTNode::Type::FN_CALL_OR_VAR_LOOKUP);
	auto& old_node = static_cast<FnCallOrVarLookupASTNode&>(*scope.nodes[index]);
	auto functions_iter = ranges::find_if(functions, [&old_node](auto* val) { return old_node.name == *val; });
	if(functions_iter == functions.end()) {
		auto builtin_iter = ranges::find_if(g_builtin_functions, [&](const auto& val) { return old_node.name == val.first; });
		if(builtin_iter == g_builtin_functions.end()) {
			auto var_lookup_node = own_ptr VarLookupASTNode(old_node.line);
			var_lookup_node->name = std::move(old_node.name);
			scope.nodes[index] = std::move(var_lookup_node);
		}
		else {
			auto builtin_call_node = own_ptr BuiltinFnCallASTNode(old_node.line);
			builtin_call_node->fn = builtin_iter->second;
			scope.nodes[index] = std::move(builtin_call_node);
		}
	}
	else {
		auto fn_call_node = own_ptr FnCallASTNode(old_node.line);
		fn_call_node->name = std::move(old_node.name);
		scope.nodes[index] = std::move(fn_call_node);
	}
}

static void traverse_scope(ScopeASTNode& scope, std::vector<std::string*>& functions) {
	for(size_t i = 0; i < scope.nodes.size(); ++i) {
		auto& node = *scope.nodes[i];
		switch(node.type) {
			case ASTNode::Type::FN_CALL_OR_VAR_LOOKUP:
				rewrite_node(scope, i, functions);
				break;
			case ASTNode::Type::FN_DECL:
				traverse_scope(*static_cast<FnDeclASTNode&>(node).body, functions);
				break;
			case ASTNode::Type::IF:
				traverse_scope(*static_cast<IfASTNode&>(node).body, functions);
				break;
			case ASTNode::Type::ELSE:
				traverse_scope(*static_cast<ElseASTNode&>(node).body, functions);
				break;
			case ASTNode::Type::WHILE: {
				auto& while_node = static_cast<WhileASTNode&>(node);
				traverse_scope(*while_node.condition, functions);
				traverse_scope(*while_node.body, functions);
				break;
			}
			case ASTNode::Type::SWITCH: {
				auto& switch_node = static_cast<SwitchASTNode&>(node);
				for(SwitchASTNode::Branch& branch : switch_node.branches)
					traverse_scope(*branch.scope, functions);
				if(switch_node.d3fault)
					traverse_scope(*switch_node.d3fault, functions);
				break;
			}
			default:
				break;
		}
	}
}

} // namespace fn_call_or_var_lookup_rewriting

void rewrite_fn_call_or_var_lookup_nodes(ScopeASTNode& root) {
	auto functions = fn_call_or_var_lookup_rewriting::collect_functions(root);
	fn_call_or_var_lookup_rewriting::traverse_scope(root, functions);
}

using ScopeInfo = std::vector<VarDeclOrDefASTNode*>;
namespace scope_node_var_decl_attribution {

static void maybe_add_var_decl_to_scope(ScopeASTNode& scope, std::vector<ScopeInfo>& scope_stack,
		VarDeclOrDefASTNode& node) {
	for(auto info_iter = scope_stack.rbegin(); info_iter != scope_stack.rend(); ++info_iter) {
		ScopeInfo& info = *info_iter;
		auto iter = ranges::find_if(info, [&node](auto* val) { return val->name == node.name; });
		if(iter != info.end()) // Found, so this node is not a declaration
			return;
	}

	scope.var_decls.insert({ node.name, node });
	scope_stack.back().push_back(&node);
}

static void traverse_scope(ScopeASTNode& scope, std::vector<ScopeInfo>& scope_stack) {
	scope_stack.emplace_back();
	for(auto& node : scope.nodes) {
		switch(node->type) {
			case ASTNode::Type::VAR_ASSIGNMENT:
			case ASTNode::Type::VAR_DECLARATION: {
				auto& var_decl_or_def = static_cast<VarDeclOrDefASTNode&>(*node);
				maybe_add_var_decl_to_scope(scope, scope_stack, var_decl_or_def);
				break;
			}
			case ASTNode::Type::SCOPE:
				traverse_scope(static_cast<ScopeASTNode&>(*node), scope_stack);
				break;
			case ASTNode::Type::FN_DECL:
				traverse_scope(*static_cast<FnDeclASTNode&>(*node).body, scope_stack);
				break;
			case ASTNode::Type::IF:
				traverse_scope(*static_cast<IfASTNode&>(*node).body, scope_stack);
				break;
			case ASTNode::Type::WHILE: {
				auto& while_node = static_cast<WhileASTNode&>(*node);
				traverse_scope(*while_node.condition, scope_stack);
				traverse_scope(*while_node.body, scope_stack);
				break;
			}
			case ASTNode::Type::SWITCH: {
				auto& switch_node = static_cast<SwitchASTNode&>(*node);
				for(SwitchASTNode::Branch& branch : switch_node.branches)
					traverse_scope(*branch.scope, scope_stack);
				if(switch_node.d3fault)
					traverse_scope(*switch_node.d3fault, scope_stack);
				break;
			}
			default:
				break;
		}
	}
	scope_stack.pop_back();
}

} // namespace scope_node_var_decl_attribution

void attribute_scope_nodes_with_var_decls(ScopeASTNode& root) {
	std::vector<ScopeInfo> scope_stack;
	scope_node_var_decl_attribution::traverse_scope(root, scope_stack);
}

bool check_ifs_before_elses(ScopeASTNode& scope, std::string_view filename) {
	for(size_t i = 0; i < scope.nodes.size(); ++i) {
		ASTNode& node = *scope.nodes[i];
		switch(node.type) {
			case ASTNode::Type::FN_DECL:
				if(!check_ifs_before_elses(*static_cast<FnDeclASTNode&>(node).body, filename))
					return false;
				break;
			case ASTNode::Type::SCOPE:
				if(!check_ifs_before_elses(static_cast<ScopeASTNode&>(node), filename))
					return false;
				break;
			case ASTNode::Type::WHILE: {
				auto& while_node = static_cast<WhileASTNode&>(node);
				if(!check_ifs_before_elses(*while_node.condition, filename)
						|| !check_ifs_before_elses(*while_node.body, filename))
					return false;
				break;
			}
			case ASTNode::Type::IF:
				if(!check_ifs_before_elses(*static_cast<IfASTNode&>(node).body, filename))
					return false;
				break;
			case ASTNode::Type::ELSE: {
				if(i == 0 || scope.nodes[i-1]->type != ASTNode::Type::IF) {
					std::cerr << filename << ':' << node.line << ": Error: Else without if" << std::endl;
					return false;
				}
				ElseASTNode& else_node = static_cast<ElseASTNode&>(node);
				else_node.if_node = static_cast<IfASTNode*>(scope.nodes[i-1].get());
				if(!check_ifs_before_elses(*else_node.body, filename))
					return false;
				break;
			}
			case ASTNode::Type::SWITCH: {
				auto& switch_node = static_cast<SwitchASTNode&>(node);
				for(SwitchASTNode::Branch& branch : switch_node.branches)
					if(!check_ifs_before_elses(*branch.scope, filename))
						return false;
				if(switch_node.d3fault)
					if(!check_ifs_before_elses(*switch_node.d3fault, filename))
						return false;
				break;
			}
			default:
				break;
		}
	}
	return true;
}
