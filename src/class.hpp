#ifndef birb_class_h
#define birb_class_h

#include "object.hpp"
#include "string.hpp"

struct ClassObject : public Object {
	StringObject* name;

	ClassObject(StringObject* name);

	void printDef(FILE* fd) override;
	void printVal(FILE* fd) override;

	void trace(GC* gc) override;

};

#endif