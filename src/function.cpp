#include "function.hpp"

FunctionObject::FunctionObject(FunctionType t) : Object(OBJ_FUNCTION) {
	type = t;
	chunk = new Chunk();
}

FunctionObject::~FunctionObject() {
	delete chunk;
}

void FunctionObject::printDef() {
	if (type == FNTYPE_SCRIPT) {
		printf("Script <%p>", this);
	} else if (name == nullptr) {
		printf("Obj Anonymous Fn <%p>", this);
	} else {
		printf("Obj Fn <%p> [%s]", this, name->str->c_str());
	}
}

void FunctionObject::printVal() {
	if (type == FNTYPE_SCRIPT) {
		printf("<Script %p>", this);
	} else if (name == nullptr) {
		printf("<Anonymous Fn %p>", this);
	} else {
		printf("<Fn %s>", name->str->c_str());
	}
}