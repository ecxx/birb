#include "debug.hpp"

#include "chunk.hpp"
#include "closure.hpp"
#include "function.hpp"

void debugChunkCode(Chunk* chunk) {
	for (size_t offset = 0; offset < chunk->code.size();) {
		offset = debugInst(chunk, offset);
	}
}

size_t debugInst(Chunk* chunk, size_t offset) {
	InstCode inst = chunk->code[offset];
	size_t lineNo = chunk->getLineNo(offset);

	if (offset > 0 && lineNo == chunk->getLineNo(offset-1)) {
		fprintf(stderr, "   | ");
	} else {
		fprintf(stderr, "%4zu ", lineNo);
	}

	fprintf(stderr, "%04zX ", offset);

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
		case OP_BNOT:
			return debugInstSimple("OP_BNOT", offset);
		case OP_ADD:
			return debugInstSimple("OP_ADD", offset);
		case OP_SUB:
			return debugInstSimple("OP_SUB", offset);
		case OP_MUL:
			return debugInstSimple("OP_MUL", offset);
		case OP_DIV:
			return debugInstSimple("OP_DIV", offset);
		case OP_MOD:
			return debugInstSimple("OP_MOD", offset);
		case OP_BIN_AND:
			return debugInstSimple("OP_BIN_AND", offset);
		case OP_BIN_OR:
			return debugInstSimple("OP_BIN_OR", offset);
		case OP_BIN_XOR:
			return debugInstSimple("OP_BIN_XOR", offset);
		case OP_LSHIFT:
			return debugInstSimple("OP_LSHIFT", offset);
		case OP_RSHIFT:
			return debugInstSimple("OP_RSHIFT", offset);
		case OP_EQUAL:
			return debugInstSimple("OP_EQUAL", offset);
		case OP_LESS:
			return debugInstSimple("OP_LESS", offset);
		case OP_GREATER:
			return debugInstSimple("OP_GREATER", offset);
		case OP_CONSTANT:
			return debugInstConstant("OP_CONSTANT", chunk, offset);
		case OP_PRINT:
			return debugInstSimple("OP_PRINT", offset);
		case OP_POP:
			return debugInstSimple("OP_POP", offset);
		case OP_DUP:
			return debugInstSimple("OP_DUP", offset);
		case OP_DUP2:
			return debugInstSimple("OP_DUP2", offset);
		case OP_DEFGLOB:
			return debugInstConstant("OP_DEFGLOB", chunk, offset);
		case OP_GETGLOB:
			return debugInstConstant("OP_GETGLOB", chunk, offset);
		case OP_SETGLOB:
			return debugInstConstant("OP_SETGLOB", chunk, offset);
		case OP_GETLOCAL:
			return debugInstVarInt("OP_GETLOCAL", chunk, offset);
		case OP_SETLOCAL:
			return debugInstVarInt("OP_SETLOCAL", chunk, offset);
		case OP_GETUPV:
			return debugInstVarInt("OP_GETUPV", chunk, offset);
		case OP_SETUPV:
			return debugInstVarInt("OP_SETUPV", chunk, offset);
		case OP_GETPROP:
			return debugInstConstant("OP_GETPROP", chunk, offset);
		case OP_SETPROP:
			return debugInstConstant("OP_SETPROP", chunk, offset);
		case OP_GETINDEX:
			return debugInstSimple("OP_GETINDEX", offset);
		case OP_SETINDEX:
			return debugInstSimple("OP_SETINDEX", offset);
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
		case OP_CLOSURE:
			return debugInstClosure("OP_CLOSURE", chunk, offset);
		case OP_CLOSE_UPVALUE:
			return debugInstSimple("OP_CLOSE_UPVALUE", offset);
		case OP_CLASS:
			return debugInstConstant("OP_CLASS", chunk, offset);
		case OP_INHERIT:
			return debugInstSimple("OP_INHERIT", offset);
		case OP_METHOD:
			return debugInstConstant("OP_METHOD", chunk, offset);
		case OP_INVOKE:
			return debugInstInvoke("OP_INVOKE", chunk, offset);
		case OP_INVOKE_TAIL:
			return debugInstInvoke("OP_INVOKE_TAIL", chunk, offset);
		case OP_GETSUPER:
			return debugInstConstant("OP_GETSUPER", chunk, offset);
		case OP_INVOKE_SUPER:
			return debugInstInvoke("OP_INVOKE_SUPER", chunk, offset);
		case OP_INVOKE_SUPER_TAIL:
			return debugInstInvoke("OP_INVOKE_SUPER_TAIL", chunk, offset);
		case OP_ARRAY:
			return debugInstVarInt("OP_ARRAY", chunk, offset);
		default:
			fprintf(stderr, "Unknown Opcode %d\n", inst);
			return offset+1;
	}
	
}

size_t debugInstSimple(const char* name, size_t offset) {
	fprintf(stderr, "%s\n", name);
	return offset+1;
}

size_t debugInstConstant(const char* name, Chunk* chunk, size_t offset) {

	size_t constant = 0;
	int i = 0;
	while (true) {
		size_t code = chunk->code[++offset];
		constant ^= (code&127) << (7 * i++);
		if ((code&128) == 0) break;
	}
	fprintf(stderr, "%-16s %6zX: ", name, constant);
	chunk->values[constant].printDef(stderr);
	fprintf(stderr, "\n");
	return ++offset;

}

size_t debugInstJump(const char* name, Chunk* chunk, size_t offset) {

	size_t jump = 0;
	for (int i = 0; i < BIRB_FIXED_OP_SIZE; i++) {
		jump ^= (((size_t)(chunk->code[offset+i+1])) << (i * BIRB_INST_SIZE));
	}

	size_t jumpto = 0;
	switch (chunk->code[offset]) {
		case OP_J_NEG:
			jumpto = offset - jump + 4;
			break;
		default:
			jumpto = offset + jump + 4;
	}

	fprintf(stderr, "%-16s %6zX: %04zX -> %04zX", name, jump, offset, jumpto);
	fprintf(stderr, "\n");
	return offset+4;

}

size_t debugInstByte(const char* name, Chunk* chunk, size_t offset) {

	size_t constant = chunk->code[++offset];
	fprintf(stderr, "%-16s %6zX.\n", name, constant);
	return ++offset;

}

size_t debugInstVarInt(const char* name, Chunk* chunk, size_t offset) {

	size_t constant = 0;
	int i = 0;
	while (true) {
		size_t code = chunk->code[++offset];
		constant ^= (code&127) << (7 * i++);
		if ((code&128) == 0) break;
	}
	fprintf(stderr, "%-16s %6zX.\n", name, constant);
	return ++offset;

}

size_t debugInstClosure(const char* name, Chunk* chunk, size_t offset) {

	size_t constant = 0;
	int i = 0;
	while (true) {
		size_t code = chunk->code[++offset];
		constant ^= (code&127) << (7 * i++);
		if ((code&128) == 0) break;
	}
	++offset;
	fprintf(stderr, "%-16s %6zX: ", name, constant);
	chunk->values[constant].printDef(stderr);
	fprintf(stderr, "\n");

	FunctionObject* function = (FunctionObject*) chunk->values[constant].val._obj;
	for (size_t i = 0; i < function->upvalueCount; i++) {
		InstCode next = chunk->code[offset];
		fprintf(stderr, "   | %04zX .               ", offset);
		size_t ref = 0;
		int j = 0;
		while (true) {
			size_t code = chunk->code[++offset];
			ref ^= (code&127) << (7 * j++);
			if ((code&128) == 0) break;
		}
		++offset;
		
		if (next) fprintf(stderr, "local ");
		else fprintf(stderr, "upvalue ");

		fprintf(stderr, "%zd\n", ref);
	}
	return offset;

}

size_t debugInstInvoke(const char* name, Chunk* chunk, size_t offset) {

	size_t constant = 0;
	int i = 0;
	while (true) {
		size_t code = chunk->code[++offset];
		constant ^= (code&127) << (7 * i++);
		if ((code&128) == 0) break;
	}
	fprintf(stderr, "%-16s %6zX: ", name, constant);
	chunk->values[constant].printDef(stderr);
	size_t argc = chunk->code[++offset];
	fprintf(stderr, " (%zu)\n", argc);
	return ++offset;

}

void debugChunkValues(Chunk* chunk) {
	for (size_t offset = 0; offset < chunk->values.size(); offset++) {
		fprintf(stderr, "%6zX -> ", offset);
		chunk->values[offset].printDef(stderr);
		fprintf(stderr, "\n");
	}
}