#ifndef birb_function_h
#define birb_function_h

#include "common.hpp"
#include "chunk.hpp"
#include "object.hpp"

struct StringObject;

struct FunctionObject : public Object {

	FunctionType type;
	int arity = 0;
	size_t upvalueCount = 0;
	StringObject* className = nullptr;
	StringObject* name = nullptr;
	Chunk chunk {};

	FunctionObject(FunctionType t);
	~FunctionObject();

	bool isFunction();
	bool isMethod();

	void printDef(FILE* fd) override;
	void printVal(FILE* fd) override;

	void trace(GC* gc) override;

};

#endif