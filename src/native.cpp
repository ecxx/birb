#include <ctime>

#include "native.hpp"

#include "gc.hpp"
#include "nativeclass.hpp"
#include "vm.hpp"

NativeObject::NativeObject(BirbNativeFn fn, int a, std::string n) : Object(OBJ_NATIVE) {
	function = fn;
	arity = a;
	name = n;
}

void NativeObject::printDef(FILE* fd) {
	fprintf(fd, "Native Fn <%p>", (void*)this);
}

void NativeObject::printVal(FILE* fd) {
	fprintf(fd, "Native Fn <%p>", (void*)this);
}

Value NativeObject::bind(Object* receiver) {
	return Value::ofObject(new BoundNativeObject(receiver, this));
}


bool birbNClock(BirbVM* vm, int, void*) {
	vm->stackPush(Value::ofFloat(((double)clock()) / CLOCKS_PER_SEC));
	return true;
}

void populateDefaultNatives(BirbVM* vm) {
	vm->registerNative(new NativeObject(birbNClock, 0, "clock"));
}