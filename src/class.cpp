#include "class.hpp"

#include "closure.hpp"
#include "gc.hpp"
#include "native.hpp"
#include "string.hpp"

ClassObject::ClassObject(std::string n) : Object(OBJ_CLASS) {
	name = StringObject::intern(n.begin(), n.end());
}

ClassObject::ClassObject(StringObject* n) : Object(OBJ_CLASS) {
	name = n;
}

void ClassObject::printDef(FILE* fd) {
	fprintf(fd, "Class <%p> [%s]", (void*)this, name->toString());
}

void ClassObject::printVal(FILE* fd) {
	fprintf(fd, "<Class %s>", name->toString());
}

void ClassObject::trace(GC* gc) {
	gc->mark(name);
	gc->mark(init);
	for (auto &[name, val] : methods) {
		gc->mark(name);
		gc->mark(val);
	}
}


InstanceObject::InstanceObject(ClassObject* c) : Object(OBJ_INSTANCE) {
	cls = c;
}

void InstanceObject::printDef(FILE* fd) {
	fprintf(fd, "Instance <%p> [of %s]", (void*)this, cls->name->toString());
}

void InstanceObject::printVal(FILE* fd) {
	fprintf(fd, "<%s Object>", cls->name->toString());
}

Value InstanceObject::opProperty(Value prop) {
	Object* o = prop.val._obj;
	StringObject* property = (StringObject*) o;

	auto field = fields.find(property);
	if (field != fields.end()) {
		return field->second;
	}

	auto met = cls->methods.find(property);
	if (met != cls->methods.end()) return met->second;

	return Value::error("Undefined property %s.");
}

Value InstanceObject::opPropertySet(Value prop, Value val) {
	Object* o = prop.val._obj;
	StringObject* property = (StringObject*) o;

	fields[property] = val;
	return val;
}

Value InstanceObject::bindProperty(Value prop) {

	Object* o = prop.val._obj;
	StringObject* property = (StringObject*) o;

	auto field = fields.find(property);
	if (field != fields.end()) {
		return field->second;
	}

	auto met = cls->methods.find(property);
	if (met != cls->methods.end()) {
		Value unbound = met->second;
		if (unbound.type == VALUE_OBJECT) return unbound.val._obj->bind(this);
		return unbound;
	}

	return Value::error("Undefined property %s.");
}

void InstanceObject::trace(GC* gc) {
	gc->mark(cls);
	for (auto &[name, val] : fields) {
		gc->mark(name);
		gc->mark(val);
	}
}


BoundMethodObject::BoundMethodObject(
	Object* in, 
	ClosureObject* cl) : 
	Object(OBJ_BOUND_METHOD) {
	target = in;
	method = cl;
}

void BoundMethodObject::printDef(FILE* fd) {
	method->printDef(fd);
}

void BoundMethodObject::printVal(FILE* fd) {
	method->printVal(fd);
}

void BoundMethodObject::trace(GC* gc) {
	gc->mark(target);
	gc->mark(method);
}