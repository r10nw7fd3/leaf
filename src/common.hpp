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
	DROP
};

static const std::array<std::pair<const char*, BuiltinFnType>, 2> g_builtin_functions = {{
	{ "swap", BuiltinFnType::SWAP },
	{ "drop", BuiltinFnType::DROP }
}};

static inline std::string_view stringify_builtin_fn_type(BuiltinFnType type) {
	switch(type) {
		case BuiltinFnType::SWAP:
			return "swap"sv;
		case BuiltinFnType::DROP:
			return "drop"sv;
		default:
			assert(0);
	}
}
