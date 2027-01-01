#ifndef birb_nativeclass_h
#define birb_nativeclass_h

#include "object.hpp"

struct ClassObject;
struct InstanceObject;
struct NativeObject;

struct BoundNativeObject : public Object {
	Object* target;
	NativeObject* method;

	BoundNativeObject(Object* target, NativeObject* method);

	void printDef(FILE* fd) override;
	void printVal(FILE* fd) override;

	void trace(GC* gc) override;

};

#endif