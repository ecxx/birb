#ifndef jax_vm_h
#define jax_vm_h

#include "chunk.hpp"
#include "compiler.hpp"
#include "object.hpp"

typedef enum {
	INTERPRET_OK,
	INTERPRET_COMPILE_ERROR,
	INTERPRET_RUNTIME_ERROR
} InterpretResult;

struct VM {

	Chunk* chunk;
	Parser* parser;
	std::unordered_map<StringObject*, Value>* globals;
	std::vector<InstCode>::iterator ip;

	std::vector<Value>* stack;
	std::set<Object*>* objects;

	VM();
	~VM();

	InstCode nextByte();
	Value readConstant();
	size_t readLong();
	Value readConstantLong();

	InterpretResult interpret(std::string source);

	void loadChunk(Chunk* newchunk);
	InterpretResult interpret();

	void stackPush(Value v);
	Value stackPop();
	Value stackTop();
	bool stackEmpty();

	void defineGlobal(Value glob);
	InterpretResult readGlobal(Value glob);
	InterpretResult setGlobal(Value glob);
	void readLocal(size_t loc);
	void setLocal(size_t loc);

	void addObject(Object* o);

	void runtimeError(const char* format, ...);

};

#endif