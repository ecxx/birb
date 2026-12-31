#ifndef birb_vm_h
#define birb_vm_h

#include <map>
#include <string>
#include <unordered_map>
#include <vector>

#include "common.hpp"
#include "opcode.hpp"
#include "value.hpp"

#define BIRB_VM_FRAME_INI 1024
#define BIRB_VM_FRAME_MAX 2048

struct GC;
struct ClassObject;
struct ClosureObject;
struct NativeObject;
struct Parser;
struct StringObject;
struct UpvalueObject;

typedef enum {
	INTERPRET_OK,
	INTERPRET_COMPILE_ERROR,
	INTERPRET_RUNTIME_ERROR
} InterpretResult;

struct Frame {

	ClosureObject* closure;
	std::vector<InstCode>::iterator ip;
	size_t slots;

};

struct BirbVM {

	std::vector<Frame> frames;

	Parser* parser;
	std::unordered_map<StringObject*, Value> globals {};
	std::map<size_t, UpvalueObject*> upvalues {};
	GC* gc;

	StringObject* S_INIT;
	
	std::vector<Value> stack {};

	BirbVM();
	~BirbVM();

	InstCode nextByte();
	size_t readVarOp();
	size_t readFixedOp();
	Value readConstant();

	void ipInc(size_t count);
	void ipDec(size_t count);

	InterpretResult interpret(std::string source);

	InterpretResult interpret();

	void stackPush(Value v);
	Value stackPop();
	Value stackTop();
	bool stackEmpty();

	void defineGlobal(Value glob);
	InterpretResult readGlobal(Value glob);
	InterpretResult setGlobal(Value glob);
	void readLocal(size_t loc);
	void setLocal(size_t loc);
	void readUpvalue(size_t loc);
	void setUpvalue(size_t loc);
	InterpretResult readProperty(Value prop);
	InterpretResult setProperty(Value prop);
	InterpretResult readSuperProperty(Value prop);

	UpvalueObject* captureUpvalue(size_t stackSlot);
	void closeUpvalue(size_t start);
	void closeUpvaluesAbove(size_t minimum);

	InterpretResult callClosure(ClosureObject* f, int argc);
	InterpretResult tailClosure(ClosureObject* f, int argc);

	InterpretResult call(ClosureObject* f, int argc, bool isTailCall);
	InterpretResult callNative(NativeObject* n, int argc);
	InterpretResult callClass(ClassObject* c, int argc, bool isTailCall);

	InterpretResult callVal(Value v, int argc, bool isTailCall);

	InterpretResult invokeFromClass(ClassObject* cls, StringObject* name, int argc, bool isTailCall);
	InterpretResult invoke(Value prop, int argc, bool isTailCall);
	InterpretResult invokeSuper(Value prop, int argc, bool isTailCall);

	void registerNative(NativeObject* object);

	void runtimeError(const char* format, ...);
	void resetStack();

};

#endif