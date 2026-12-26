#ifndef birb_chunk_h
#define birb_chunk_h

#include <vector>
#include <utility>

#include "common.hpp"
#include "value.hpp"

typedef uint8_t InstCode;
#define BIRB_INST_SIZE 8

#define BIRB_FIXED_OP_SIZE 3
#define BIRB_FIXED_OP_MAX 0xFFFFFF

#define BIRB_VAR_OP_MAX 0x1FFFFF

typedef enum {
	OP_EOCHUNK,
	OP_RETURN,

	OP_CONSTANT,
	OP_NIL,
	OP_FALSE,
	OP_TRUE,

	OP_NEGATE,
	OP_LNOT,
	OP_BNOT,

	OP_ADD,
	OP_SUB,
	OP_MUL,
	OP_DIV,
	OP_MOD,

	OP_BIN_AND,
	OP_BIN_OR,
	OP_BIN_XOR,
	OP_LSHIFT,
	OP_RSHIFT,

	OP_EQUAL,
	OP_LESS,
	OP_GREATER,

	OP_PRINT,

	OP_POP,

	OP_DEFGLOB,
	OP_GETGLOB,
	OP_SETGLOB,

	OP_GETLOCAL,
	OP_SETLOCAL,

	OP_GETUPV,
	OP_SETUPV,

	OP_JMP,
	OP_J_TRUE,
	OP_J_FALSE,
	OP_J_NEG,

	OP_CALL,
	OP_TAIL,

	OP_CLOSURE,
	OP_CLOSE_UPVALUE,

	OP_CLASS,
} OpCode;

struct Chunk {
	std::vector<InstCode> *code;
	std::vector<Value> *values;
	std::vector<std::pair<size_t, size_t> > *lines;

	Chunk();
	~Chunk();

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