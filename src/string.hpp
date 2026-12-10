#ifndef jax_string_h
#define jax_string_h

#include "object.hpp"

struct Trie;

struct StringObject : public Object {
	static Trie trie;

	std::string *str;

	StringObject(std::string *_str);
	StringObject(std::string::iterator begin, std::string::iterator end);
	~StringObject();

	static StringObject* intern(std::string::iterator begin, std::string::iterator end);

	void printDef() override;
	void printVal() override;

	Object* operator+(Object* other) override;
	bool operator>(Object* other) override;
	bool operator<(Object* other) override;
};

#endif