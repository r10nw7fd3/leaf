// Copyright (c) 2026 r10nw7fd3
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <string_view>

struct ScopeASTNode;

void rewrite_fn_call_or_var_lookup_nodes(ScopeASTNode& root);
void attribute_scope_nodes_with_var_decls(ScopeASTNode& root);
bool check_ifs_before_elses(ScopeASTNode& root, std::string_view filename);
