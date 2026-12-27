#include <ctime>

#include "native.hpp"

#include "vm.hpp"

NativeObject::NativeObject(BirbNativeFn fn, int a, std::string n) : Object(OBJ_NATIVE) {
	function = fn;
	arity = a;
	name = n;
}

NativeObject::~NativeObject() {
	
};

void NativeObject::printDef(FILE* fd) {
	fprintf(fd, "Native Fn <%p>", this);
}

void NativeObject::printVal(FILE* fd) {
	fprintf(fd, "Native Fn <%p>", this);
}

bool birbNClock(BirbVM* vm, int argc, void* userdata) {
	vm->stackPush(Value(((double)clock()) / CLOCKS_PER_SEC));
	return true;
}

void populateDefaultNatives(BirbVM* vm) {
	vm->registerNative(new NativeObject(birbNClock, 0, "clock"));
}