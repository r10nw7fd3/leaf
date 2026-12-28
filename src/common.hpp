// Copyright (c) 2026 r10nw7fd3
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <string_view>
#include <utility>
#include <ranges>
#include <array>
#include <cassert>

using namespace std::string_view_literals;
namespace ranges = std::ranges;
namespace views = std::views;

enum class BuiltinFnType {
	SWAP,
	DROP,
	DUP
};

static const std::array<std::pair<const char*, BuiltinFnType>, 3> g_builtin_functions = {{
	{ "swap", BuiltinFnType::SWAP },
	{ "drop", BuiltinFnType::DROP },
	{ "dup", BuiltinFnType::DUP }
}};

static inline std::string_view stringify_builtin_fn_type(BuiltinFnType type) {
	switch(type) {
		case BuiltinFnType::SWAP:
			return "swap"sv;
		case BuiltinFnType::DROP:
			return "drop"sv;
		case BuiltinFnType::DUP:
			return "dup"sv;
		default:
			assert(0);
	}
}
