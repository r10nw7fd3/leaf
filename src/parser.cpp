// Copyright (c) 2026-2027 r10nw7fd3
// SPDX-License-Identifier: GPL-3.0-or-later

#include <iostream>
#include <cassert>
#include "parser.hpp"

static inline void print_indent(int indent) {
	while(indent--)
		std::cerr << "  ";
}

void ASTNode::print(int indent) {
	switch(type) {
#define AST_NODE_ENUMERATOR(x, y) case Type::x: static_cast<y##ASTNode*>(this)->print_impl(indent); break;
FOR_EACH_AST_NODE
#undef AST_NODE_ENUMERATOR
		default:
			assert(0);
	}
}

void ScopeASTNode::print_impl(int indent) {
	print_indent(indent);
	std::cerr << "SCOPE";
	if(var_decls.size()) {
		std::cerr << " decls: ";
		for(auto& [name, decl_node] : var_decls) {
			std::cerr << (decl_node.data_type.has_value()
					? decl_node.data_type.value()->stringify()
					: "(uninferred)") <<
				" " << name << ", ";
		}
	}
	std::cerr << std::endl;
	for(auto& node : nodes)
		node->print(indent + 1);
}

void FnDeclASTNode::print_impl(int indent) {
	print_indent(indent);
	std::cerr << "FN_DECL " << name << ": ";
	for(const auto& arg : arg_types) {
		std::cerr << arg->stringify() << ' ';
	}

	std::cerr << "-> ";

	for(const auto& ret : ret_types) {
		std::cerr << ret->stringify() << ' ';
	}

	std::cerr << std::endl;

	body->print(indent + 1);
}

void VarAssignmentASTNode::print_impl(int indent) {
	print_indent(indent);
	std::cerr << "VAR_ASSIGNMENT " << name << std::endl;
}

void ArithmeticOpASTNode::print_impl(int indent) {
	print_indent(indent);
	std::cerr << "ARITHMETIC_OP ";
	switch(op_type) {
		case OpType::ADD: std::cerr << '+'; break;
		case OpType::SUB: std::cerr << '-'; break;
		case OpType::MUL: std::cerr << '*'; break;
		case OpType::DIV: std::cerr << '/'; break;
		default:
			assert(0);
	}
	std::cerr << std::endl;
}

void ComparisonOpASTNode::print_impl(int indent) {
	print_indent(indent);
	std::cerr << "COMPARISON_OP ";
	switch(op_type) {
		case OpType::LESS: std::cerr << '<'; break;
		case OpType::LESS_OR_EQUAL: std::cerr << "<="; break;
		case OpType::GREATER: std::cerr << '>'; break;
		case OpType::GREATER_OR_EQUAL: std::cerr << ">="; break;
		default:
			assert(0);
	}
	std::cerr << std::endl;
}

void NumberASTNode::print_impl(int indent) {
	print_indent(indent);
	std::cerr << "NUMBER " << value << std::endl;
}

void FnCallASTNode::print_impl(int indent) {
	print_indent(indent);
	std::cerr << "FN_CALL " << name << std::endl;
}

void FnCallOrVarLookupASTNode::print_impl(int indent) {
	print_indent(indent);
	std::cerr << "FN_CALL_OR_VAR_LOOKUP " << name << std::endl;
}

void VarLookupASTNode::print_impl(int indent) {
	print_indent(indent);
	std::cerr << "VAR_LOOKUP " << name << std::endl;
}

void IfASTNode::print_impl(int indent) {
	print_indent(indent);
	std::cerr << "IF" << std::endl;
	body->print(indent + 1);
}

void ElseASTNode::print_impl(int indent) {
	print_indent(indent);
	std::cerr << "ELSE" << std::endl;
	body->print(indent + 1);
}

void WhileASTNode::print_impl(int indent) {
	print_indent(indent);
	std::cerr << "WHILE" << std::endl;
	condition->print(indent + 1);
	body->print(indent + 1);
	
}

void CastASTNode::print_impl(int indent) {
	print_indent(indent);
	std::cerr << "CAST " << data_type->stringify() << std::endl;
}

void BuiltinFnCallASTNode::print_impl(int indent) {
	print_indent(indent);
	std::cerr << "BUILTIN_FN_CALL " << stringify_builtin_fn_type(fn) << std::endl;
}

void VarDeclarationASTNode::print_impl(int indent) {
	print_indent(indent);
	std::cerr << "VAR_DECLARATION " << data_type.value()->stringify()
		<< " " << name << std::endl;
}

void ToASTNode::print_impl(int indent) {
	print_indent(indent);
	std::cerr << "TO" << std::endl;
}

void AtASTNode::print_impl(int indent) {
	print_indent(indent);
	std::cerr << "AT" << std::endl;
}

void BitwiseOpASTNode::print_impl(int indent) {
	print_indent(indent);
	std::cerr << "BITWISE_OP " << std::endl;
	switch(op_type) {
		case OpType::AND: std::cerr << '&'; break;
		case OpType::OR: std::cerr << '|'; break;
		case OpType::NOT: std::cerr << '~'; break;
		case OpType::LSHIFT: std::cerr << "<<"; break;
		case OpType::RSHIFT: std::cerr << ">>"; break;
		case OpType::XOR: std::cerr << '^'; break;
		default: assert(0);
	}
	std::cerr << std::endl;
}

void SwitchASTNode::print_impl(int indent) {
	print_indent(indent);
	std::cerr << "SWITCH" << std::endl;
	for(Branch& branch : branches) {
		print_indent(indent + 1);
		std::cerr << "CASE " << branch.value->value << std::endl;
		branch.scope->print_impl(indent + 2);
	}
	print_indent(indent + 1);
	std::cerr << "DEFAULT" << std::endl;
	d3fault->print_impl(indent + 2);
}

OwnPtr<DataType> Parser::parse_data_type() {
	if(expect(Token::Type::IDENTIFIER))
		return nullptr;

	std::string identifier = std::move(std::get<std::string>(tok_.value));

	auto iter = ranges::find_if(g_builtin_data_types, [&](auto& val) { return identifier == val.first; });
	if(iter == g_builtin_data_types.end()) {
		err();
		std::cerr << "Unknown type: " << identifier << std::endl;
		return nullptr;
	}

	next();

	if(tok_.type == Token::Type::OSQBRACKET) {
		next();
		if(expect(Token::Type::NUMBER))
			return nullptr;

		long long length = std::get<long long>(tok_.value);

		next();
		if(expect_next(Token::Type::CSQBRACKET))
			return nullptr;

		auto inner = own_ptr DataType { iter->second };
		return own_ptr DataType { DataTypeKind::ARRAY, std::move(inner), static_cast<size_t>(length) };
	}
	else
		return own_ptr DataType { iter->second };
}

OwnPtr<ArithmeticOpASTNode> Parser::parse_arithmetic_op() {
	auto node = own_ptr ArithmeticOpASTNode(tok_.line);
	switch(tok_.type) {
		case Token::Type::PLUS: node->op_type = ArithmeticOpASTNode::OpType::ADD; break;
		case Token::Type::MINUS: node->op_type = ArithmeticOpASTNode::OpType::SUB; break;
		case Token::Type::ASTERISK: node->op_type = ArithmeticOpASTNode::OpType::MUL; break;
		case Token::Type::SLASH: node->op_type = ArithmeticOpASTNode::OpType::DIV; break;
		default:
			assert(0);
	}
	next();
	return node;
}

OwnPtr<ComparisonOpASTNode> Parser::parse_comparison_op() {
	auto node = own_ptr ComparisonOpASTNode(tok_.line);
	switch(tok_.type) {
		case Token::Type::LESS: node->op_type = ComparisonOpASTNode::OpType::LESS; break;
		case Token::Type::LESS_OR_EQUAL: node->op_type = ComparisonOpASTNode::OpType::LESS_OR_EQUAL; break;
		case Token::Type::GREATER: node->op_type = ComparisonOpASTNode::OpType::GREATER; break;
		case Token::Type::GREATER_OR_EQUAL: node->op_type = ComparisonOpASTNode::OpType::GREATER_OR_EQUAL; break;
		case Token::Type::EQUAL: node->op_type = ComparisonOpASTNode::OpType::EQUAL; break;
		case Token::Type::NOT_EQUAL: node->op_type = ComparisonOpASTNode::OpType::NOT_EQUAL; break;
		default:
			assert(0);
	}
	next();
	return node;
}

OwnPtr<NumberASTNode> Parser::parse_number() {
	if(expect(Token::Type::NUMBER))
		return nullptr;

	auto node = own_ptr NumberASTNode(tok_.line);
	node->value = std::get<long long>(tok_.value);
	next();

	return node;
}

OwnPtr<VarAssignmentASTNode> Parser::parse_var_assignment() {
	if(expect_next(Token::Type::EQ_SIGN))
		return nullptr;

	if(expect(Token::Type::IDENTIFIER))
		return nullptr;

	auto node = own_ptr VarAssignmentASTNode(tok_.line);
	node->name = std::move(std::get<std::string>(tok_.value));

	next();

	return node;
}

OwnPtr<IfASTNode> Parser::parse_if() {
	if(expect_next(Token::Type::IF))
		return nullptr;
	if(expect_next(Token::Type::OCURLY))
		return nullptr;

	auto node = own_ptr IfASTNode(tok_.line);
	node->body = parse_scope();
	if(!node->body)
		return nullptr;
	return node;
}

OwnPtr<ElseASTNode> Parser::parse_else() {
	if(expect_next(Token::Type::ELSE))
		return nullptr;
	if(expect_next(Token::Type::OCURLY))
		return nullptr;

	auto node = own_ptr ElseASTNode(tok_.line);
	node->body = parse_scope();
	if(!node->body)
		return nullptr;
	return node;
}

OwnPtr<WhileASTNode> Parser::parse_while() {
	if(expect_next(Token::Type::WHILE))
		return nullptr;
	if(expect_next(Token::Type::OCURLY))
		return nullptr;

	auto node = own_ptr WhileASTNode(tok_.line);

	node->condition = parse_scope();
	if(!node->condition)
		return nullptr;

	if(expect_next(Token::Type::OCURLY))
		return nullptr;

	node->body = parse_scope();
	if(!node->body)
		return nullptr;

	return node;
}

OwnPtr<CastASTNode> Parser::parse_as() {
	int as_line = tok_.line;
	if(expect_next(Token::Type::AS))
		return nullptr;

	auto node = own_ptr CastASTNode(as_line);
	node->data_type = std::move(parse_data_type());
	if(!node->data_type)
		return nullptr;

	return node;
}

OwnPtr<VarDeclarationASTNode> Parser::parse_declare() {
	int line = tok_.line;
	if(expect_next(Token::Type::DECLARE))
		return nullptr;

	auto node = own_ptr VarDeclarationASTNode(line);
	node->data_type = std::move(parse_data_type());
	if(!node->data_type)
		return nullptr;

	if(expect(Token::Type::IDENTIFIER))
		return nullptr;

	node->name = std::move(std::get<std::string>(tok_.value));

	next();

	return node;
}

OwnPtr<BitwiseOpASTNode> Parser::parse_bitwise_op() {
	auto ret = own_ptr BitwiseOpASTNode(tok_.line);
	switch(tok_.type) {
		case Token::Type::AND_SIGN: ret->op_type = BitwiseOpASTNode::OpType::AND; break;
		case Token::Type::OR_SIGN: ret->op_type = BitwiseOpASTNode::OpType::OR; break;
		case Token::Type::TILDE: ret->op_type = BitwiseOpASTNode::OpType::NOT; break;
		case Token::Type::LSHIFT: ret->op_type = BitwiseOpASTNode::OpType::LSHIFT; break;
		case Token::Type::RSHIFT: ret->op_type = BitwiseOpASTNode::OpType::RSHIFT; break;
		case Token::Type::CARET: ret->op_type = BitwiseOpASTNode::OpType::XOR; break;
		default: assert(0);
	}
	next();

	return ret;
}

OwnPtr<SwitchASTNode> Parser::parse_switch() {
	auto node = own_ptr SwitchASTNode(tok_.line);
	if(expect_next(Token::Type::SWITCH))
		return nullptr;

	if(expect_next(Token::Type::OCURLY))
		return nullptr;

	while(tok_.type != Token::Type::CCURLY) {
		if(tok_.type == Token::Type::DEFAULT) {
			if(node->d3fault) {
				err();
				std::cerr << "Switch statement cannot include multiple default branches" << std::endl;
				return nullptr;
			}
			node->default_line = tok_.line;

			next();
			if(expect_next(Token::Type::OCURLY))
				return nullptr;
			node->d3fault = parse_scope();
			if(!node->d3fault)
				return nullptr;
		}
		else if(tok_.type == Token::Type::CASE) {
			int line = tok_.line;
			next();
			auto value_node = parse_number();
			if(!value_node)
				return nullptr;

			if(expect_next(Token::Type::OCURLY))
				return nullptr;

			auto scope_node = parse_scope();
			if(!scope_node)
				return nullptr;

			node->branches.emplace_back(std::move(value_node), std::move(scope_node), line);
		}
		else {
			err();
			std::cerr << "Unexpected token " << stringify_token_type(tok_.type) << " inside switch block" << std::endl;
			return nullptr;
		}
	}
	next();

	return node;
}

OwnPtr<ScopeASTNode> Parser::parse_scope() {
	auto scope = own_ptr ScopeASTNode(tok_.line);
	while(tok_.type != Token::Type::CCURLY) {
		switch(tok_.type) {
			case Token::Type::PLUS: 
			case Token::Type::MINUS:
			case Token::Type::ASTERISK:
			case Token::Type::SLASH: {
				auto node = parse_arithmetic_op();
				if(!node)
					return nullptr;
				scope->nodes.push_back(std::move(node));
				break;
			}
			case Token::Type::LESS:
			case Token::Type::LESS_OR_EQUAL:
			case Token::Type::GREATER:
			case Token::Type::GREATER_OR_EQUAL:
			case Token::Type::EQUAL:
			case Token::Type::NOT_EQUAL: {
				auto node = parse_comparison_op();
				if(!node)
					return nullptr;
				scope->nodes.push_back(std::move(node));
				break;
			}
			case Token::Type::NUMBER: {
				auto node = parse_number();
				if(!node)
					return nullptr;
				scope->nodes.push_back(std::move(node));
				break;
			}
			case Token::Type::IDENTIFIER: {
				auto node = own_ptr FnCallOrVarLookupASTNode(tok_.line);
				node->name = std::move(std::get<std::string>(tok_.value));
				scope->nodes.push_back(std::move(node));
				next();
				break;
			}
			case Token::Type::EQ_SIGN: {
				auto node = parse_var_assignment();
				if(!node)
					return nullptr;
				scope->nodes.push_back(std::move(node));
				break;
			}
			case Token::Type::IF: {
				auto node = parse_if();
				if(!node)
					return nullptr;
				scope->nodes.push_back(std::move(node));
				break;
			}
			case Token::Type::ELSE: {
				auto node = parse_else();
				if(!node)
					return nullptr;
				scope->nodes.push_back(std::move(node));
				break;
			}
			case Token::Type::WHILE: {
				auto node = parse_while();
				if(!node)
					return nullptr;
				scope->nodes.push_back(std::move(node));
				break;
			}
			case Token::Type::AS: {
				auto node = parse_as();
				if(!node)
					return nullptr;
				scope->nodes.push_back(std::move(node));
				break;
			}
			case Token::Type::DECLARE: {
				auto node = parse_declare();
				if(!node)
					return nullptr;
				scope->nodes.push_back(std::move(node));
				break;
			}
			case Token::Type::TO:
				scope->nodes.push_back(own_ptr ToASTNode { tok_.line });
				next();
				break;
			case Token::Type::AT:
				scope->nodes.push_back(own_ptr AtASTNode { tok_.line });
				next();
				break;
			case Token::Type::AND_SIGN:
			case Token::Type::OR_SIGN:
			case Token::Type::TILDE:
			case Token::Type::LSHIFT:
			case Token::Type::RSHIFT:
			case Token::Type::CARET: {
				auto node = parse_bitwise_op();
				if(!node)
					return nullptr;
				scope->nodes.push_back(std::move(node));
				break;
			}
			case Token::Type::SWITCH: {
				auto node = parse_switch();
				if(!node)
					return nullptr;
				scope->nodes.push_back(std::move(node));
				break;
			}
			default:
				err();
				std::cerr << "Unexpected token: ";
				tok_.print();
				return nullptr;
		}
	}
	next();
	return scope;
}

OwnPtr<FnDeclASTNode> Parser::parse_fn_decl() {
	int line = tok_.line;
	if(expect_next(Token::Type::FN))
		return nullptr;


	if(expect(Token::Type::IDENTIFIER))
		return nullptr;

	auto fn_decl = own_ptr FnDeclASTNode(line);
	fn_decl->name = std::move(std::get<std::string>(tok_.value));
	next();

	if(expect_next(Token::Type::COLON))
		return nullptr;
	

	while(tok_.type == Token::Type::IDENTIFIER) {
		fn_decl->arg_types.push_back(std::move(parse_data_type()));
		if(!fn_decl->arg_types.back())
			return nullptr;
	}

	if(expect_next(Token::Type::ARROW))
		return nullptr;

	while(tok_.type == Token::Type::IDENTIFIER) {
		fn_decl->ret_types.push_back(std::move(parse_data_type()));
		if(!fn_decl->ret_types.back())
			return nullptr;
	}

	if(tok_.type == Token::Type::AT_SIGN) {
		next();
		if(expect(Token::Type::IDENTIFIER))
			return nullptr;

		auto& attribute = std::get<std::string>(tok_.value);
		if(attribute == "external")
			fn_decl->add_attribute(FnDeclASTNode::Attribute::EXTERNAL);
		else {
			err();
			std::cerr << "Unrecognized function attribute: " << attribute << std::endl;
			return nullptr;
		}

		next();
	}

	if(expect_next(Token::Type::OCURLY))
		return nullptr;

	fn_decl->body = std::move(parse_scope());
	if(!fn_decl->body)
		return nullptr;

	if(fn_decl->has_attribute(FnDeclASTNode::Attribute::EXTERNAL) && fn_decl->body->nodes.size() != 0) {
		err();
		std::cerr << "External functions must have an empty body" << std::endl;
		return nullptr;
	}

	return fn_decl;
}

OwnPtr<ScopeASTNode> Parser::parse() {
	next();
	auto root = own_ptr ScopeASTNode(tok_.line);
	while(tok_.type != Token::Type::END) {
		switch(tok_.type) {
			case Token::Type::END:
				return root;
			case Token::Type::PLUS: 
			case Token::Type::MINUS:
			case Token::Type::ASTERISK:
			case Token::Type::SLASH: {
				auto node = parse_arithmetic_op();
				if(!node)
					return nullptr;
				root->nodes.push_back(std::move(node));
				break;
			}
			case Token::Type::LESS:
			case Token::Type::LESS_OR_EQUAL:
			case Token::Type::GREATER:
			case Token::Type::GREATER_OR_EQUAL:
			case Token::Type::EQUAL:
			case Token::Type::NOT_EQUAL: {
				auto node = parse_comparison_op();
				if(!node)
					return nullptr;
				root->nodes.push_back(std::move(node));
				break;
			}
			case Token::Type::FN: {
				 auto node = parse_fn_decl();
				if(!node)
					return nullptr;
				root->nodes.push_back(std::move(node));
				break;
			}
			case Token::Type::NUMBER: {
				auto node = parse_number();
				if(!node)
					return nullptr;
				root->nodes.push_back(std::move(node));
				break;
			}
			case Token::Type::IDENTIFIER: {
				auto node = own_ptr FnCallOrVarLookupASTNode(tok_.line);
				node->name = std::move(std::get<std::string>(tok_.value));
				root->nodes.push_back(std::move(node));
				next();
				break;
			}
			case Token::Type::EQ_SIGN: {
				auto node = parse_var_assignment();
				if(!node)
					return nullptr;
				root->nodes.push_back(std::move(node));
				break;
			}
			case Token::Type::IF: {
				auto node = parse_if();
				if(!node)
					return nullptr;
				root->nodes.push_back(std::move(node));
				break;
			}
			case Token::Type::ELSE: {
				auto node = parse_else();
				if(!node)
					return nullptr;
				root->nodes.push_back(std::move(node));
				break;
			}
			case Token::Type::WHILE: {
				auto node = parse_while();
				if(!node)
					return nullptr;
				root->nodes.push_back(std::move(node));
				break;
			}
			case Token::Type::AS: {
				auto node = parse_as();
				if(!node)
					return nullptr;
				root->nodes.push_back(std::move(node));
				break;
			}
			case Token::Type::DECLARE: {
				auto node = parse_declare();
				if(!node)
					return nullptr;
				root->nodes.push_back(std::move(node));
				break;
			}
			case Token::Type::TO:
				root->nodes.push_back(own_ptr ToASTNode { tok_.line });
				next();
				break;
			case Token::Type::AT:
				root->nodes.push_back(own_ptr AtASTNode { tok_.line });
				next();
				break;
			case Token::Type::AND_SIGN:
			case Token::Type::OR_SIGN:
			case Token::Type::TILDE:
			case Token::Type::LSHIFT:
			case Token::Type::RSHIFT:
			case Token::Type::CARET: {
				auto node = parse_bitwise_op();
				if(!node)
					return nullptr;
				root->nodes.push_back(std::move(node));
				break;
			}
			case Token::Type::SWITCH: {
				auto node = parse_switch();
				if(!node)
					return nullptr;
				root->nodes.push_back(std::move(node));
				break;
			}
			default:
				err();
				std::cerr << "Unexpected token: ";
				tok_.print();
				return nullptr;
		}
	}
	return root;
}

bool Parser::expect(Token::Type type) {
	if(tok_.type != type) {
		err();
		std::cerr << "Expected " << stringify_token_type(type) << ", got "
			<< stringify_token_type(tok_.type) << std::endl;
		return true;
	}
	return false;
}

bool Parser::expect_next(Token::Type type) {
	if(!expect(type)) {
		next();
		return false;
	}
	return true;
}
