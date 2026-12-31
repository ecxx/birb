#ifndef birb_value_h
#define birb_value_h

#include <functional>

#include "common.hpp"

struct Object;

typedef enum {
	VALUE_ERROR,
	VALUE_NIL,
	VALUE_INT,
	VALUE_DOUBLE,
	VALUE_BOOL,
	VALUE_OBJECT,
} ValueType;

struct Value {
	ValueType type = VALUE_NIL;
	union {
		long long _int;
		double _flt;
		bool _bool;
		Object* _obj;
		const char* _err;
	} val;

	Value();
	Value(ValueType t);

	static Value ofInt(long long i);
	static Value ofFloat(double f);
	static Value ofBool(bool b);
	static Value ofObject(Object* o);
	static Value error(const char* message);

	void printDef(FILE* fd = stdout);
	void printVal(FILE* fd = stdout);

	bool operator==(Value other);
	bool operator==(const Value& other) const;

	bool truthValue();
	bool isZero();
	bool isIntegral();
	bool isNumber();
	long long integerValue();
	double floatValue();

	size_t hash() const;

	Value opMinus();
	Value opLogicNot();
	Value opBinaryNot();

#define BINARY_OP_HEADERS(f)\
	Value f(long long other);\
	Value f(double other);\
	Value f(bool other);\
	Value f(Value other);

	BINARY_OP_HEADERS(opPlus)
	BINARY_OP_HEADERS(opMinus)
	BINARY_OP_HEADERS(opTimes)
	Value opDivide(Value other);

	BINARY_OP_HEADERS(opEquals)
	BINARY_OP_HEADERS(opLess)
	BINARY_OP_HEADERS(opGreater)
	Value opRemainder(Value other);

	Value opBinaryAnd(Value other);
	Value opBinaryOr(Value other);
	Value opBinaryXor(Value other);
	Value opLShift(Value other);
	Value opRShift(Value other);

#undef BINARY_OP_HEADERS

};

template<> struct std::hash<Value> {
	std::size_t operator()(Value const& s) const noexcept;
};

static const Value ERROR_VALUE = Value::error("Invalid Operation");

#endif