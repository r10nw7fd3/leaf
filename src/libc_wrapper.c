// Copyright (c) 2026 r10nw7fd3
// SPDX-License-Identifier: GPL-3.0-or-later

#include <stdio.h>
#include <stdint.h>

typedef int32_t i32; typedef uint32_t u32; typedef int16_t i16; typedef uint16_t u16; typedef int64_t i64; typedef uint64_t u64; typedef int8_t i8; typedef uint8_t u8;
typedef union { i32 as_i32; u32 as_u32; i16 as_i16; u16 as_u16; i64 as_i64; u64 as_u64; i8 as_i8; u8 as_u8; void* as_ptr; } Value;
extern Value g_stack[1024];
extern Value* sp;

void push(Value val);
Value pop(void);
void swap(void);
void drop(void);

void PrintI32(void) {
	Value val = pop();
	printf("%d\n", val.as_i32);
}

void LessThan(void) {
	Value a = pop();
	Value b = pop();
	Value res;
	res.as_u32 = b.as_i32 < a.as_i32;
	push(res);
}
