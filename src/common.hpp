#ifndef birb_common_h
#define birb_common_h

#include <cstddef>
#include <cstdint>
#include <cstdio>

constexpr size_t SZ_NOTFOUND = SIZE_MAX;
constexpr int LOCAL_UNINT = -1;

typedef enum {
	FNTYPE_FN,
	FNTYPE_METHOD,
	FNTYPE_INIT,
	FNTYPE_SCRIPT,
} FunctionType;

typedef enum {
	INTERPRET_OK,
	INTERPRET_COMPILE_ERROR,
	INTERPRET_RUNTIME_ERROR
} InterpretResult;

#define DEBUG_TRACE_EXECUTION
#define DEBUG_TRACE_COMPILE
//#define DEBUG_GC_FORCE
//#define DEBUG_GC

#endif