#ifndef birb_native_h
#define birb_native_h

#include <string>

#include "object.hpp"
#include "value.hpp"

struct BirbVM;
struct StringObject;

struct NativeFrame {

	BirbVM* vm;
	int argc;
	size_t base;
	Value result = VALUE_NIL;

	NativeFrame(BirbVM* vm, int argc, size_t base);

	Value getThis();
	Value getArg(int argn);

};

typedef int (*BirbNativeFn)(NativeFrame& args, void* userdata);

struct NativeObject : public Object {

	BirbNativeFn function;
	int arity = -1;
	std::string name = "";
	void* userdata = nullptr;

	NativeObject(BirbNativeFn fn, int a, std::string n);

	void printDef(FILE* fd) override;
	void printVal(FILE* fd) override;
	
	void trace(GC*) override {}

	Value bind(Object* receiver) override;

	StringObject* internedName();

};

void populateDefaultNatives(BirbVM* vm);

#endif