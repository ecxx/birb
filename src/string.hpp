#ifndef birb_string_h
#define birb_string_h

#include <string>

#include "object.hpp"

struct Trie;

struct StringObject : public Object {
	static Trie trie;

	std::string *str;

	StringObject(std::string *_str);
	StringObject(std::string::iterator begin, std::string::iterator end);
	~StringObject();

	static StringObject* intern(std::string::iterator begin, std::string::iterator end);

	void printDef(FILE* fd) override;
	void printVal(FILE* fd) override;

	Value opPlus(Value other) override;
	Value opLess(Value other) override;
	Value opGreater(Value other) override;

	void trace(GC* gc) override {};
};

#endif