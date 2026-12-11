#ifndef jax_value_h
#define jax_value_h

#include "common.hpp"
#include "object.hpp"

typedef enum {
	VALUE_ERROR,
	VALUE_NULL,
	VALUE_INT,
	VALUE_DOUBLE,
	VALUE_BOOL,
	VALUE_OBJECT,
} ValueType;

struct Value {
	ValueType type = VALUE_NULL;
	union {
		long long _int;
		double _flt;
		bool _bool;
		Object* _obj;
	} val;

	Value();
	Value(ValueType t);
	Value(long long i);
	Value(double f);
	Value(bool b);
	Value(Object* o);

	void printDef();
	void printVal();

	bool truthValue();

	Value operator-();
	Value operator!();

#define BINARY_OP_HEADERS(f, fbool)\
	Value f(long long other);\
	Value f(double other);\
	Value fbool(bool other);\
	Value f(Object *other);\
	Value f(Value other);

	BINARY_OP_HEADERS(operator+, opPlus)
	BINARY_OP_HEADERS(operator-, opMinus)
	BINARY_OP_HEADERS(operator*, opTimes)
	BINARY_OP_HEADERS(operator/, opDivide)
	BINARY_OP_HEADERS(operator==, opEquals)
	BINARY_OP_HEADERS(operator<, opLess)
	BINARY_OP_HEADERS(operator>, opGreater)

};

static const Value ERROR_VALUE = Value(VALUE_ERROR);

#endif