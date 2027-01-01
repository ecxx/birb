#include "closure.hpp"

#include "class.hpp"
#include "function.hpp"
#include "gc.hpp"

UpvalueObject::UpvalueObject(size_t slot) : Object(OBJ_UPVALUE) {
	stackSlot = slot;
}

void UpvalueObject::close(Value v) {
	internal = v;
	value = &internal;
}

void UpvalueObject::trace(GC* gc) {
	gc->mark(internal);
}

ClosureObject::ClosureObject(FunctionObject* fn) : Object(OBJ_CLOSURE) {
	function = fn;
	upvalues.assign(fn->upvalueCount, nullptr);
}

void ClosureObject::printDef(FILE* fd) {
	function->printDef(fd);
}

void ClosureObject::printVal(FILE* fd) {
	function->printVal(fd);
}

void ClosureObject::trace(GC* gc) {
	gc->mark(function);
	for (UpvalueObject* uv : upvalues) gc->mark(uv);
}

Value ClosureObject::bind(Object* receiver) {
	return Value::ofObject(new BoundMethodObject(receiver, this));
}