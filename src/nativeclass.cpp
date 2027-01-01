#include "nativeclass.hpp"

#include "gc.hpp"
#include "native.hpp"

BoundNativeObject::BoundNativeObject(Object* ob, NativeObject* met) : Object(OBJ_BOUND_NATIVE) {
	target = ob;
	method = met;
}

void BoundNativeObject::printDef(FILE* fd) {
	method->printDef(fd);
}

void BoundNativeObject::printVal(FILE* fd) {
	method->printVal(fd);
}

void BoundNativeObject::trace(GC* gc) {
	gc->mark(target);
	gc->mark(method);
}