#ifndef birb_class_h
#define birb_class_h

#include <string>
#include <unordered_map>

#include "object.hpp"
#include "value.hpp"

struct ClassObject;
struct ClosureObject;
struct StringObject;

typedef Object* (*BirbAllocFn)(ClassObject* cls);

struct ClassObject : public Object {
	StringObject* name;
	std::unordered_map<StringObject*, Value> methods {};
	Value init = VALUE_NIL;
	BirbAllocFn allocator = nullptr;
	bool sealed = false;

	ClassObject(std::string name);
	ClassObject(StringObject* name);

	void printDef(FILE* fd) override;
	void printVal(FILE* fd) override;

	void trace(GC* gc) override;

};

struct InstanceObject : public Object {
	ClassObject* cls;
	std::unordered_map<StringObject*, Value> fields {};

	InstanceObject(ClassObject* cls);

	void printDef(FILE* fd) override;
	void printVal(FILE* fd) override;

	Value opProperty(Value property) override;
	Value opPropertySet(Value property, Value val) override;
	Value bindProperty(Value property) override;

	void trace(GC* gc) override;

};

struct BoundMethodObject : public Object {
	Object* target;
	ClosureObject* method;

	BoundMethodObject(Object* target, ClosureObject* cl);

	void printDef(FILE* fd) override;
	void printVal(FILE* fd) override;

	void trace(GC* gc) override;

};

#endif