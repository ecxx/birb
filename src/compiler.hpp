#ifndef birb_compiler_h
#define birb_compiler_h

#include <vector>
#include <unordered_map>

#include "common.hpp"
#include "token.hpp"
#include "value.hpp"

struct FunctionObject;
struct Parser;

struct Local {
	Token name;
	int depth;
	bool constant;
	bool captured = false;
};

struct Upvalue {
	size_t index;
	bool local;
	bool constant;
};

struct Compiler {
	std::vector<Local> locals = std::vector<Local>();
	std::vector<Upvalue> upvalues = std::vector<Upvalue>();
	std::unordered_map<Value, size_t> value_table;
	int scope = 0;
	Parser* parser;

	int loopScope = 0;
	size_t activeLoopStart;
	size_t activeLoopExit;

	size_t lastCall = -1;
	size_t lastCallEnd = -1;

	FunctionObject* function = nullptr;

	Compiler(Parser* p, FunctionType t);
	~Compiler();

	FunctionObject* endCompile();

	void scopeUp();
	void scopeDown();

	void loopUp();
	void loopDown();

	void addLocal(Token t, bool constant);
	size_t findLocal(Token t);
	bool localIsConstant(size_t local);

	size_t addUpvalue(size_t index, bool islocal, bool constant);
	bool upvalueIsConstant(size_t upv);
	
	size_t addConstant(Value value);

	void initialised();
};

struct ClassCompiler {
	Parser* parser;
	Token className;
	bool hasSuper;
};

#endif