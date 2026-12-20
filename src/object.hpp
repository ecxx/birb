#ifndef birb_object_h
#define birb_object_h

#include "common.hpp"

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

	virtual Object* opPlus(Object* other);
	virtual Object* opMinus(Object* other);
	virtual Object* opTimes(Object* other);
	virtual Object* opDivide(Object* other);
	virtual bool opEquals(Object* other);
	virtual bool opGreater(Object* other);
	virtual bool opLess(Object* other);

};

#endif