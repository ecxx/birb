#include "debug.hpp"

void debugChunkCode(Chunk* chunk) {
	for (int offset = 0; offset < chunk->code->size();) {
		offset = debugInst(chunk, offset);
	}
}

size_t debugInst(Chunk* chunk, size_t offset) {
	InstCode inst = chunk->code->at(offset);
	size_t lineNo = chunk->getLineNo(offset);

	if (offset > 0 && lineNo == chunk->getLineNo(offset-1)) {
		printf("   | ");
	} else {
		printf("%4d ", lineNo);
	}

	printf("%04zX ", offset);

	switch (inst) {
		case OP_RETURN:
			return debugInstSimple("OP_RETURN", offset);
		case OP_NIL:
			return debugInstSimple("OP_NIL", offset);
		case OP_FALSE:
			return debugInstSimple("OP_FALSE", offset);
		case OP_TRUE:
			return debugInstSimple("OP_TRUE", offset);
		case OP_NEGATE:
			return debugInstSimple("OP_NEGATE", offset);
		case OP_LNOT:
			return debugInstSimple("OP_LNOT", offset);
		case OP_ADD:
			return debugInstSimple("OP_ADD", offset);
		case OP_SUB:
			return debugInstSimple("OP_SUB", offset);
		case OP_MUL:
			return debugInstSimple("OP_MUL", offset);
		case OP_DIV:
			return debugInstSimple("OP_DIV", offset);
		case OP_EQUAL:
			return debugInstSimple("OP_EQUAL", offset);
		case OP_LESS:
			return debugInstSimple("OP_LESS", offset);
		case OP_GREATER:
			return debugInstSimple("OP_GREATER", offset);
		case OP_CONSTANT:
			return debugInstConstant("OP_CONSTANT", chunk, offset);
		case OP_CONSTANT_LONG:
			return debugInstConstant("OP_CONSTANT_LONG", chunk, offset);
		case OP_PRINT:
			return debugInstSimple("OP_PRINT", offset);
		case OP_POP:
			return debugInstSimple("OP_POP", offset);
		case OP_DEFGLOB:
			return debugInstConstant("OP_DEFGLOB", chunk, offset);
		case OP_DEFGLOB_LONG:
			return debugInstConstant("OP_DEFGLOB_LONG", chunk, offset);
		case OP_GETGLOB:
			return debugInstConstant("OP_GETGLOB", chunk, offset);
		case OP_GETGLOB_LONG:
			return debugInstConstant("OP_GETGLOB_LONG", chunk, offset);
		case OP_SETGLOB:
			return debugInstConstant("OP_SETGLOB", chunk, offset);
		case OP_SETGLOB_LONG:
			return debugInstConstant("OP_SETGLOB_LONG", chunk, offset);
		case OP_GETLOCAL:
			return debugInstByte("OP_GETLOCAL", chunk, offset);
		case OP_GETLOCAL_LONG:
			return debugInstByte("OP_GETLOCAL_LONG", chunk, offset);
		case OP_SETLOCAL:
			return debugInstByte("OP_SETLOCAL", chunk, offset);
		case OP_SETLOCAL_LONG:
			return debugInstByte("OP_SETLOCAL_LONG", chunk, offset);
		case OP_JMP:
			return debugInstJump("OP_JMP", chunk, offset);
		case OP_J_TRUE:
			return debugInstJump("OP_J_TRUE", chunk, offset);
		case OP_J_FALSE:
			return debugInstJump("OP_J_FALSE", chunk, offset);
		case OP_J_NEG:
			return debugInstJump("OP_J_NEG", chunk, offset);
		case OP_CALL:
			return debugInstByte("OP_CALL", chunk, offset);
		case OP_TAIL:
			return debugInstByte("OP_TAIL", chunk, offset);
		default:
			printf("Unknown Opcode %d\n", inst);
			return offset+1;
	}
	
}

size_t debugInstSimple(const char* name, size_t offset) {
	printf("%s\n", name);
	return offset+1;
}

size_t debugInstConstant(const char* name, Chunk* chunk, size_t offset) {

	size_t constant = 0;
	switch (chunk->code->at(offset)) {
		case OP_DEFGLOB_LONG:
		case OP_GETGLOB_LONG:
		case OP_SETGLOB_LONG:
		case OP_CONSTANT_LONG:
			for (int i = 0; i < BIRB_CHUNK_CONST_LONG_SZ; i++) {
				constant ^= (((size_t)(chunk->code->at(offset+1+i))) << (i * BIRB_CHUNK_INST_SIZE));
			}
			offset = offset + 4;
			break;
		case OP_DEFGLOB:
		case OP_GETGLOB:
		case OP_SETGLOB:
		case OP_CONSTANT:
			constant = chunk->code->at(offset+1); 
			offset = offset + 2;
			break;
	}
	printf("%-16s % 6X: ", name, constant);
	chunk->values->at(constant).printDef();
	printf("\n");
	return offset;

}

size_t debugInstJump(const char* name, Chunk* chunk, size_t offset) {

	size_t jump = 0;
	for (int i = 0; i < BIRB_CHUNK_CONST_LONG_SZ; i++) {
		jump ^= (((size_t)(chunk->code->at(offset+1+i))) << (i * BIRB_CHUNK_INST_SIZE));
	}

	size_t jumpto = 0;
	switch (chunk->code->at(offset)) {
		case OP_J_NEG:
			jumpto = offset - jump + 4;
			break;
		default:
			jumpto = offset + jump + 4;
	}

	printf("%-16s % 6X: %04zX -> %04zX", name, jump, offset, jumpto);
	printf("\n");
	return offset+4;

}

size_t debugInstByte(const char* name, Chunk* chunk, size_t offset) {

	size_t constant = 0;
	switch (chunk->code->at(offset)) {
		case OP_GETLOCAL_LONG:
		case OP_SETLOCAL_LONG:
			for (int i = 0; i < BIRB_CHUNK_CONST_LONG_SZ; i++) {
				constant ^= (((size_t)(chunk->code->at(offset+1+i))) << (i * BIRB_CHUNK_INST_SIZE));
			}
			offset = offset + 4;
			break;
		case OP_GETLOCAL:
		case OP_SETLOCAL:
		case OP_CALL:
			constant = chunk->code->at(offset+1); 
			offset = offset + 2;
			break;
	}
	printf("%-16s % 6X.\n", name, constant);
	return offset;

}

void debugChunkValues(Chunk* chunk) {
	for (int offset = 0; offset < chunk->values->size(); offset++) {
		printf("% 6zX -> ", offset);
		chunk->values->at(offset).printDef();
		printf("\n");
	}
}