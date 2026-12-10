#include "trie.hpp"
#include "string.hpp"

Trie::Node::Node() {
	children = new std::map<char, Node*>();
}

Trie::Node::Node(
	std::string* r,
	StringObject* v,
	std::map<char, Node*>* c
) {
	ref = r; 
	val = v; 
	children = c;
}

Trie::Node::~Node() {
	delete ref;
	if (children)  {
		for (auto &[c,n] : (*children)) delete n;
		delete children;
	}
}

StringObject* Trie::Node::insert(StringObject* obj, std::string::iterator it) {
	
	if (ref == nullptr) {
		val = obj;
		ref = new std::string(it, obj->str->end());
		return val;
	}

	std::string::iterator oit = it;
	std::string::iterator rit = ref->begin();
	for (; rit < ref->end(); rit++,oit++) {
		if (oit == obj->str->end()) break;
		if (*oit != *rit) break;
	}
	
	if (rit != ref->end()) {
		std::string* oref = ref;

		ref = new std::string(oref->begin(), rit);
		Node* new_child = new Node(
			new std::string(rit, oref->end()),
			val,
			children
		);

		val = nullptr;
		children = new std::map<char, Node*>();
		(*children)[*rit] = new_child;
		delete oref;

	}

	if (oit == obj->str->end()) { 
		if (val == nullptr) return val = obj;
		else return val;
	} else {
		if (children->find(*oit) == children->end()) {
			(*children)[*oit] = new Node();
		}
		return (*children)[*oit]->insert(obj, oit);
	}

}

StringObject* Trie::Node::insert(std::string::iterator start, std::string::iterator end, std::string::iterator it) {

	if (ref == nullptr) {
		val = new StringObject(start, end);
		ref = new std::string(it, end);
		return val;
	}

	std::string::iterator oit = it;
	std::string::iterator rit = ref->begin();
	for (; rit < ref->end(); rit++,oit++) {
		if (oit == end) break;
		if (*oit != *rit) break;
	}
	
	if (rit != ref->end()) {
		std::string* oref = ref;

		ref = new std::string(oref->begin(), rit);
		Node* new_child = new Node(
			new std::string(rit, oref->end()),
			val,
			children
		);

		val = nullptr;
		children = new std::map<char, Node*>();
		(*children)[*rit] = new_child;
		delete oref;

	}

	if (oit == end) { 
		if (val == nullptr) return val = new StringObject(start, end);
		else return val;
	} else {
		if (children->find(*oit) == children->end()) {
			(*children)[*oit] = new Node();
		}
		return (*children)[*oit]->insert(start, end, oit);
	}

}

StringObject* Trie::Node::erase(std::string* str, std::string::iterator it) {
	
	if (ref == nullptr) return nullptr;

	std::string::iterator oit = it;
	std::string::iterator rit = ref->begin();
	for (; rit < ref->end(); rit++,oit++) {
		if (oit == str->end()) break;
		if (*oit != *rit) break;
	}
	
	if (rit != ref->end()) return nullptr;

	StringObject* o;
	if (oit == str->end()) { 
		o = val;
		val = nullptr;
	} else {
		auto f = children->find(*oit);
		if (f == children->end()) return nullptr;
		o = f->second->erase(str, oit);
		if (
			f->second->val == nullptr && 
			f->second->children->empty()
		) {
			delete f->second;
			children->erase(f);
		}
	}
	if (val == nullptr && children->size() == 1) {
		Node* child = children->begin()->second;
		std::string* newref = new std::string((*ref) + (*(child->ref)));
		delete ref;
		ref = newref;

		delete children;
		children = child->children;
		child->children = nullptr;

		val = child->val;
		child->val = nullptr;

		delete child;
	}
	return o;

}


Trie::~Trie() {
	delete root;
}

StringObject* Trie::insert(StringObject* obj) {
	if (root == nullptr) root = new Node();
	return root->insert(obj, obj->str->begin());
}

StringObject* Trie::insert(std::string::iterator start, std::string::iterator end) {
	if (root == nullptr) root = new Node();
	return root->insert(start, end, start);
};

StringObject* Trie::insert(std::string* str) {
	return insert(str->begin(), str->end());
}

StringObject* Trie::erase(std::string* str) {
	if (root == nullptr) return nullptr;
	StringObject* o = root->erase(str, str->begin());

	if (root->val == nullptr && root->children->empty()) {
		delete root;
		root = nullptr;
	}

	return o;
}