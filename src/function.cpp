#include "function.hpp"
#include "chunk.hpp"
#include "string.hpp"
#include "gc.hpp"

FunctionObject::FunctionObject(FunctionType t) : Object(OBJ_FUNCTION) {
	type = t;
	chunk = new Chunk();
}

FunctionObject::~FunctionObject() {
	delete chunk;
}

void FunctionObject::printDef(FILE* fd) {
	if (type == FNTYPE_SCRIPT) {
		fprintf(fd, "Script <%p>", this);
	} else if (name == nullptr) {
		fprintf(fd, "Obj Anonymous Fn <%p>", this);
	} else {
		fprintf(fd, "Obj Fn <%p> [%s]", this, name->str->c_str());
	}
}

void FunctionObject::printVal(FILE* fd) {
	if (type == FNTYPE_SCRIPT) {
		fprintf(fd, "<Script %p>", this);
	} else if (name == nullptr) {
		fprintf(fd, "<Anonymous Fn %p>", this);
	} else {
		fprintf(fd, "<Fn %s>", name->str->c_str());
	}
}

void FunctionObject::trace(GC* gc) {
	gc->mark(name);
	for (Value va : *chunk->values) gc->mark(va);
}