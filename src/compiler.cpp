#include <string>
#include <iterator>

#include "compiler.hpp"

#include "function.hpp"
#include "parser.hpp"
#include "string.hpp"

// compiler stuff
Compiler::Compiler(Parser* p, FunctionType t) {
	parser = p;
	function = new FunctionObject(t);

	locals.push_back({
		{std::string::iterator(), TOKEN_IDENTIFIER, 0, 0},
		0, true
	});

	if (function->isFunction()) {
		function->name = StringObject::intern(parser->previous.start, parser->previous.start + parser->previous.length);
	}

	if (function->isMethod()) {
		Token cls = parser->classCompiler->className;
		function->className = StringObject::intern(cls.start, cls.start + cls.length);
	}
}

Compiler::~Compiler() {
}

FunctionObject* Compiler::endCompile() {
	return function;
}

void Compiler::scopeUp() {
	scope++;
}

void Compiler::scopeDown() {
	scope--;
	while (locals.size() && locals.back().depth > scope) {
		if (locals.back().captured) parser->writeByte(OP_CLOSE_UPVALUE);
		else parser->writeByte(OP_POP);
		locals.pop_back();
	}
}

void Compiler::loopUp() {
	loopScope++;
	scopeUp();
}

void Compiler::loopDown() {
	loopScope--;
	scopeDown();
}

void Compiler::addLocal(Token t, bool constant) {
	for (std::vector<Local>::reverse_iterator it = locals.rbegin(); it != locals.rend(); it++) {
		if (it->depth != LOCAL_UNINT && it->depth < scope) break;
		if (parser->previous.equal(it->name)) {
			parser->error("Variable defined twice in this scope");
		}
	}

	if (locals.size() > BIRB_VAR_OP_MAX) {
		parser->error("Too many local variables.");
	} else {
		locals.push_back({t, LOCAL_UNINT, constant});
	}
}

size_t Compiler::findLocal(Token tok) {
	if (tok.type == TOKEN_THIS) {
		if (function->isMethod()) return 0;
		return SZ_NOTFOUND;
	}
	for (std::vector<Local>::reverse_iterator it = locals.rbegin(); it != locals.rend(); it++) {
		if (tok.type == TOKEN_SUPER) {
			if (it->name.type == TOKEN_SUPER) {
				if (it->depth == LOCAL_UNINT) {
					parser->error("Access of variable during initialisation.");
				}
				return std::distance(it, locals.rend()) - 1;
			}
		} else if (tok.equal(it->name)) {
			if (it->depth == LOCAL_UNINT) {
    			parser->error("Access of variable during initialisation.");
    		}
			return std::distance(it, locals.rend()) - 1;
		}
	}
	return SZ_NOTFOUND;
}

bool Compiler::localIsConstant(size_t local) {
	return locals[local].constant;
}

size_t Compiler::addUpvalue(size_t index, bool local, bool constant) {

	for (size_t i = 0; i < upvalues.size(); i++) {
		Upvalue u = upvalues[i];
		if (u.index == index && u.local == local) return i;
	}

	if (function->upvalueCount > BIRB_VAR_OP_MAX) {
		parser->error("Too many closure variables in function.");
		return 0;
	}

	upvalues.push_back({index, local, constant});
	function->upvalueCount = upvalues.size();
	return upvalues.size()-1;

}

bool Compiler::upvalueIsConstant(size_t local) {
	return upvalues[local].constant;
}

size_t Compiler::addConstant(Value value) {
	if (value_table.find(value) == value_table.end()) {
		size_t val = function->chunk.addConstant(value);
		if (val > BIRB_VAR_OP_MAX) {
			parser->error("Too many chunk constants.");
			return 0;
		}
		value_table[value] = val;
	}
	return value_table[value];
}

void Compiler::initialised() {
	if (scope == 0) return;
	locals[locals.size()-1].depth = scope;
}