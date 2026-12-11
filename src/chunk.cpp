#include "chunk.hpp"

Chunk::Chunk() {
	code = new std::vector<InstCode>();
	lines = new std::vector<std::pair<size_t, size_t> >();
	values = new std::vector<Value>();
	value_table = new std::unordered_map<Value, size_t>();
}

Chunk::~Chunk() {
	delete code;
	delete lines;
	delete values;
}

void Chunk::endCompile() {
	delete value_table;
}

size_t Chunk::writeCode(InstCode instcode, size_t line) {
	if (lines->empty() || lines->back().second != line) {
		lines->emplace_back(code->size(), line);
	}
	code->push_back(instcode);
	return (code->size()-1);
}

size_t Chunk::addConstant(Value value) {
	if (value_table == nullptr) { // safeguard
		values->push_back(value);
		return values->size()-1;
	}
	if (value_table->find(value) == value_table->end()) {
		values->push_back(value);
		(*value_table)[value] = values->size()-1;
	}
	return (*value_table)[value];
}

int Chunk::writeConstant(size_t constant, size_t line) {
	return writeConstant(constant, line, OP_CONSTANT, OP_CONSTANT_LONG);
}

int Chunk::writeConstant(size_t constant, size_t line, OpCode sh, OpCode lng) {
	if (constant < JAX_CHUNK_INST_MAX) {
		writeCode(sh, line);
		writeCode((InstCode) constant, line);
		return 0;
	} else {
		return writeConstantLong(constant, line, lng);
	}
}

int Chunk::writeConstantLong(size_t constant, size_t line, OpCode code) {
	if (constant >= JAX_CHUNK_CONST_LONG_MAX) return 1;
	writeCode(code, line);
	for (int i = 0; i < 3; i++) {
		writeCode((InstCode) constant&255, line);
		constant >>= JAX_CHUNK_INST_SIZE;
	}
	return 0;
}

size_t Chunk::getLineNo(size_t offset) {
	return (std::lower_bound(lines->begin(), lines->end(), std::pair<size_t,size_t>(offset+1, 0)) - 1)->second;
}