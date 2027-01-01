// Copyright (c) 2026-2027 r10nw7fd3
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
		case Type::OSQBRACKET:
		case Type::CSQBRACKET:
		case Type::TO:
		case Type::AT:
		case Type::AND_SIGN:
		case Type::OR_SIGN:
		case Type::TILDE:
		case Type::LSHIFT:
		case Type::RSHIFT:
		case Type::CARET:
		case Type::SWITCH:
		case Type::CASE:
		case Type::DEFAULT:
			std::cerr << stringify_token_type(type) << std::endl;
			break;
		case Type::NUMBER:
			std::cerr << "NUMBER " << std::get<long long>(value) << std::endl;
			break;
		case Type::IDENTIFIER:
			std::cerr << "IDENTIFIER " << std::get<std::string>(value) << std::endl;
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
	{ "declare", Token::Type::DECLARE },
	{ "to", Token::Type::TO },
	{ "at", Token::Type::AT },
	{ "switch", Token::Type::SWITCH },
	{ "case", Token::Type::CASE },
	{ "default", Token::Type::DEFAULT }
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
		if(!eof() && ch() == '<') {
			chop();
			return Token { line_, Token::Type::LSHIFT };
		}
		return Token { line_, Token::Type::LESS };
	}

	if(ch() == '>') {
		chop();
		if(!eof() && ch() == '=') {
			chop();
			return Token { line_, Token::Type::GREATER_OR_EQUAL };
		}
		if(!eof() && ch() == '>') {
			chop();
			return Token { line_, Token::Type::RSHIFT };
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

	if(ch() == '[') {
		chop();
		return Token { line_, Token::Type::OSQBRACKET };
	}

	if(ch() == ']') {
		chop();
		return Token { line_, Token::Type::CSQBRACKET };
	}

	if(ch() == '&') {
		chop();
		return Token { line_, Token::Type::AND_SIGN };
	}

	if(ch() == '|') {
		chop();
		return Token { line_, Token::Type::OR_SIGN };
	}

	if(ch() == '~') {
		chop();
		return Token { line_, Token::Type::TILDE };
	}

	if(ch() == '^') {
		chop();
		return Token { line_, Token::Type::CARET };
	}

	if(ch() == '$') {
		chop();
		int number = 0;
		while(!eof() && is_hex_digit()) {
			number *= 16;
			number += decode_hex_digit();
			chop();
		}
		return Token { line_, Token::Type::NUMBER, number };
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

	return Token { line_, Token::Type::IDENTIFIER, std::move(identifier) };
}
