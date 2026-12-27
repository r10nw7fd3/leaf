// Copyright (c) 2026 r10nw7fd3
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <string_view>
#include <array>
#include <cassert>
#include "ptrs.hpp"

using namespace std::string_view_literals;

enum class DataTypeKind {
	I32,
	U32,
	I16,
	U16,
	I64,
	U64,

	ARRAY
};

struct DataType {
	DataTypeKind kind;

	OwnPtr<DataType> base = nullptr;
	size_t array_length = 0;

	bool operator==(const DataType& other) const {
		if(kind != other.kind)
			return false;
		if(kind == DataTypeKind::ARRAY)
			return array_length == other.array_length &&
				base && other.base && *base == *other.base;
		return true;
	}

	bool operator!=(const DataType& other) const {
		return !operator==(other);
	}

	std::string_view stringify() const {
		switch(kind) {
			case DataTypeKind::I32:
				return "i32"sv;
			case DataTypeKind::U32:
				return "u32"sv;
			case DataTypeKind::I16:
				return "i16"sv;
			case DataTypeKind::U16:
				return "u16"sv;
			case DataTypeKind::I64:
				return "i64"sv;
			case DataTypeKind::U64:
				return "u64"sv;
			case DataTypeKind::ARRAY:
				switch(base->kind) {
					case DataTypeKind::I32:
						return "i32[]"sv;
					case DataTypeKind::U32:
						return "u32[]"sv;
					case DataTypeKind::I16:
						return "i16[]"sv;
					case DataTypeKind::U16:
						return "u16[]"sv;
					case DataTypeKind::I64:
						return "i64[]"sv;
					case DataTypeKind::U64:
						return "u64[]"sv;
					default:
						assert(0);
				}
			default:
				assert(0);
		}
	}

	bool is_integer() const {
		return kind == DataTypeKind::I32 || kind == DataTypeKind::U32 ||
			kind == DataTypeKind::I16 || kind == DataTypeKind::U16 ||
			kind == DataTypeKind::I64 || kind == DataTypeKind::U64;
	}
};

static const std::array<std::pair<const char*, DataTypeKind>, 6> g_builtin_data_types = {{
	{ "i32", DataTypeKind::I32 },
	{ "u32", DataTypeKind::U32 },
	{ "i16", DataTypeKind::I16 },
	{ "u16", DataTypeKind::U16 },
	{ "i64", DataTypeKind::I64 },
	{ "u64", DataTypeKind::U64 }
}};
