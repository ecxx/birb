#include "class.hpp"

#include "closure.hpp"
#include "gc.hpp"
#include "string.hpp"
#include "value.hpp"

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
	if (init) gc->mark(init);
	for (auto &[name, val] : methods) {
		gc->mark(name);
		gc->mark(val);
	}
}


InstanceObject::InstanceObject(ClassObject* c) : Object(OBJ_INSTANCE) {
	cls = c;
}

void InstanceObject::printDef(FILE* fd) {
	fprintf(fd, "Instance <%p> [of %s]", (void*)this, cls->name->str.c_str());
}

void InstanceObject::printVal(FILE* fd) {
	fprintf(fd, "<%s Object>", cls->name->str.c_str());
}

void InstanceObject::trace(GC* gc) {
	gc->mark(cls);
	for (auto &[name, val] : fields) {
		gc->mark(name);
		gc->mark(val);
	}
}


BoundMethodObject::BoundMethodObject(
	InstanceObject* in, 
	ClosureObject* cl) : 
	Object(OBJ_BOUND_METHOD) {
	inst = in;
	method = cl;
}

void BoundMethodObject::printDef(FILE* fd) {
	method->printDef(fd);
}

void BoundMethodObject::printVal(FILE* fd) {
	method->printVal(fd);
}

void BoundMethodObject::trace(GC* gc) {
	gc->mark(inst);
	gc->mark(method);
}