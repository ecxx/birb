#include "object.hpp"
#include "value.hpp"

std::set<Object*> Object::newObjects = std::set<Object*>();

Object::Object(ObjectType _type) {
	type = _type;

	// object factory
	tag = (&newObjects);
	newObjects.insert(this);
}

Object::~Object() {
	if (tag != nullptr) {
		tag->erase(this);
	}
}

void Object::retag(std::set<Object*>* new_tag) {
	if (tag != nullptr) tag->erase(this);
	new_tag->insert(this);
	tag = new_tag;
}

void Object::printDef(FILE* fd = stdout) {
	fprintf(fd, "Obj <%p>", this);
};

void Object::printVal(FILE* fd = stdout) {
	printDef(fd);
}

Value Object::opPlus(Value other) { return ERROR_VALUE; };
Value Object::opMinus(Value other) { return ERROR_VALUE; };
Value Object::opTimes(Value other) { return ERROR_VALUE; };
Value Object::opDivide(Value other) { return ERROR_VALUE; };
Value Object::opEquals(Value other) { 
	if (other.type != VALUE_OBJECT) return ERROR_VALUE;
	return this == other.val._obj; 
};
Value Object::opLess(Value other) { 
	if (other.type != VALUE_OBJECT) return ERROR_VALUE;
	return this < other.val._obj; 
};
Value Object::opGreater(Value other) {
	if (other.type != VALUE_OBJECT) return ERROR_VALUE;
	return this > other.val._obj; 
};