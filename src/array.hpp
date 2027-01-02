#ifndef birb_array_h
#define birb_array_h

#include <climits>
#include <vector>

#include "common.hpp"
#include "native.hpp"
#include "object.hpp"

#define BIRB_ARRAY_MAX_SZ LLONG_MAX

struct StringObject;
struct Value;

struct ArrayObject : public Object {

	std::vector<Value> array;
	std::unordered_map<StringObject*, Value> methods;

	ArrayObject();

	void printDef(FILE* fd) override;
	void printVal(FILE* fd) override;

	void trace(GC* gc) override;

	Value opIndex(Value key) override;
	Value opIndexSet(Value key, Value val) override;

	Value opProperty(Value property) override;

};

#endif