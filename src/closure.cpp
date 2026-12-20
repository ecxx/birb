#include "closure.hpp"

UpvalueObject::UpvalueObject(size_t slot) : Object(OBJ_UPVALUE) {
	stackSlot = slot;
}

UpvalueObject::~UpvalueObject() {
	if (value != nullptr) delete value;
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