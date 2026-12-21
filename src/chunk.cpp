#include "chunk.hpp"

Chunk::Chunk() {
	code = new std::vector<InstCode>();
	lines = new std::vector<std::pair<size_t, size_t> >();
	values = new std::vector<Value>();
}

Chunk::~Chunk() {
	delete code;
	delete lines;
	delete values;
}

void Chunk::endCompile() {
}

size_t Chunk::writeCode(InstCode instcode, size_t line) {
	if (lines->empty() || lines->back().second != line) {
		lines->emplace_back(code->size(), line);
	}
	code->push_back(instcode);
	return (code->size()-1);
}

size_t Chunk::addConstant(Value value) {
	values->push_back(value);
	return values->size()-1;
}

int Chunk::writeOpVar(InstCode code, size_t constant, size_t line) {
	writeCode(code, line);
	return writeOpVar(constant, line);
}

int Chunk::writeOpFixed(InstCode code, size_t constant, size_t line) {
	writeCode(code, line);
	return writeOpFixed(constant, line);
}

int Chunk::writeOpVar(size_t constant, size_t line) {
	if (constant > BIRB_VAR_OP_MAX) return 1;
	do {
		InstCode write = constant&127;
		if (constant > 127) write |= (1<<7);
		writeCode(write, line);
		constant >>= 7;
	} while (constant);
	return 0;
}

int Chunk::writeOpFixed(size_t constant, size_t line) {
	if (constant > BIRB_FIXED_OP_MAX) return 1;
	for (int i = 0; i < BIRB_FIXED_OP_SIZE; i++) {
		writeCode((InstCode) constant&255, line);
		constant >>= BIRB_INST_SIZE;
	}
	return 0;
}

int Chunk::patchOpFixed(size_t offset, size_t constant) {
	if (constant > BIRB_FIXED_OP_MAX) return 1;
	if (code->size() < offset + BIRB_FIXED_OP_SIZE) return 1;
	for (size_t i = offset; i < offset + BIRB_FIXED_OP_SIZE; i++) {
		(*code)[i] = (InstCode) constant&255;
		constant >>= BIRB_INST_SIZE;
	}
	return 0;
}

size_t Chunk::getLineNo(size_t offset) {
	return (std::lower_bound(lines->begin(), lines->end(), std::pair<size_t,size_t>(offset+1, 0)) - 1)->second;
}