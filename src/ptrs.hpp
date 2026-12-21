// Copyright (c) 2025-2026 r10nw7fd3
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <memory>

struct OwnPtrHelper {
	template<typename T>
	auto operator*(T* addr) {
		return std::unique_ptr<T>(addr);
	}
};
#define own_ptr OwnPtrHelper{}* new

struct RefPtrHelper {
	template<typename T>
	auto operator*(T* addr) {
		return std::shared_ptr<T>(addr);
	}
};
#define ref_ptr RefPtrHelper{}* new

#define OwnPtr std::unique_ptr
#define RefPtr std::shared_ptr
