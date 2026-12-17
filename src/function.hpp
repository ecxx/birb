#ifndef birb_function_h
#define birb_function_h

#include "chunk.hpp"
#include "object.hpp"
#include "string.hpp"

typedef enum {
	FNTYPE_FN,
	FNTYPE_SCRIPT,
} FunctionType;

struct FunctionObject : public Object {

	FunctionType type;
	size_t arity = 0;
	StringObject* name = nullptr;
	Chunk* chunk;

	FunctionObject(FunctionType t);
	~FunctionObject();

	void printDef() override;
	void printVal() override;

};

#endif