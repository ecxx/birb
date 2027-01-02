#include "array.hpp"

#include "gc.hpp"
#include "string.hpp"
#include "value.hpp"

namespace birbArray {

	int append(NativeFrame& frame, void*) {
		Value receiver = frame.getThis();
		if (receiver.type != VALUE_OBJECT || receiver.val._obj->type != OBJ_ARRAY) return 1;
		ArrayObject* arr = (ArrayObject*) receiver.val._obj;
		if (arr->array.size() + (size_t)frame.argc > BIRB_ARRAY_MAX_SZ) {
			frame.result = Value::error("Exceeded maximum size of array.");
			return 1;
		}
		for (int i = 0; i < frame.argc; i++) {
			arr->array.push_back(frame.getArg(i));
		}
		return 0;
	}

	int pop(NativeFrame& frame, void*) {
		Value receiver = frame.getThis();
		if (receiver.type != VALUE_OBJECT || receiver.val._obj->type != OBJ_ARRAY) return 1;
		ArrayObject* arr = (ArrayObject*) receiver.val._obj;
		if (arr->array.empty()) {
			frame.result = Value::error("Attempted to pop from empty array.");
			return 1;
		}
		frame.result = arr->array.back();
		arr->array.pop_back();
		return 0;
	}

}

ArrayObject::ArrayObject() : Object(OBJ_ARRAY) {
	array.reserve(8);

	auto fnAppend = new NativeObject(birbArray::append, -1, "append");
	methods[fnAppend->internedName()] = Value::ofObject(fnAppend);

	auto fnPop = new NativeObject(birbArray::pop, -1, "pop");
	methods[fnPop->internedName()] = Value::ofObject(fnPop);
}

void ArrayObject::printDef(FILE* fd) {
	fprintf(fd, "<Array %p>", (void*)this);
}

void ArrayObject::printVal(FILE* fd) {
	fprintf(fd, "[");
	array[0].printVal(fd);
	for (size_t i = 1; i < array.size(); i++) {
		fprintf(fd, ","); array[i].printVal(fd);
	}
	fprintf(fd, "]");
}

void ArrayObject::trace(GC* gc) {
	for (Value val : array) gc->mark(val);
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

	auto met = methods.find(property);
	if (met != methods.end()) return met->second;

	return Value::error("Undefined method %s of array.");
}