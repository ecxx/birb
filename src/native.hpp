#ifndef birb_native_h
#define birb_native_h

#include "object.hpp"
#include "string.hpp"

struct BirbVM;

typedef bool (*BirbNativeFn)(BirbVM* vm, int argc, void* userdata);

struct NativeObject : public Object {

	BirbNativeFn function;
	int arity = -1;
	std::string name = "";
	void* userdata = nullptr;

	NativeObject(BirbNativeFn fn);
	NativeObject(BirbNativeFn fn, int a);
	NativeObject(BirbNativeFn fn, int a, std::string n);
	~NativeObject();

	void printDef(FILE* fd) override;
	void printVal(FILE* fd) override;

	void trace(GC* gc) override {}

};

void populateDefaultNatives(BirbVM* vm);

#endif