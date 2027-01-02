#include "array.hpp"

#include "class.hpp"
#include "gc.hpp"
#include "string.hpp"
#include "value.hpp"

ArrayObject::ArrayObject(ClassObject* cls) : ArrayObject(cls, 0) { }

ArrayObject::ArrayObject(ClassObject* cls, size_t size) : Object(OBJ_ARRAY) {
	this->cls = cls;
	array.reserve(std::max((size_t)8, size));
	array.resize(size);
	if (!cls->sealed) fields = new std::unordered_map<StringObject*, Value>();
}

ArrayObject::~ArrayObject() {
	if (fields != nullptr) delete fields;
}

void ArrayObject::printDef(FILE* fd) {
	fprintf(fd, "<Array %p>", (void*)this);
}

void ArrayObject::printVal(FILE* fd) {
	fprintf(fd, "[");
	if (array.size() > 0) {
		array[0].printVal(fd);
		for (size_t i = 1; i < array.size(); i++) {
			fprintf(fd, ","); array[i].printVal(fd);
		}
	} 
	fprintf(fd, "]");
}

void ArrayObject::trace(GC* gc) {
	gc->mark(cls);
	for (Value val : array) gc->mark(val);

	if (fields != nullptr) {
		for (auto &[name, val] : *fields) {
			gc->mark(name);
			gc->mark(val);
		}
	}
}

Value ArrayObject::opIndex(Value key) {
	if (!key.isIntegral()) return Value::error("Array indices must be integers.");
	long long index = key.integerValue();
	if (index < 0) index += array.size();
	if (index < 0 || index >= (long long)array.size()) return Value::error("Array index out of bounds.");
	return array[index];
}

Value ArrayObject::opIndexSet(Value key, Value val) {
	if (!key.isIntegral()) return Value::error("Array indices must be integers.");
	long long index = key.integerValue();
	if (index < 0) index += array.size();
	if (index < 0LL || index >= (long long)array.size()) return Value::error("Array index out of bounds.");
	return array[index] = val;
}

Value ArrayObject::opProperty(Value prop) {
	Object* o = prop.val._obj;
	StringObject* property = (StringObject*) o;

	if (fields != nullptr) {
		auto field = fields->find(property);
		if (field != fields->end()) {
			return field->second;
		}
	}

	auto met = cls->methods.find(property);
	if (met != cls->methods.end()) return met->second;

	return Value::error("Undefined method %s of array.");
}

Value ArrayObject::opPropertySet(Value prop, Value val) {
	if (cls->sealed) return Value::error("Invalid target of '.' operator.");

	Object* o = prop.val._obj;
	StringObject* property = (StringObject*) o;

	(*fields)[property] = val;
	return val;
}

Value ArrayObject::bindProperty(Value prop) {

	Object* o = prop.val._obj;
	StringObject* property = (StringObject*) o;

	if (fields != nullptr) {
		auto field = fields->find(property);
		if (field != fields->end()) {
			return field->second;
		}
	}

	auto met = cls->methods.find(property);
	if (met != cls->methods.end()) {
		Value unbound = met->second;
		if (unbound.type == VALUE_OBJECT) return unbound.val._obj->bind(this);
		return unbound;
	}

	return Value::error("Undefined property %s.");
}