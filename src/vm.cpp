#include "vm.hpp"

#include "array.hpp"
#include "builtin.hpp"
#include "chunk.hpp"
#include "class.hpp"
#include "closure.hpp"
#include "debug.hpp"
#include "function.hpp"
#include "gc.hpp"
#include "native.hpp"
#include "nativeclass.hpp"
#include "parser.hpp"
#include "string.hpp"

// allocator and deallocator
BirbVM::BirbVM() {
	frames.reserve(BIRB_VM_FRAME_INI);
	parser = new Parser();
	gc = new GC(this, &Object::objects);
	std::string init = "init";
	S_INIT = StringObject::intern(init.begin(), init.end());

	birbPopulateBuiltins(this);
}

BirbVM::~BirbVM() {
	delete parser;
	delete gc;
}

// helper functions
InstCode BirbVM::nextByte() {
	Frame *f = &frames.back();
	if (f->ip==f->closure->function->chunk.code.end()) {
		return OP_EOCHUNK;
	}
	return (*(f->ip++));
}

size_t BirbVM::readVarOp() {
	size_t constant = 0;
	int i = 0;
	while (true) {
		size_t code = nextByte();
		constant ^= (code&127) << (7 * i++);
		if ((code&128) == 0) break;
	}
	return constant;
}

size_t BirbVM::readFixedOp() {
	size_t constant = 0;
	for (int i = 0; i < BIRB_FIXED_OP_SIZE; i++) {
		constant ^= (((size_t)nextByte()) << (i * BIRB_INST_SIZE));
	}
	return constant;
}

Value BirbVM::readConstant() {
	Frame *f = &frames.back();
	return f->closure->function->chunk.values[readVarOp()];
}

void BirbVM::ipInc(size_t count) {
	Frame *f = &frames.back();
	f->ip += count;
}

void BirbVM::ipDec(size_t count) {
	Frame *f = &frames.back();
	f->ip -= count;
}

void BirbVM::stackPush(Value v) {
	stack.push_back(v);
}

Value BirbVM::stackPop() {
	Value v = stack.back();
	stack.pop_back();
	return v;
}

Value BirbVM::stackTop() {
	return stack.back();
}

bool BirbVM::stackEmpty() {
	return stack.empty();
}

void BirbVM::defineGlobal(Value glob) {
	Object* o = glob.val._obj;
	StringObject* global = (StringObject*) o;

	Value val = stackTop();
	globals[global] = val;
	stackPop();
}

InterpretResult BirbVM::readGlobal(Value glob) {
	Object* o = glob.val._obj;
	StringObject* global = (StringObject*) o;

	if (globals.find(global) == globals.end()) {
		std::string s = global->str;
		runtimeError("Identifier '%s' not found", s.c_str());
		return INTERPRET_RUNTIME_ERROR;
	}
	stackPush(globals[global]);
	return INTERPRET_OK;
}

InterpretResult BirbVM::setGlobal(Value glob) {
	Object* o = glob.val._obj;
	StringObject* global = (StringObject*) o;

	if (globals.find(global) == globals.end()) {
		std::string s = global->str;
		runtimeError("Identifier '%s' not found", s.c_str());
		return INTERPRET_RUNTIME_ERROR;
	}

	Value val = stackTop();
	globals[global] = val;
	return INTERPRET_OK;
}

void BirbVM::readLocal(size_t loc) {
	Frame *f = &frames.back();
	stackPush(stack.at(f->slots + loc));
}

void BirbVM::setLocal(size_t loc) {
	Frame *f = &frames.back();
	stack[f->slots + loc] = stackTop();
}

void BirbVM::readUpvalue(size_t loc) {
	Frame *f = &frames.back();
	UpvalueObject *u = f->closure->upvalues[loc];
	if (u->value != nullptr) {
		stackPush(*u->value);
	} else {
		stackPush(stack.at(u->stackSlot));
	}
}

void BirbVM::setUpvalue(size_t loc) {
	Frame *f = &frames.back();
	UpvalueObject *u = f->closure->upvalues[loc];
	if (u->value != nullptr) {
		*u->value = stackTop();
	} else {
		stack[u->stackSlot] = stackTop();
	}
}

InterpretResult BirbVM::readProperty(Value prop) {
	Object* o = prop.val._obj;
	StringObject* property = (StringObject*) o;

	Value target = stackTop(); stackPop();
	if (target.type != VALUE_OBJECT) {
		runtimeError("Invalid target of '.' operator.");
		return INTERPRET_RUNTIME_ERROR;
	}

	Value res = target.val._obj->bindProperty(prop);
	if (res.type == VALUE_ERROR) {
		runtimeError(res.val._err, property->toString());
		return INTERPRET_RUNTIME_ERROR;
	}

	stackPush(res);
	return INTERPRET_OK;
}

InterpretResult BirbVM::setProperty(Value prop) {
	Object* o = prop.val._obj;
	StringObject* property = (StringObject*) o;

	Value val = stackTop(); stackPop();

	Value target = stackTop(); stackPop();
	if (target.type != VALUE_OBJECT) {
		runtimeError("Invalid target of '.' operator.");
		return INTERPRET_RUNTIME_ERROR;
	}

	Value res = target.val._obj->opPropertySet(prop, val);
	if (res.type == VALUE_ERROR) {
		runtimeError(res.val._err, property->toString());
		return INTERPRET_RUNTIME_ERROR;
	}

	stackPush(res);
	return INTERPRET_OK;
}

InterpretResult BirbVM::readSuperProperty(Value prop) {
	Object* o = prop.val._obj;
	StringObject* property = (StringObject*) o;
	ClassObject* superClass = (ClassObject*) stackTop().val._obj; stackPop();
	Object* inst = stackTop().val._obj; stackPop();

	if (property == S_INIT && superClass->init != VALUE_NIL) {
		if (superClass->init.type == VALUE_OBJECT)
			stackPush(superClass->init.val._obj->bind(inst));
		else stackPush(superClass->init);
		return INTERPRET_OK;
	}

	auto met = superClass->methods.find(property);
	if (met != superClass->methods.end()) {
		if (met->second.type == VALUE_OBJECT)
			stackPush((met->second).val._obj->bind(inst));
		else stackPush(met->second);
		return INTERPRET_OK;
	}
	runtimeError("Undefined property %s.", property->toString());
	return INTERPRET_RUNTIME_ERROR;
}

InterpretResult BirbVM::readIndex() {
	Value key = stackTop(); stackPop();
	Value target = stackTop(); stackPop();
	
	if (target.type != VALUE_OBJECT) {
		runtimeError("Invalid target of '[]' operator.");
		return INTERPRET_RUNTIME_ERROR;
	}

	Value res = target.val._obj->opIndex(key);
	if (res.type == VALUE_ERROR) {
		runtimeError("%s", res.val._err);
		return INTERPRET_RUNTIME_ERROR;
	}

	stackPush(res);
	return INTERPRET_OK;
}

InterpretResult BirbVM::setIndex() {
	Value value = stackTop(); stackPop();
	Value key = stackTop(); stackPop();
	Value target = stackTop(); stackPop();
	
	if (target.type != VALUE_OBJECT) {
		runtimeError("Invalid target of '[]' operator.");
		return INTERPRET_RUNTIME_ERROR;
	}

	Value res = target.val._obj->opIndexSet(key,value);
	if (res.type == VALUE_ERROR) {
		runtimeError("%s", res.val._err);
		return INTERPRET_RUNTIME_ERROR;
	}

	stackPush(res);
	return INTERPRET_OK;
}

UpvalueObject* BirbVM::captureUpvalue(size_t stackSlot) {
	if (upvalues.find(stackSlot) == upvalues.end()) {
		UpvalueObject* uv = new UpvalueObject(stackSlot);
		upvalues[stackSlot] = uv;
	}
	return upvalues[stackSlot];
}

void BirbVM::closeUpvalue(size_t stackSlot) {
	if (upvalues.find(stackSlot) != upvalues.end()) {
		UpvalueObject* uv = upvalues[stackSlot];
		uv->close(stack.at(uv->stackSlot));
		upvalues.erase(stackSlot);
	}
}

void BirbVM::closeUpvaluesAbove(size_t minimum) {
	std::vector<size_t> toErase;
	std::map<size_t, UpvalueObject*>::reverse_iterator rit = upvalues.rbegin();
	while (rit != upvalues.rend() && (*rit).first >= minimum) {
		(*rit).second->close(stack.at((*rit).second->stackSlot));
		toErase.push_back((*rit).first);
		rit++;
	}
	for (size_t t : toErase) upvalues.erase(t);
}

InterpretResult BirbVM::callClosure(ClosureObject* cl, int argc) {
	if (frames.size() == BIRB_VM_FRAME_MAX) {
		runtimeError("Stack Overflow.");
		return INTERPRET_RUNTIME_ERROR;
	}
	frames.push_back({cl, cl->function->chunk.code.begin(), stack.size()-argc-1});
	return INTERPRET_OK;
}

InterpretResult BirbVM::tailClosure(ClosureObject* cl, int argc) {
	Frame *f = &frames.back();
	size_t slot = f->slots;
	size_t newslot = stack.size()-argc-1;

	closeUpvaluesAbove(f->slots);

	for (int i = 0; i <= argc; i++) {
		stack[slot+i] = stack[newslot+i];
	}
	while (stack.size() > f->slots+argc+1) stack.pop_back();
	
	f->closure = cl;
	f->ip = cl->function->chunk.code.begin();

	return INTERPRET_OK;
}

InterpretResult BirbVM::call(ClosureObject* f, int argc, bool isTailCall) {
	FunctionObject* fn = f->function;
	if (fn->arity != argc) {
		if (fn->className != nullptr) {
			runtimeError("Function <%s.%s> expected %d arguments but got %d.", 
				fn->className->toString(), fn->name->toString(), fn->arity, argc);
		} else if (fn->name != nullptr) {
			runtimeError("Function <%s> expected %d arguments but got %d.", 
				fn->name->toString(), fn->arity, argc);
		} else {
			runtimeError("Function expected %d arguments but got %d.", 
				fn->arity, argc);
		}
		return INTERPRET_RUNTIME_ERROR;
	}

	if (isTailCall) {
		return tailClosure(f, argc);
	} else {
		return callClosure(f, argc);
	}
}

InterpretResult BirbVM::callNative(NativeObject* fn, int argc) {
	if (fn->arity != -1 && fn->arity != argc) {
		if (!fn->name.empty()) {
			runtimeError("Function <%s> expected %d arguments but got %d.", 
				fn->name.c_str(), fn->arity, argc);
		} else {
			runtimeError("Function expected %d arguments but got %d.", 
				fn->arity, argc);
		}
		return INTERPRET_RUNTIME_ERROR;
	}
	size_t callee = stack.size() - argc - 1;

	NativeFrame frame(this, argc, callee);
	if (fn->function(frame, fn->userdata)) {
		if (frame.result.type == VALUE_ERROR) runtimeError("%s", frame.result.val._err);
		return INTERPRET_RUNTIME_ERROR;
	}

	Value result = frame.result;
	stack.resize(callee);
	stackPush(result);
	return INTERPRET_OK;
}

InterpretResult BirbVM::callClass(ClassObject* cls, int argc, bool isTailCall) {
	size_t callee = stack.size() - argc - 1;
	Object* inst = cls->allocator ? cls->allocator(cls) : new InstanceObject(cls);
	if (inst == nullptr) return INTERPRET_RUNTIME_ERROR;
	stack[callee] = Value::ofObject(inst);

	if (cls->init.type == VALUE_OBJECT) {
		switch (cls->init.val._obj->type) {
			case OBJ_NATIVE: {
				InterpretResult res = callVal(cls->init, argc, isTailCall);
				stackPop(); stackPush(Value::ofObject(inst));
				return res;
			}
			case OBJ_CLOSURE:
				return callVal(cls->init, argc, isTailCall);
			default:
				runtimeError("Class <%s> has an invalid initialiser type.", cls->name->toString());
				return INTERPRET_RUNTIME_ERROR;
		}
	} else if (cls->init.type != VALUE_NIL) {
		runtimeError("Class <%s> has an invalid initialiser type.", cls->name->toString());
		return INTERPRET_RUNTIME_ERROR;
	}
	
	if (argc != 0) {
		runtimeError("Class <%s> expected 0 arguments but got %d.", cls->name->toString(), argc);
		return INTERPRET_RUNTIME_ERROR;
	}
	return INTERPRET_OK;
}

InterpretResult BirbVM::callVal(Value v, int argc, bool isTailCall) {
	if (v.type == VALUE_OBJECT) {
		switch (v.val._obj->type) {
			case OBJ_CLOSURE:
				return call((ClosureObject*)v.val._obj, argc, isTailCall);
			case OBJ_NATIVE:
				return callNative((NativeObject*)v.val._obj, argc);
			case OBJ_CLASS: 
				return callClass((ClassObject*)v.val._obj, argc, isTailCall);
			case OBJ_BOUND_METHOD: {
				BoundMethodObject* met = (BoundMethodObject*) v.val._obj;
				stack[stack.size() - argc - 1] = Value::ofObject(met->target);
				return call(met->method, argc, isTailCall);
			}
			case OBJ_BOUND_NATIVE: {
				BoundNativeObject* met = (BoundNativeObject*) v.val._obj;
				stack[stack.size() - argc - 1] = Value::ofObject(met->target);
				return callNative(met->method, argc);
			}
			default: break;
		}
	}
	runtimeError("Attempted a call on a non-callable value.");
	return INTERPRET_RUNTIME_ERROR;
}

InterpretResult BirbVM::invoke(Value prop, int argc, bool isTailCall) {
	Object* o = prop.val._obj;
	StringObject* property = (StringObject*) o;

	Value target = stack[stack.size() - argc - 1]; 
	if (target.type != VALUE_OBJECT) {
		runtimeError("Invalid target of '.' operator.");
		return INTERPRET_RUNTIME_ERROR;
	}

	Value res = target.val._obj->opProperty(prop);
	if (res.type == VALUE_ERROR) {
		runtimeError(res.val._err, property->toString());
		return INTERPRET_RUNTIME_ERROR;
	}

	return callVal(res, argc, isTailCall);
}

InterpretResult BirbVM::invokeSuper(Value prop, int argc, bool isTailCall) {
	Object* o = prop.val._obj;
	StringObject* property = (StringObject*) o;
	ClassObject* superClass = (ClassObject*) stackTop().val._obj; stackPop();

	if (property == S_INIT && superClass->init != VALUE_NIL) {
		return callVal(superClass->init, argc, isTailCall);
	}

	auto met = superClass->methods.find(property);
	if (met == superClass->methods.end()) {
		runtimeError("Undefined property %s.", property->toString());
		return INTERPRET_RUNTIME_ERROR;
	}
	return callVal(met->second, argc, isTailCall);
}

InterpretResult BirbVM::buildArray(size_t argc) {
	size_t arg0 = stack.size() - argc;
	ArrayObject* arr = new ArrayObject(C_ARRAY, argc);

	for (size_t i = 0; i < argc; i++) {
		arr->array[i] = stack[arg0 + i];
	}

	stack.resize(arg0);
	stackPush(Value::ofObject(arr));
	return INTERPRET_OK;
}

InterpretResult BirbVM::interpret() {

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
		else EXIT_WITH_ERROR(v.val._err);\
    } while (false)

#define VM_UNARY_OP(op) \
	do { \
		Value v = (stackPop().op()); \
		if (v.type != VALUE_ERROR) stackPush(v); \
		else EXIT_WITH_ERROR(v.val._err); \
	} while (false);

	for (;;) {

		gc->checkCollect();

#ifdef DEBUG_TRACE_EXECUTION
		Frame *f = &frames.back();
		debugInst(&f->closure->function->chunk, (size_t)(f->ip - f->closure->function->chunk.code.begin()));
		fprintf(stderr, "ST -> ");
		for (Value v : stack) {
			v.printDef(stderr);
			fprintf(stderr, "; ");
		}
		fprintf(stderr, "\n");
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
			case OP_NEGATE: VM_UNARY_OP(opMinus); break;
			case OP_LNOT: VM_UNARY_OP(opLogicNot); break;
			case OP_BNOT: VM_UNARY_OP(opBinaryNot); break;
			case OP_TRUE: stackPush(Value::ofBool(true)); break;
			case OP_FALSE: stackPush(Value::ofBool(false)); break;
			case OP_NIL: stackPush(Value()); break;
			case OP_ADD: VM_BIN_OP(opPlus); break;
			case OP_SUB: VM_BIN_OP(opMinus); break;
			case OP_MUL: VM_BIN_OP(opTimes); break;
			case OP_DIV: VM_BIN_OP(opDivide); break;
			case OP_MOD: VM_BIN_OP(opRemainder); break;
			case OP_BIN_AND: VM_BIN_OP(opBinaryAnd); break;
			case OP_BIN_OR: VM_BIN_OP(opBinaryOr); break;
			case OP_BIN_XOR: VM_BIN_OP(opBinaryXor); break;
			case OP_LSHIFT: VM_BIN_OP(opLShift); break;
			case OP_RSHIFT: VM_BIN_OP(opRShift); break;
			case OP_EQUAL: VM_BIN_OP(opEquals); break;
			case OP_LESS: VM_BIN_OP(opLess); break;
			case OP_GREATER: VM_BIN_OP(opGreater); break;
			case OP_PRINT: 
				if (stackEmpty()) EXIT_WITH_ERROR("<E> Empty Stack on Print");
				val = stackPop();
				val.printVal();
				printf("\n");
				break;
			case OP_POP: stackPop(); break;
			case OP_DUP: stackPush(stackTop()); break;
			case OP_DUP2: {
				Value b = stackTop();
				Value a = stack[stack.size() - 2];
				stackPush(a);
				stackPush(b);
				break;
			}
			case OP_DEFGLOB:
				defineGlobal(readConstant());
				break;
			case OP_GETGLOB:
				res = readGlobal(readConstant());
				if (res != INTERPRET_OK) return res;
				break;
			case OP_SETGLOB:
				res = setGlobal(readConstant());
				if (res != INTERPRET_OK) return res;
				break;
			case OP_GETLOCAL:
				readLocal(readVarOp());
				break;
			case OP_SETLOCAL:
				setLocal(readVarOp());
				break;
			case OP_GETUPV:
				readUpvalue(readVarOp());
				break;
			case OP_SETUPV:
				setUpvalue(readVarOp());
				break;
			case OP_GETPROP:
				res = readProperty(readConstant());
				if (res != INTERPRET_OK) return res;
				break;
			case OP_SETPROP:
				res = setProperty(readConstant());
				if (res != INTERPRET_OK) return res;
				break;
			case OP_GETINDEX:
				res = readIndex();
				if (res != INTERPRET_OK) return res;
				break;
			case OP_SETINDEX:
				res = setIndex();
				if (res != INTERPRET_OK) return res;
				break;
			case OP_JMP:
				jump = readFixedOp();
				ipInc(jump);
				break;
			case OP_J_TRUE:
				jump = readFixedOp();
				if (stackTop().truthValue()) ipInc(jump);
				break;
			case OP_J_FALSE:
				jump = readFixedOp();
				if (!(stackTop().truthValue())) ipInc(jump);
				break;
			case OP_J_NEG:
				jump = readFixedOp();
				ipDec(jump);
				break;
			case OP_CALL:
				jump = nextByte();
				val = stack.at(stack.size() - 1 - jump);
				res = callVal(val, jump, false);
				if (res != INTERPRET_OK) return res;
				break;
			case OP_TAIL:
				jump = nextByte();
				val = stack.at(stack.size() - 1 - jump);
				res = callVal(val, jump, true);
				if (res != INTERPRET_OK) return res;
				break;
			case OP_CLOSURE: {
				FunctionObject* ob = (FunctionObject*) readConstant().val._obj;
				ClosureObject* cl = new ClosureObject(ob);
				for (size_t i = 0; i < ob->upvalueCount; i++) {
					InstCode encs = nextByte();
					size_t index = readVarOp();
					if (encs & 1) {
						cl->upvalues[i] = captureUpvalue(frames.back().slots + index);
					} else {
						cl->upvalues[i] = frames.back().closure->upvalues[index];
					}
				}
				stackPush(Value::ofObject(cl));
				break;
			}
			case OP_CLOSE_UPVALUE:
				closeUpvalue(stack.size()-1);
				stackPop();
				break;
			case OP_CLASS: {
				StringObject* name = (StringObject*) readConstant().val._obj;
				ClassObject* cls = new ClassObject(name);
				stackPush(Value::ofObject(cls));
				break;
			}
			case OP_INHERIT: {
				ClassObject* cls = (ClassObject*) stackTop().val._obj;
				Value super = stack[stack.size() - 2];
				if (super.type != VALUE_OBJECT || super.val._obj->type != OBJ_CLASS) {
					runtimeError("Attempted inheritance of non-class value");
					return INTERPRET_RUNTIME_ERROR;
				}
				ClassObject* sup = (ClassObject*) super.val._obj;
				if (sup == cls) {
					runtimeError("Self-inheritance is not allowed");
					return INTERPRET_RUNTIME_ERROR;
				}
				for (auto &[n, v] : sup->methods) cls->methods[n] = v;
				cls->allocator = sup->allocator;
				cls->init = sup->init;
				stackPop(); break;
			}
			case OP_METHOD: {
				StringObject* name = (StringObject*) readConstant().val._obj;
				ClassObject* cls = (ClassObject*) stack[stack.size() - 2].val._obj;
				Value method = stackTop();
				if (name == S_INIT) cls->init = method;
				else cls->methods[name] = method;
				stackPop();
				break;
			}
			case OP_INVOKE:
				val = readConstant();
				jump = nextByte();
				res = invoke(val, jump, false);
				if (res != INTERPRET_OK) return res;
				break;
			case OP_INVOKE_TAIL:
				val = readConstant();
				jump = nextByte();
				res = invoke(val, jump, true);
				if (res != INTERPRET_OK) return res;
				break;
			case OP_INVOKE_SUPER:
				val = readConstant();
				jump = nextByte();
				res = invokeSuper(val, jump, false);
				if (res != INTERPRET_OK) return res;
				break;
			case OP_INVOKE_SUPER_TAIL:
				val = readConstant();
				jump = nextByte();
				res = invokeSuper(val, jump, true);
				if (res != INTERPRET_OK) return res;
				break;
			case OP_GETSUPER:
				res = readSuperProperty(readConstant());
				if (res != INTERPRET_OK) return res;
				break;
			case OP_ARRAY:
				res = buildArray(readVarOp());
				if (res != INTERPRET_OK) return res;
				break;
			case OP_RETURN:
				val = stackPop();
				if (frames.size() == 1) {
					stackPop();
					frames.pop_back();
					return INTERPRET_OK;
				}
				closeUpvaluesAbove(frames.back().slots);
				while (stack.size() > frames.back().slots) stackPop();
				stackPush(val);
				frames.pop_back();
				break;
		}
	}
	
	return INTERPRET_OK;

#undef VM_BIN_OP
#undef VM_UNARY_OP
#undef EXIT_WITH_ERROR
}

InterpretResult BirbVM::interpret(std::string source) {

	FunctionObject* result = parser->compile(source);
	if (result == nullptr) return INTERPRET_COMPILE_ERROR;

	ClosureObject* closure = new ClosureObject(result);

	frames.push_back({
		closure,
		result->chunk.code.begin(),
		stack.size()
	});
	stackPush(Value::ofObject(result));

#ifdef DEBUG_TRACE_COMPILE
	fprintf(stderr, "-- Chunk Code --\n");
	debugChunkCode(&result->chunk);
	fprintf(stderr, "\n-- Chunk Values --\n");
	debugChunkValues(&result->chunk);
	fprintf(stderr, "\n\n");
#endif

	InterpretResult res = interpret();
	if (res != INTERPRET_OK) resetStack();
	return res;
}

void BirbVM::registerNative(NativeObject* object) {
	stackPush(Value::ofObject(object));
	defineGlobal(Value::ofObject(object->internedName()));
}

void BirbVM::registerNativeClass(ClassObject* cls) {
	stackPush(Value::ofObject(cls));
	defineGlobal(Value::ofObject(cls->name));
}

void BirbVM::runtimeError(const char* format, ...) {

	fprintf(stderr, "Runtime error occurred at:\n");

	for (Frame fi : frames) {
		FunctionObject* func = fi.closure->function;
		size_t instruction = fi.ip - func->chunk.code.begin() - 1;
		size_t line = func->chunk.getLineNo(instruction);

		fprintf(stderr, "[Line %zu] in ", line);
		if (func->type == FNTYPE_SCRIPT) {
			fprintf(stderr, "script\n");
		} else if (func->name == nullptr) {
			fprintf(stderr, "anonymous function\n");
		} else {
			fprintf(stderr, "fn <%s>\n", func->name->toString());
		}

	}

	va_list args;
	va_start(args, format);
	vfprintf(stderr, format, args);
	va_end(args);
	fputs("\n", stderr);

}

void BirbVM::resetStack() {
	closeUpvaluesAbove(0);
}