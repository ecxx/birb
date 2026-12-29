#include "function.hpp"

#include "chunk.hpp"
#include "string.hpp"
#include "gc.hpp"

FunctionObject::FunctionObject(FunctionType t) : Object(OBJ_FUNCTION) {
	type = t;
}

FunctionObject::~FunctionObject() {
}

bool FunctionObject::isFunction() {
	return type == FNTYPE_FN || type == FNTYPE_INIT || type == FNTYPE_METHOD;
}

bool FunctionObject::isMethod() {
	return type == FNTYPE_INIT || type == FNTYPE_METHOD;
}

void FunctionObject::printDef(FILE* fd) {
	if (type == FNTYPE_SCRIPT) {
		fprintf(fd, "Script <%p>", (void*)this);
	} else if (name == nullptr) {
		fprintf(fd, "Obj Anonymous Fn <%p>", (void*)this);
	} else if (className == nullptr) {
		fprintf(fd, "Obj Fn <%p> [%s]", (void*)this, name->str.c_str());
	} else {
		fprintf(fd, "Obj Method <%p> [%s.%s]", (void*)this, className->str.c_str(), name->str.c_str());
	}
}

void FunctionObject::printVal(FILE* fd) {
	if (type == FNTYPE_SCRIPT) {
		fprintf(fd, "<Script %p>", (void*)this);
	} else if (name == nullptr) {
		fprintf(fd, "<Anonymous Fn %p>", (void*)this);
	} else if (className == nullptr) {
		fprintf(fd, "<Fn %s>", name->str.c_str());
	} else {
		fprintf(fd, "<Method %s.%s>", className->str.c_str(), name->str.c_str());
	}
}

void FunctionObject::trace(GC* gc) {
	gc->mark(className);
	gc->mark(name);
	for (Value va : chunk.values) gc->mark(va);
}