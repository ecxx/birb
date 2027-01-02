#include <ctime>

#include "builtin.hpp"

#include "array.hpp"
#include "class.hpp"
#include "native.hpp"
#include "vm.hpp"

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

	Object* allocator(ClassObject* cls) {
		return new ArrayObject(cls);
	}

	ClassObject* buildClass() {
		ClassObject* arrayClass = new ClassObject("Array");

		auto fnAppend = new NativeObject(birbArray::append, -1, "append");
		arrayClass->methods[fnAppend->internedName()] = Value::ofObject(fnAppend);

		auto fnPop = new NativeObject(birbArray::pop, 0, "pop");
		arrayClass->methods[fnPop->internedName()] = Value::ofObject(fnPop);

		arrayClass->allocator = allocator;
		arrayClass->sealed = true;

		return arrayClass;
	}

}

namespace birbTime {

	int birbClock(NativeFrame& frame, void*) {
		frame.result = Value::ofFloat(((double)clock()) / CLOCKS_PER_SEC);
		return 0;
	}

}

void birbPopulateBuiltins(BirbVM* vm) {
	vm->registerNative(new NativeObject(birbTime::birbClock, 0, "clock"));
	vm->C_ARRAY = birbArray::buildClass();
	vm->registerNativeClass(vm->C_ARRAY);
}