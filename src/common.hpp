// Copyright (c) 2026 r10nw7fd3
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <string_view>
#include <cassert>

using namespace std::string_view_literals;

enum class BuiltinFnType {
	SWAP,
	DROP,
	PRINT_I32
};

static inline std::string_view stringify_builtin_fn_type(BuiltinFnType type) {
	switch(type) {
		case BuiltinFnType::SWAP:
			return "swap"sv;
		case BuiltinFnType::DROP:
			return "drop"sv;
		case BuiltinFnType::PRINT_I32:
			return "print_i32"sv;
		default:
			assert(0);
	}
}
