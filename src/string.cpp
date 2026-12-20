#include "string.hpp"
#include "trie.hpp"

Trie StringObject::trie = Trie();

StringObject::StringObject(std::string *_str) : Object(OBJ_STRING) {
	str = _str;
}

StringObject::StringObject(
	std::string::iterator begin, 
	std::string::iterator end
) : Object(OBJ_STRING) {
	type = OBJ_STRING;
	str = new std::string(begin, end);
}

StringObject* StringObject::intern(std::string::iterator begin, std::string::iterator end) {
	return trie.insert(begin, end);
}

/**
 * A str is always tied to its string object.
 */
StringObject::~StringObject() {
	trie.erase(str);
	delete str;
}

void StringObject::printDef(FILE* fd) {
	fprintf(fd, "Obj String <%p> [%s]", this, str->c_str());
}

void StringObject::printVal(FILE* fd) {
	fprintf(fd, "%s", str->c_str());
}

Object* StringObject::opPlus(Object* other) {
	if (other->type != OBJ_STRING) 
		return new Object(OBJ_ERROR);
	
	StringObject* s = (StringObject*) other;
	std::string result = *str + *(s->str);
	return StringObject::intern(result.begin(), result.end());
}

bool StringObject::opGreater(Object* other) {
	if (other->type != OBJ_STRING) 
		return Object::opGreater(other);

	StringObject* s = (StringObject*) other;
	return (str->compare(*(s->str)) < 0);
}

bool StringObject::opLess(Object* other) {
	if (other->type != OBJ_STRING) 
		return Object::opLess(other);

	StringObject* s = (StringObject*) other;
	return (str->compare(*(s->str)) > 0);
}