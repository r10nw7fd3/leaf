" https://vim.fandom.com/wiki/Creating_your_own_syntax_files

if exists("b:current_syntax")
	finish
endif

syn keyword leaf_conditionals if else
syn keyword leaf_repeat while
syn keyword leaf_misc_keywords fn as declare to at switch case default
syn keyword leaf_types i8 u8 i16 u16 i32 u32 i64 u64
syn keyword leaf_operators - + * / < > <= >= =
syn keyword leaf_todo TODO FIXME XXX contained
syn region leaf_comment start=";.*" end="$" contains=leaf_todo
syn match leaf_number '\S\@<!\d\+'
syn match leaf_number '\$\x\+'

hi def link leaf_conditionals Conditional
hi def link leaf_repeat Repeat
hi def link leaf_misc_keywords Keyword
hi def link leaf_types Type
hi def link leaf_operators Operator
hi def link leaf_todo Todo
hi def link leaf_comment Comment
hi def link leaf_number Constant

let b:current_syntax = "leaf"
