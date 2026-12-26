#ifndef birb_gc_h
#define birb_gc_h

#include <set>
#include <vector>

#include "common.hpp"

struct BirbVM;
struct Object;
struct Value;

struct GC {
	
	BirbVM* vm;
	std::set<Object*>* pool;
	std::vector<Object*> gray {};

	size_t nextGC = 1024;

	GC(BirbVM* v, std::set<Object*>* p);

	void checkCollect();
	void collect();

	void markRoots();
	void mark(Value value);
	void mark(Object* obj);

	void trace();

	void sweep();

};

#endif