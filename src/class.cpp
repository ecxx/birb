#include "class.hpp"

#include "gc.hpp"
#include "string.hpp"

ClassObject::ClassObject(StringObject* n) : Object(OBJ_CLASS) {
	name = n;
}

void ClassObject::printDef(FILE* fd) {
	fprintf(fd, "Class <%p> [%s]", (void*)this, name->str.c_str());
}

void ClassObject::printVal(FILE* fd) {
	fprintf(fd, "<Class %s>", name->str.c_str());
}


void ClassObject::trace(GC* gc) {
	gc->mark(name);
}