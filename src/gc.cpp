#include <algorithm>

#include "gc.hpp"

#include "closure.hpp"
#include "string.hpp"
#include "object.hpp"
#include "value.hpp"
#include "vm.hpp"

GC::GC(BirbVM* v, std::set<Object*>* p) {
	vm = v; pool = p;
}

void GC::checkCollect() {
#ifdef DEBUG_GC_FORCE
	return collect();
#else
	if (pool->size() >= nextGC) collect();
#endif
}

void GC::collect() {
	markRoots();
	trace();
	sweep();

	nextGC = std::max<size_t>(1024, pool->size() * 2);
}

void GC::markRoots() {
	for (Value va : vm->stack) mark(va);
	for (auto &[name, val] : vm->globals) {
		mark((Object*)name);
		mark(val);
	}
	mark((Object*)vm->S_INIT);
	mark((Object*)vm->C_ARRAY);
	for (Frame f : vm->frames) mark(f.closure);
	for (auto &[s, uv] : vm->upvalues) mark(uv);
}

void GC::mark(Value value) {
	if (value.type == VALUE_OBJECT) mark(value.val._obj);
}

void GC::mark(Object* object) {
	if (object==nullptr || object->gcMark) return;
#ifdef DEBUG_GC
	fprintf(stderr, "GC: Mark: ");
	object->printDef(stderr);
	fprintf(stderr, "\n");
#endif
	gray.push_back(object);
	object->gcMark = 1;
}

void GC::trace() {
	Object* next;
	while (!gray.empty()) {
		next = gray.back(); gray.pop_back();
		next->trace(this);
	}
}

void GC::sweep() {
	for (auto it = pool->begin(); it != pool->end();) {
		Object* obj = *it++;
		if (!obj->gcMark) {
#ifdef DEBUG_GC
			fprintf(stderr, "GC: Delete: %p", (void*)obj);
			fprintf(stderr, "\n");
#endif
			delete obj;
		} else {
			obj->gcMark = 0;
		}
	}
}