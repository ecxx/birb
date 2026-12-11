#include "vm.hpp"
#include "debug.hpp"
#include "compiler.hpp"

// allocator and deallocator
VM::VM() {
	stack = new std::vector<Value>();
	objects = new std::set<Object*>();
	globals = new std::unordered_map<StringObject*, Value>();
	parser = new Parser();
}

VM::~VM() {
	delete stack;
	delete parser;
	delete globals;

	while (!objects->empty()) {
		delete (*objects->begin());
	}

	delete objects;
}

// helper functions
InstCode VM::nextByte() {
	if (ip==chunk->code->end()) {
		return OP_EOCHUNK;
	}
	return (*ip++);
}

Value VM::readConstant() {
	return chunk->values->at(nextByte());
}

size_t VM::readLong() {
	size_t constant = 0;
	for (int i = 0; i < JAX_CHUNK_CONST_LONG_SZ; i++) {
		constant ^= (((size_t)nextByte()) << (i * JAX_CHUNK_INST_SIZE));
	}
	return constant;
}

Value VM::readConstantLong() {
	return chunk->values->at(readLong());
}

void VM::stackPush(Value v) {
	stack->push_back(v);
}

Value VM::stackPop() {
	Value v = stack->back();
	stack->pop_back();
	return v;
}

Value VM::stackTop() {
	return stack->back();
}

bool VM::stackEmpty() {
	return stack->empty();
}

void VM::addObject(Object* o) {
	o->retag(objects);
}

// interpreter
void VM::loadChunk(Chunk* newchunk) {
	chunk = newchunk;
	ip = chunk->code->begin();

#ifdef DEBUG_TRACE_COMPILE
	printf("-- Chunk Code --\n");
	debugChunkCode(chunk);
	printf("\n-- Chunk Values --\n");
	debugChunkValues(chunk);
	printf("\n\n");
#endif
}

void VM::defineGlobal(Value glob) {
	Object* o = glob.val._obj;
	StringObject* global = (StringObject*) o;

	Value val = stackTop();
	(*globals)[global] = val;
	stackPop();
};

InterpretResult VM::readGlobal(Value glob) {
	Object* o = glob.val._obj;
	StringObject* global = (StringObject*) o;

	if (globals->find(global) == globals->end()) {
		std::string s = *global->str;
		runtimeError("Identifier '%s' not found", s.c_str());
		return INTERPRET_RUNTIME_ERROR;
	}
	stackPush((*globals)[global]);
	return INTERPRET_OK;
};

InterpretResult VM::setGlobal(Value glob) {
	Object* o = glob.val._obj;
	StringObject* global = (StringObject*) o;

	if (globals->find(global) == globals->end()) {
		std::string s = *global->str;
		runtimeError("Identifier '%s' not found", s.c_str());
		return INTERPRET_RUNTIME_ERROR;
	}

	Value val = stackTop();
	(*globals)[global] = val;
	return INTERPRET_OK;
};

void VM::readLocal(size_t loc) {
	stackPush(stack->at(loc));
};

void VM::setLocal(size_t loc) {
	(*stack)[loc] = stackTop();
};

InterpretResult VM::interpret() {

#define EXIT_WITH_ERROR(e) \
	do {\
		runtimeError(e);\
		return INTERPRET_RUNTIME_ERROR;\
	} while (false)

#define VM_BIN_OP(op) \
	do { \
    	Value b = stackPop(), a = stackPop();\
		Value v = a.op(b); \
		if (v.type != VALUE_ERROR) stackPush(v);\
		else EXIT_WITH_ERROR("Invalid Operation");\
    } while (false)

#define VM_UNARY_OP(op) \
	do { \
		Value v = (stackPop().op()); \
		if (v.type != VALUE_ERROR) stackPush(v); \
		else EXIT_WITH_ERROR("Invalid Operation"); \
	} while (false);

	for (;;) {
#ifdef DEBUG_TRACE_EXECUTION
		debugInst(chunk, (size_t)(ip - chunk->code->begin()));
		printf("ST -> ");
		for (Value v : *stack) {
			v.printDef();
			printf("; ");
		}
		printf("\n");
#endif

		InstCode instruction = nextByte();
		Value val;
		size_t jump;
		InterpretResult res;
		switch (instruction) {
			case OP_CONSTANT:
				val = readConstant();
				stackPush(val);
				break;
			case OP_CONSTANT_LONG:
				val = readConstantLong();
				stackPush(val);
				break;
			case OP_NEGATE: VM_UNARY_OP(operator-); break;
			case OP_LNOT: VM_UNARY_OP(operator!); break;
			case OP_TRUE: stackPush(Value(true)); break;
			case OP_FALSE: stackPush(Value(false)); break;
			case OP_NIL: stackPush(Value()); break;
			case OP_ADD: VM_BIN_OP(operator+); break;
			case OP_SUB: VM_BIN_OP(operator-); break;
			case OP_MUL: VM_BIN_OP(operator*); break;
			case OP_DIV: VM_BIN_OP(operator/); break;
			case OP_EQUAL: VM_BIN_OP(operator==); break;
			case OP_LESS: VM_BIN_OP(operator<); break;
			case OP_GREATER: VM_BIN_OP(operator>); break;
			case OP_PRINT: 
				if (stackEmpty()) EXIT_WITH_ERROR("<E> Empty Stack on Print");
				val = stackPop();
				val.printVal();
				printf("\n");
				break;
			case OP_POP: stackPop(); break;
			case OP_DEFGLOB:
				defineGlobal(readConstant());
				break;
			case OP_DEFGLOB_LONG:
				defineGlobal(readConstantLong());
				break;
			case OP_GETGLOB:
				res = readGlobal(readConstant());
				if (res != INTERPRET_OK) return res;
				break;
			case OP_GETGLOB_LONG:
				res = readGlobal(readConstantLong());
				if (res != INTERPRET_OK) return res;
				break;
			case OP_SETGLOB:
				res = setGlobal(readConstant());
				if (res != INTERPRET_OK) return res;
				break;
			case OP_SETGLOB_LONG:
				res = setGlobal(readConstantLong());
				if (res != INTERPRET_OK) return res;
				break;
			case OP_GETLOCAL:
				readLocal(nextByte());
				break;
			case OP_GETLOCAL_LONG:
				readLocal(readLong());
				break;
			case OP_SETLOCAL:
				setLocal(nextByte());
				break;
			case OP_SETLOCAL_LONG:
				setLocal(readLong());
				break;
			case OP_JMP:
				jump = readLong();
				ip += jump;
				break;
			case OP_J_TRUE:
				jump = readLong();
				if (stackTop().truthValue()) ip += jump;
				break;
			case OP_J_FALSE:
				jump = readLong();
				if (!(stackTop().truthValue())) ip += jump;
				break;
			case OP_J_NEG:
				jump = readLong();
				ip -= jump;
				break;
			case OP_RETURN:
				return INTERPRET_OK;
		}
	}
	
	return INTERPRET_OK;

#undef VM_BIN_OP
#undef EXIT_WITH_ERROR
}

InterpretResult VM::interpret(std::string source) {

	InterpretResult status = INTERPRET_OK;
	Chunk *chunk = new Chunk();
	int result = parser->compile(source, chunk);
	
	if (result == 0) {
		loadChunk(chunk);
		status = interpret();
	} else {
		status = INTERPRET_COMPILE_ERROR;
	}

	delete chunk;
	return status;
}

void VM::runtimeError(const char* format, ...) {
	va_list args;
	va_start(args, format);
	vfprintf(stderr, format, args);
	va_end(args);
	fputs("\n", stderr);

	size_t instruction = ip - chunk->code->begin() - 1;
	size_t line = chunk->getLineNo(instruction);
	fprintf(stderr, "[Line %d] in script\n", line);
}