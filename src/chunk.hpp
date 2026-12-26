#ifndef birb_chunk_h
#define birb_chunk_h

#include <vector>
#include <utility>

#include "common.hpp"
#include "opcode.hpp"
#include "value.hpp"

struct Chunk {
	std::vector<InstCode> code;
	std::vector<Value> values;
	std::vector<std::pair<size_t, size_t> > lines;

	void endCompile();

	size_t writeCode(InstCode instcode, size_t line);

	size_t addConstant(Value value);

	int writeOpVar(InstCode code, size_t constant, size_t line);
	int writeOpFixed(InstCode code, size_t constant, size_t line);

	int writeOpVar(size_t constant, size_t line);
	int writeOpFixed(size_t constant, size_t line);

	int patchOpFixed(size_t offset, size_t constant);

	size_t getLineNo(size_t offset);
};

#endif