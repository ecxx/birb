#include "string.hpp"
#include "trie.hpp"
#include "value.hpp"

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

Value StringObject::opPlus(Value other) {
	if (other.type != VALUE_OBJECT) return ERROR_VALUE;
	Object* ob = other.val._obj;
	if (ob->type != OBJ_STRING) return ERROR_VALUE;
	
	StringObject* s = (StringObject*) ob;
	std::string result = *str + *(s->str);
	return StringObject::intern(result.begin(), result.end());
}

Value StringObject::opLess(Value other) {
	if (other.type != VALUE_OBJECT) return ERROR_VALUE;
	Object* ob = other.val._obj;
	if (ob->type != OBJ_STRING) return ERROR_VALUE;
	
	StringObject* s = (StringObject*) ob;
	return (str->compare(*(s->str)) < 0);
}

Value StringObject::opGreater(Value other) {
	if (other.type != VALUE_OBJECT) return ERROR_VALUE;
	Object* ob = other.val._obj;
	if (ob->type != OBJ_STRING) return ERROR_VALUE;
	
	StringObject* s = (StringObject*) ob;
	return (str->compare(*(s->str)) > 0);
}