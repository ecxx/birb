#ifndef birb_vm_h
#define birb_vm_h

#include "chunk.hpp"
#include "compiler.hpp"
#include "object.hpp"
#include "function.hpp"

#define BIRB_VM_FRAME_INI 1024
#define BIRB_VM_FRAME_MAX 2048

typedef enum {
	INTERPRET_OK,
	INTERPRET_COMPILE_ERROR,
	INTERPRET_RUNTIME_ERROR
} InterpretResult;

struct Frame {

	FunctionObject* function;
	std::vector<InstCode>::iterator ip;
	size_t slots;

};

struct VM {

	std::vector<Frame> frames;

	Parser* parser;
	std::unordered_map<StringObject*, Value>* globals;

	/*
	Chunk* chunk;
	std::vector<InstCode>::iterator ip;*/
	
	std::vector<Value>* stack;
	std::set<Object*>* objects;

	VM();
	~VM();

	InstCode nextByte();
	Value readConstant();
	size_t readLong();
	Value readConstantLong();

	void ipInc(size_t count);
	void ipDec(size_t count);

	InterpretResult interpret(std::string source);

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

	InterpretResult call(FunctionObject* f, int argc);
	InterpretResult callVal(Value v, int argc);

	InterpretResult tail(FunctionObject* f, int argc);
	InterpretResult tailVal(Value v, int argc);

	void runtimeError(const char* format, ...);

};

#endif