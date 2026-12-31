#ifndef birb_class_h
#define birb_class_h

#include <unordered_map>

#include "object.hpp"

struct ClosureObject;
struct StringObject;
struct Value;

struct ClassObject : public Object {
	StringObject* name;
	std::unordered_map<StringObject*, Value> methods {};
	ClosureObject* init = nullptr;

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

	void trace(GC* gc) override;

};

struct BoundMethodObject : public Object {
	InstanceObject* inst;
	ClosureObject* method;

	BoundMethodObject(InstanceObject* inst, ClosureObject* cl);

	void printDef(FILE* fd) override;
	void printVal(FILE* fd) override;

	void trace(GC* gc) override;

};

#endif