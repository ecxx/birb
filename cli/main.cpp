#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

#include "chunk.hpp"
#include "vm.hpp"
#include "debug.hpp"
#include "object.hpp"

BirbVM *vm;

void repl() {

	std::string input;
	while (true) {
		printf(":> ");
		std::getline(std::cin, input);
		if (!input.size()) {
			printf("\n");
			break;
		}
		vm->interpret(input);
	}
		
}

void runFile(const char* path) {

	std::ifstream file(path);

	if (file.fail()) {
		fprintf(stderr, "Err: Could not open file %s", path);
		exit(74);
	}

	std::stringstream buffer;
	buffer << file.rdbuf();

	InterpretResult result = vm->interpret(buffer.str());

	if (result == INTERPRET_COMPILE_ERROR) exit(65);
	if (result == INTERPRET_RUNTIME_ERROR) exit(70);

}

int main(int argc, const char* argv[]) {

	vm = new BirbVM();

	if (argc == 1) {
		repl();
	} else if (argc == 2) {
		runFile(argv[1]);
	} else {
		fprintf(stderr, "Usage: birb [path]");
		exit(64);
	}

	delete vm;
	while (!Object::objects.empty()) {
		delete (*Object::objects.begin());
	}

	return 0;

}