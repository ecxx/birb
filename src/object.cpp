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

void Object::printDef() {
	printf("Obj <%p>", this);
};

void Object::printVal() {
	printDef();
}

Object* Object::operator+(Object* other) { return new Object(OBJ_ERROR); };
Object* Object::operator-(Object* other) { return new Object(OBJ_ERROR); };
Object* Object::operator*(Object* other) { return new Object(OBJ_ERROR); };
Object* Object::operator/(Object* other) { return new Object(OBJ_ERROR); };
bool Object::operator==(Object* other) { return this == other; };
bool Object::operator<(Object* other) { return this < other; };
bool Object::operator>(Object* other) { return this > other; };