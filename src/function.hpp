#ifndef birb_function_h
#define birb_function_h

#include "chunk.hpp"
#include "object.hpp"

struct StringObject;

typedef enum {
	FNTYPE_FN,
	FNTYPE_SCRIPT,
} FunctionType;

struct FunctionObject : public Object {

	FunctionType type;
	int arity = 0;
	size_t upvalueCount = 0;
	StringObject* name = nullptr;
	Chunk chunk {};

	FunctionObject(FunctionType t);
	~FunctionObject();

	void printDef(FILE* fd) override;
	void printVal(FILE* fd) override;

	void trace(GC* gc) override;

};

#endif