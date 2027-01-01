#include "object.hpp"

#include "value.hpp"

std::set<Object*> Object::objects = std::set<Object*>();

Object::Object(ObjectType _type) {
	type = _type;

	// object factory
	tag = (&objects);
	objects.insert(this);
}

Object::~Object() {
	if (tag != nullptr) {
		tag->erase(this);
	}
}

void Object::printDef(FILE* fd = stdout) {
	fprintf(fd, "Obj <%p>", (void*)this);
};

void Object::printVal(FILE* fd = stdout) {
	printDef(fd);
}

Value Object::opPlus(Value) { return ERROR_VALUE; };
Value Object::opMinus(Value) { return ERROR_VALUE; };
Value Object::opTimes(Value) { return ERROR_VALUE; };
Value Object::opDivide(Value) { return ERROR_VALUE; };
Value Object::opEquals(Value other) { 
	if (other.type != VALUE_OBJECT) return ERROR_VALUE;
	return Value::ofBool(this == other.val._obj); 
};
Value Object::opLess(Value other) { 
	if (other.type != VALUE_OBJECT) return ERROR_VALUE;
	return Value::ofBool(this < other.val._obj); 
};
Value Object::opGreater(Value other) {
	if (other.type != VALUE_OBJECT) return ERROR_VALUE;
	return Value::ofBool(this > other.val._obj); 
};
Value Object::opRemainder(Value) { return ERROR_VALUE; };
Value Object::opBinaryAnd(Value) { return ERROR_VALUE; };
Value Object::opBinaryOr(Value) { return ERROR_VALUE; };
Value Object::opBinaryXor(Value) { return ERROR_VALUE; };
Value Object::opLShift(Value) { return ERROR_VALUE; };
Value Object::opRShift(Value) { return ERROR_VALUE; };

Value Object::opProperty(Value) { return Value::error("Invalid target of '.' operator."); };
Value Object::opPropertySet(Value,Value) { return Value::error("Invalid target of '.' operator."); };

Value Object::bindProperty(Value prop) {
	Value unbound = opProperty(prop);
	if (unbound.type == VALUE_OBJECT) return unbound.val._obj->bind(this);
	return unbound;
}


Value Object::opIndex(Value) { return Value::error("Invalid target of '[]' operator."); };
Value Object::opIndexSet(Value,Value) { return Value::error("Invalid target of '[]' operator."); };

Value Object::bind(Object*) { return Value::ofObject(this); }