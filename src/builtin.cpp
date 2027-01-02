#include <ctime>

#include "builtin.hpp"

#include "array.hpp"
#include "native.hpp"
#include "vm.hpp"

namespace builtin {

	int birbClock(NativeFrame& frame, void*) {
		frame.result = Value::ofFloat(((double)clock()) / CLOCKS_PER_SEC);
		return 0;
	}

	int birbArray(NativeFrame& frame, void*) {
		frame.result = Value::ofObject(new ArrayObject());
		return 0;
	}

}

void birbPopulateBuiltins(BirbVM* vm) {
	vm->registerNative(new NativeObject(builtin::birbClock, 0, "clock"));
	vm->registerNative(new NativeObject(builtin::birbArray, 0, "array"));
}