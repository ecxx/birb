#ifndef jax_object_h
#define jax_object_h

#include "common.hpp"

typedef enum {
	OBJ_ERROR,
	OBJ_STRING,
} ObjectType;

struct Object {
	ObjectType type;
	std::set<Object*>* tag = nullptr;

	static std::set<Object*> newObjects;

	Object(ObjectType _type);
	virtual ~Object();

	void retag(std::set<Object*>* new_tag);

	virtual void printDef();
	virtual void printVal();

	virtual Object* operator+(Object* other);
	virtual Object* operator-(Object* other);
	virtual Object* operator*(Object* other);
	virtual Object* operator/(Object* other);
	virtual bool operator==(Object* other);
	virtual bool operator>(Object* other);
	virtual bool operator<(Object* other);

};

#endif