#ifndef jax_chunk_h
#define jax_chunk_h

#include "common.hpp"
#include "value.hpp"

typedef uint8_t InstCode;
#define JAX_CHUNK_INST_MAX UINT8_MAX
#define JAX_CHUNK_INST_SIZE 8

#define JAX_CHUNK_CONST_LONG_SZ 3
#define JAX_CHUNK_CONST_LONG_MAX 0xFFFFFF

typedef enum {
	OP_EOCHUNK,
	OP_RETURN,

	OP_CONSTANT,
	OP_CONSTANT_LONG,
	OP_NIL,
	OP_FALSE,
	OP_TRUE,

	OP_NEGATE,
	OP_LNOT,

	OP_ADD,
	OP_SUB,
	OP_MUL,
	OP_DIV,

	OP_EQUAL,
	OP_LESS,
	OP_GREATER,

	OP_PRINT,

	OP_POP,

	OP_DEFGLOB,
	OP_DEFGLOB_LONG,
	OP_GETGLOB,
	OP_GETGLOB_LONG,
	OP_SETGLOB,
	OP_SETGLOB_LONG,

	OP_GETLOCAL,
	OP_GETLOCAL_LONG,
	OP_SETLOCAL,
	OP_SETLOCAL_LONG,

	OP_JMP,
	OP_J_TRUE,
	OP_J_FALSE,
	OP_J_NEG,

	OP_CALL,
	OP_TAIL,
} OpCode;

struct Chunk {
	std::vector<InstCode> *code;
	std::vector<Value> *values;
	std::vector<std::pair<size_t, size_t> > *lines;
	std::unordered_map<Value, size_t> *value_table;

	Chunk();
	~Chunk();

	void endCompile();

	size_t writeCode(InstCode instcode, size_t line);

	size_t addConstant(Value value);
	int writeConstant(size_t constant, size_t line);
	int writeConstant(size_t constant, size_t line, OpCode sh, OpCode lng);
	int writeConstantLong(size_t constant, size_t line, OpCode code);

	size_t getLineNo(size_t offset);
};

#endif