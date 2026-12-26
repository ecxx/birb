#ifndef birb_native_h
#define birb_native_h

#include <string>

#include "object.hpp"

struct BirbVM;

typedef bool (*BirbNativeFn)(BirbVM* vm, int argc, void* userdata);

struct NativeObject : public Object {

	BirbNativeFn function;
	int arity = -1;
	std::string name = "";
	void* userdata = nullptr;

	NativeObject(BirbNativeFn fn, int a, std::string n);
	~NativeObject();

	void printDef(FILE* fd) override;
	void printVal(FILE* fd) override;

	void trace(GC* gc) override {}

};

void populateDefaultNatives(BirbVM* vm);

#endif