#include "native.hpp"

#include "gc.hpp"
#include "nativeclass.hpp"
#include "string.hpp"
#include "vm.hpp"

NativeFrame::NativeFrame(BirbVM* v, int c, size_t b) {
	vm = v;
	argc = c;
	base = b;
}

Value NativeFrame::getThis() {
	return vm->stack[base];
}

Value NativeFrame::getArg(int argn) {
	if (argn < 0 || argn >= argc) return VALUE_NIL;
	return vm->stack[base+argn+1];
}

NativeObject::NativeObject(BirbNativeFn fn, int a, std::string n) : Object(OBJ_NATIVE) {
	function = fn;
	arity = a;
	name = n;
}

void NativeObject::printDef(FILE* fd) {
	fprintf(fd, "Native Fn <%p> [%s]", (void*)this, name.c_str());
}

void NativeObject::printVal(FILE* fd) {
	fprintf(fd, "<Fn %s>", name.c_str());
}

Value NativeObject::bind(Object* receiver) {
	return Value::ofObject(new BoundNativeObject(receiver, this));
}

StringObject* NativeObject::internedName() {
	return StringObject::intern(name.begin(), name.end());
}