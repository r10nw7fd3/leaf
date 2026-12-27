// Copyright (c) 2026 r10nw7fd3
// SPDX-License-Identifier: GPL-3.0-or-later

#include <iostream>
#include <cassert>
#include "lexer.hpp"

void Token::print() {
	switch(type) {
		case Type::END:
		case Type::COLON:
		case Type::FN:
		case Type::OCURLY:
		case Type::CCURLY:
		case Type::PLUS:
		case Type::MINUS:
		case Type::ASTERISK:
		case Type::SLASH:
		case Type::ARROW:
		case Type::EQ_SIGN:
		case Type::IF:
		case Type::ELSE:
		case Type::WHILE:
		case Type::AS:
		case Type::AT_SIGN:
		case Type::LESS:
		case Type::LESS_OR_EQUAL:
		case Type::GREATER:
		case Type::GREATER_OR_EQUAL:
		case Type::EQUAL:
		case Type::NOT_EQUAL:
		case Type::DECLARE:
			std::cerr << stringify_token_type(type) << std::endl;
			break;
		case Type::NUMBER:
			std::cerr << "NUMBER " << std::get<long long>(value) << std::endl;
			break;
		case Type::IDENTIFIER:
			std::cerr << "IDENTIFIER " << std::get<std::string>(value) << std::endl;
			break;
		case Type::DATA_TYPE:
			std::cerr << "DATA_TYPE " << std::get<OwnPtr<DataType>>(value)->stringify() << std::endl;
			break;
		default:
			assert(0);
	}
}

static const std::pair<const char*, Token::Type> g_keywords[] = {
	{ "fn", Token::Type::FN },
	{ "if", Token::Type::IF },
	{ "else", Token::Type::ELSE },
	{ "while", Token::Type::WHILE },
	{ "as", Token::Type::AS },
	{ "declare", Token::Type::DECLARE }
};

static const std::pair<const char*, DataTypeKind> g_types[] = {
	{ "i32", DataTypeKind::I32 },
	{ "u32", DataTypeKind::U32 },
	{ "i16", DataTypeKind::I16 },
	{ "u16", DataTypeKind::U16 },
	{ "i64", DataTypeKind::I64 },
	{ "u64", DataTypeKind::U64 }
};

Token Lexer::next() {
again:
	if(eof())
		return Token { line_, Token::Type::END };

	if(isspace(ch())) {
		do {
			if(ch() == '\n')
				++line_;
			chop();
		}
		while(!eof() && isspace(ch()));
	}

	if(ch() == ';') {
		while(!eof() && ch() != '\n')
			chop();
		++line_;
		chop();
		goto again; // Next line may also be a comment so try lexing again
	}

	if(ch() == ':') {
		chop();
		return Token { line_, Token::Type::COLON };
	}

	if(ch() == '{') {
		chop();
		return Token { line_, Token::Type::OCURLY };
	}

	if(ch() == '}') {
		chop();
		return Token { line_, Token::Type::CCURLY };
	}

	
	if(ch() == '+') {
		chop();
		return Token { line_, Token::Type::PLUS };
	}

	if(ch() == '-') {
		chop();
		if(!eof() && ch() == '>') {
			chop();
			return Token { line_, Token::Type::ARROW };
		}
		return Token { line_, Token::Type::MINUS };
	}

	if(ch() == '*') {
		chop();
		return Token { line_, Token::Type::ASTERISK };
	}

	if(ch() == '/') {
		chop();
		return Token { line_, Token::Type::SLASH };
	}

	if(ch() == '=') {
		chop();
		if(!eof() && ch() == '=') {
			chop();
			return Token { line_, Token::Type::EQUAL };
		}
		return Token { line_, Token::Type::EQ_SIGN };
	}

	if(ch() == '@') {
		chop();
		return Token { line_, Token::Type::AT_SIGN };
	}

	if(ch() == '<') {
		chop();
		if(!eof() && ch() == '=') {
			chop();
			return Token { line_, Token::Type::LESS_OR_EQUAL };
		}
		return Token { line_, Token::Type::LESS };
	}

	if(ch() == '>') {
		chop();
		if(!eof() && ch() == '=') {
			chop();
			return Token { line_, Token::Type::GREATER_OR_EQUAL };
		}
		return Token { line_, Token::Type::GREATER };
	}

	if(ch() == '!') {
		if(code_.size() > 1 && code_[1] == '=') {
			chop();
			chop();
			return Token { line_, Token::Type::NOT_EQUAL };
		}
	}

	if(isdigit(ch())) {
		int number = 0;
		do {
			number *= 10;
			number += ch() - '0';
			chop();
		} while(!eof() && isdigit(ch()));
		return Token { line_, Token::Type::NUMBER, number };
	}

	std::string identifier;
	while(!eof() && is_valid_identifier()) {
		identifier += ch();
		chop();
	}
	if(identifier == "")
		return Token { line_, Token::Type::END };

	for(auto [name, type] : g_keywords) {
		if(identifier == name)
			return Token { line_, type, std::move(identifier) };
	}

	for(auto [name, kind] : g_types)
		if(identifier == name)
			return Token { line_, Token::Type::DATA_TYPE, own_ptr DataType{ kind, nullptr } };

	return Token { line_, Token::Type::IDENTIFIER, std::move(identifier) };
}
