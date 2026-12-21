#ifndef birb_object_h
#define birb_object_h

#include "common.hpp"

struct Value;

typedef enum {
	OBJ_ERROR,
	OBJ_STRING,
	OBJ_FUNCTION,
	OBJ_NATIVE,
	OBJ_CLOSURE,
	OBJ_UPVALUE,
} ObjectType;

struct Object {
	ObjectType type;
	std::set<Object*>* tag = nullptr;

	static std::set<Object*> newObjects;

	Object(ObjectType _type);
	virtual ~Object();

	void retag(std::set<Object*>* new_tag);

	virtual void printDef(FILE* fd);
	virtual void printVal(FILE* fd);

	virtual Value opPlus(Value other);
	virtual Value opMinus(Value other);
	virtual Value opTimes(Value other);
	virtual Value opDivide(Value other);
	virtual Value opEquals(Value other);
	virtual Value opGreater(Value other);
	virtual Value opLess(Value other);

};

#endif