#ifndef birb_object_h
#define birb_object_h

#include <set>

#include "common.hpp"

struct Value;
struct GC;

typedef enum {
	OBJ_STRING,
	OBJ_FUNCTION,
	OBJ_NATIVE,
	OBJ_CLOSURE,
	OBJ_UPVALUE,
	OBJ_CLASS,
	OBJ_INSTANCE,
	OBJ_BOUND_METHOD,
	OBJ_BOUND_NATIVE,
	OBJ_ARRAY,
} ObjectType;

struct Object {
	ObjectType type;
	uint8_t gcMark = 0;
	std::set<Object*>* tag = nullptr;

	static std::set<Object*> objects;

	Object(ObjectType _type);
	virtual ~Object();

	Object (const Object&) = delete;
	Object& operator= (const Object&) = delete;

	virtual void printDef(FILE* fd);
	virtual void printVal(FILE* fd);

	virtual Value opPlus(Value other);
	virtual Value opMinus(Value other);
	virtual Value opTimes(Value other);
	virtual Value opDivide(Value other);
	virtual Value opEquals(Value other);
	virtual Value opGreater(Value other);
	virtual Value opLess(Value other);
	virtual Value opRemainder(Value other);
	virtual Value opBinaryAnd(Value other);
	virtual Value opBinaryOr(Value other);
	virtual Value opBinaryXor(Value other);
	virtual Value opLShift(Value other);
	virtual Value opRShift(Value other);

	virtual void trace(GC* gc) = 0;

	virtual Value opProperty(Value property);
	virtual Value opPropertySet(Value property, Value val);
	virtual Value bindProperty(Value property);
	virtual Value opIndex(Value key);
	virtual Value opIndexSet(Value key, Value val);

	virtual Value bind(Object* receiver);

};

#endif