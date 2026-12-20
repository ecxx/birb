#ifndef birb_chunk_h
#define birb_chunk_h

#include "common.hpp"
#include "value.hpp"

typedef uint8_t InstCode;
#define BIRB_CHUNK_INST_MAX UINT8_MAX
#define BIRB_CHUNK_INST_SIZE 8

#define BIRB_CHUNK_CONST_LONG_SZ 3
#define BIRB_CHUNK_CONST_LONG_MAX 0xFFFFFF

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

	OP_GETUPV,
	OP_GETUPV_LONG,
	OP_SETUPV,
	OP_SETUPV_LONG,

	OP_JMP,
	OP_J_TRUE,
	OP_J_FALSE,
	OP_J_NEG,

	OP_CALL,
	OP_TAIL,

	OP_CLOSURE,
	OP_CLOSE_UPVALUE,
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
	int writeConstant(size_t constant, size_t line);
	int writeConstant(size_t constant, size_t line, InstCode sh, InstCode lng);
	int writeConstantLong(size_t constant, size_t line, InstCode code);

	size_t getLineNo(size_t offset);
};

#endif