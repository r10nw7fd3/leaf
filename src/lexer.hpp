// Copyright (c) 2026-2027 r10nw7fd3
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <variant>
#include <string>
#include <cctype>
#include "common.hpp"
#include "data_type.hpp"
#include "ptrs.hpp"

#define FOR_EACH_TOKEN_TYPE \
		TOKEN_TYPE_ENUMERATOR(END) \
		TOKEN_TYPE_ENUMERATOR(COLON) \
		TOKEN_TYPE_ENUMERATOR(IDENTIFIER) \
		TOKEN_TYPE_ENUMERATOR(NUMBER) \
		TOKEN_TYPE_ENUMERATOR(FN) \
		TOKEN_TYPE_ENUMERATOR(OCURLY) \
		TOKEN_TYPE_ENUMERATOR(CCURLY) \
		TOKEN_TYPE_ENUMERATOR(PLUS) \
		TOKEN_TYPE_ENUMERATOR(MINUS) \
		TOKEN_TYPE_ENUMERATOR(ASTERISK) \
		TOKEN_TYPE_ENUMERATOR(SLASH) \
		TOKEN_TYPE_ENUMERATOR(ARROW) \
		TOKEN_TYPE_ENUMERATOR(EQ_SIGN) \
		TOKEN_TYPE_ENUMERATOR(IF) \
		TOKEN_TYPE_ENUMERATOR(ELSE) \
		TOKEN_TYPE_ENUMERATOR(WHILE) \
		TOKEN_TYPE_ENUMERATOR(AS) \
		TOKEN_TYPE_ENUMERATOR(AT_SIGN) \
		TOKEN_TYPE_ENUMERATOR(LESS) \
		TOKEN_TYPE_ENUMERATOR(LESS_OR_EQUAL) \
		TOKEN_TYPE_ENUMERATOR(GREATER) \
		TOKEN_TYPE_ENUMERATOR(GREATER_OR_EQUAL) \
		TOKEN_TYPE_ENUMERATOR(EQUAL) \
		TOKEN_TYPE_ENUMERATOR(NOT_EQUAL) \
		TOKEN_TYPE_ENUMERATOR(DECLARE) \
		TOKEN_TYPE_ENUMERATOR(OSQBRACKET) \
		TOKEN_TYPE_ENUMERATOR(CSQBRACKET) \
		TOKEN_TYPE_ENUMERATOR(AT) \
		TOKEN_TYPE_ENUMERATOR(TO) \
		TOKEN_TYPE_ENUMERATOR(AND_SIGN) \
		TOKEN_TYPE_ENUMERATOR(OR_SIGN) \
		TOKEN_TYPE_ENUMERATOR(TILDE) \
		TOKEN_TYPE_ENUMERATOR(LSHIFT) \
		TOKEN_TYPE_ENUMERATOR(RSHIFT) \
		TOKEN_TYPE_ENUMERATOR(CARET) \
		TOKEN_TYPE_ENUMERATOR(SWITCH) \
		TOKEN_TYPE_ENUMERATOR(CASE) \
		TOKEN_TYPE_ENUMERATOR(DEFAULT)

struct Token {
	enum class Type {
#define TOKEN_TYPE_ENUMERATOR(x) x,
FOR_EACH_TOKEN_TYPE
#undef TOKEN_TYPE_ENUMERATOR
	};

	int line;
	Type type;
	std::variant<std::monostate, std::string,
		long long, BuiltinFnType> value {};

	void print();
};

static inline std::string_view stringify_token_type(Token::Type type) {
	switch(type) {
#define TOKEN_TYPE_ENUMERATOR(x) case Token::Type::x: return #x##sv;
FOR_EACH_TOKEN_TYPE
#undef TOKEN_TYPE_ENUMERATOR
		default:
			assert(0);
	}
}

class Lexer {
public:
	Lexer(std::string_view code)
		: code_(code) {}

	Token next();
private:
	std::string_view code_;
	int line_ = 1;

	inline bool eof() { return code_.size() == 0; }
	inline void chop() { code_.remove_prefix(1); }
	inline char ch() { return code_.front(); }

	inline bool is_valid_identifier() {
		return
			isalnum(ch()) || ch() == '_';
	}

	inline bool is_hex_digit() {
		return isdigit(ch()) || (ch() >= 'a' && ch() <= 'f') ||
			(ch() >= 'A' && ch() <= 'F');
	}

	inline unsigned char decode_hex_digit() {
		if(isdigit(ch()))
			return ch() - '0';
		if(ch() >= 'a' && ch() <= 'f')
			return ch() - 'a' + 10;
		if(ch() >= 'A' && ch() <= 'F')
			return ch() - 'A' + 10;
		assert(0);
	}
};
