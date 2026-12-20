#include "object.hpp"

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

Object* Object::opPlus(Object* other) { return new Object(OBJ_ERROR); };
Object* Object::opMinus(Object* other) { return new Object(OBJ_ERROR); };
Object* Object::opTimes(Object* other) { return new Object(OBJ_ERROR); };
Object* Object::opDivide(Object* other) { return new Object(OBJ_ERROR); };
bool Object::opEquals(Object* other) { return this == other; };
bool Object::opLess(Object* other) { return this < other; };
bool Object::opGreater(Object* other) { return this > other; };