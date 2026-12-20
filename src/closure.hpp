#ifndef birb_closure_h
#define birb_closure_h

#include "object.hpp"
#include "function.hpp"

struct UpvalueObject : public Object {
	size_t stackSlot = 0;
	Value* value = nullptr;

	UpvalueObject(size_t stackSlot);
	~UpvalueObject();
};

struct ClosureObject : public Object {
	FunctionObject* function;
	std::vector<UpvalueObject*> upvalues;

	ClosureObject(FunctionObject* fn);

	void printDef(FILE* fd) override;
	void printVal(FILE* fd) override;

};

#endif