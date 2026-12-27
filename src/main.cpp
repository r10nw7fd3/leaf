// Copyright (c) 2026 r10nw7fd3
// SPDX-License-Identifier: GPL-3.0-or-later

#include <iostream>
#include <fstream>
#include <cstring>
#include <cstdlib>
#include <unistd.h>
#include <sys/wait.h>
#include "parser.hpp"
#include "type_checker.hpp"
#include "c_transpiler.hpp"
#include "misc_semantics.hpp"

static void usage() {
	std::cerr << "Usage: leaf [ -tokens | -ast | -print-c | -out <filename> | -dont-cc | -with-c <filename> | -cc <command> | -cc-arg <arg> ] <input>" << std::endl;
}

static int run_command(const char* command, char* argv[]) {
	for(size_t i = 0; argv[i]; ++i) {
		std::cerr << argv[i] << ' ';
	}
	std::cerr << std::endl;

	pid_t pid = fork();
	if(pid < 0)
		return 1;
	else if(pid == 0) {
		execvp(command, argv);
		exit(1);
	}
	else {
		int code;
		wait(&code);
		return code;
	}

	return 1;
}

static int call_cc(const char* c_filename, const char* output_filename,
		const std::vector<const char*>& additional_c_sources, const char* compiler,
		const std::vector<const char*>& additional_compiler_args) {

	std::vector<const char*> argv = { compiler, "-Wall", "-Wextra", "-Wno-unused-variable",
		"-Wno-unused-function", "-std=c99", "-O2", "-o", output_filename, c_filename };
	argv.insert(argv.end(), additional_c_sources.begin(), additional_c_sources.end());
	argv.insert(argv.end(), additional_compiler_args.begin(), additional_compiler_args.end());
	argv.push_back(nullptr);
	return run_command(compiler, const_cast<char**>(argv.data()));
}

int main(int argc, char** argv) {
	if(argc < 2) {
		usage();
		return 1;
	}

	bool print_tokens = false;
	bool print_ast = false;
	bool input_filename_is_set = false;
	std::string_view input_filename;
	const char* output_filename = nullptr;
	bool print_c = false;
	bool dont_cc = false;
	std::vector<const char*> additional_c_sources;
	const char* compiler = "gcc";
	std::vector<const char*> additional_compiler_args;

	for(int i = 1; i < argc; ++i) {
		if(!strcmp(argv[i], "-tokens"))
			print_tokens = true;
		else if(!strcmp(argv[i], "-ast"))
			print_ast = true;
		else if(!strcmp(argv[i], "-print-c"))
			print_c = true;
		else if(!strcmp(argv[i], "-dont-cc"))
			dont_cc = true;
		else if(!strcmp(argv[i], "-out") && i + 1 < argc) 
			output_filename = argv[++i];
		else if(!strcmp(argv[i], "-with-c") && i + 1 < argc)
			additional_c_sources.push_back(argv[++i]);
		else if(!strcmp(argv[i], "-cc") && i + 1 < argc)
			compiler = argv[++i];
		else if(!strcmp(argv[i], "-cc-arg") && i + 1 < argc)
			additional_compiler_args.push_back(argv[++i]);

		else if(!input_filename_is_set) {
			input_filename_is_set = true;
			input_filename = argv[i];
		}

		else {
			usage();
			return 1;
		}
	}

	if(!output_filename)
		output_filename = "output";

	std::string c_source_filename { input_filename };
	c_source_filename += ".c";

	std::ifstream ifs(input_filename.data());
	if(!ifs) {
		std::cerr << "Failed to open " << input_filename << std::endl;
		return 1;
	}

	std::string input((std::istreambuf_iterator<char>(ifs)),
		std::istreambuf_iterator<char>());

	//std::string_view code = "fn sum: int int -> int { + } 34 sum"sv;
	Parser parser(input, input_filename, print_tokens);
	//Token token;
	//while((token = lexer.next()).type != Token::Type::END) {
	//	token.print();
	//}

	std::cerr << "Parsing" << std::endl;

	RefPtr<ScopeASTNode> ast = parser.parse();
	if(!ast)
		return 1;

	std::cerr << "Resolving syntactical ambiguity" << std::endl;

	rewrite_fn_call_or_var_lookup_nodes(*ast);
	if(!check_ifs_before_elses(*ast, input_filename))
		return 1;
	attribute_scope_nodes_with_var_decls(*ast);

	if(print_ast)
		ast->print();

	std::cerr << "Checking types" << std::endl;

	TypeChecker type_checker(ast, input_filename);
	bool fail = type_checker.type_check();
	if(fail)
		return 1;

	std::cerr << "Transpiling" << std::endl;

	CTranspiler transpiler(c_source_filename.c_str(), print_c);
	transpiler.transpile(*ast);

	if(!dont_cc) {
		std::cerr << "Calling c compiler" << std::endl;

		if(call_cc(c_source_filename.c_str(), output_filename, additional_c_sources,
				 compiler, additional_compiler_args)) {
			std::cerr << "Failed to compile c source" << std::endl;
			return 1;
		}
	}

	std::cerr << "Done" << std::endl;

	return 0;
}
