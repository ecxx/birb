#ifndef birb_trie_h
#define birb_trie_h

#include <map>
#include <string>

#include "common.hpp"

struct StringObject;

struct Trie {

	struct Node {
		std::string* ref = nullptr;
		StringObject* val = nullptr;
		std::map<char, Node*>* children;

		StringObject* insert(StringObject* obj, std::string::iterator it);
		StringObject* insert(std::string::iterator start, std::string::iterator end, std::string::iterator it);
		StringObject* erase(std::string* str, std::string::iterator it);

		Node();
		Node(std::string* ref, StringObject* val, std::map<char, Node*>* children);
		~Node();

	};

	Node* root = nullptr;

	~Trie();
	StringObject* insert(StringObject* obj);
	StringObject* insert(std::string::iterator start, std::string::iterator end);
	StringObject* insert(std::string* str);

	StringObject* erase(std::string* str);

};

#endif