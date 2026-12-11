#include "value.hpp"

Value::Value() {}

Value::Value(ValueType t) {
	type = t;
	val._int = 0; // default
}

Value::Value(long long i) {
	type = VALUE_INT;
	val._int = i;
}

Value::Value(double f) {
	type = VALUE_DOUBLE;
	val._flt = f;
}

Value::Value(bool b) {
	type = VALUE_BOOL;
	val._bool = b;
}

Value::Value(Object* o) {
	if (o->type == OBJ_ERROR) {
		type = VALUE_ERROR;
		delete o;
	} else {
		type = VALUE_OBJECT;
		val._obj = o;
	}
}

void Value::printDef() {
	switch (type) {
		case VALUE_DOUBLE:
			printf("Float [%f]", val._flt); break;
		case VALUE_INT:
			printf("Int [%d]", val._int); break;
		case VALUE_BOOL:
			printf("Bool [%s]", val._bool ? "True" : "False"); break;
		case VALUE_NULL:
			printf("nil []"); break;
		case VALUE_OBJECT:
			val._obj->printDef(); break;
	}
}

void Value::printVal() {
	switch (type) {
		case VALUE_DOUBLE:
			printf("%f", val._flt); break;
		case VALUE_INT:
			printf("%d", val._int); break;
		case VALUE_BOOL:
			printf("%s", val._bool ? "True" : "False"); break;
		case VALUE_NULL:
			printf("nil"); break;
		case VALUE_OBJECT:
			val._obj->printVal(); break;
	}
}

bool Value::truthValue() {
	switch (type) {
		case VALUE_DOUBLE:
			return (val._flt != 0.0);
		case VALUE_INT:
			return (val._int != 0);
		case VALUE_BOOL:
			return (val._bool);
		case VALUE_NULL:
			return false;
		default:
			return true;
	}
}

Value Value::operator-() {
	switch (type) {
		case VALUE_DOUBLE:
			return Value(-val._flt);
		case VALUE_INT:
			return Value(-val._int);
		default:\
			return ERROR_VALUE;\
	}
}

Value Value::operator!() {
	switch (type) {
		case VALUE_DOUBLE: return Value(val._flt == 0.0);
		case VALUE_INT: return Value(val._int == 0);
		case VALUE_BOOL: return Value(!val._bool);
		case VALUE_NULL: return Value(true);
		default:\
			return ERROR_VALUE;\
	}
}

#define VALUE_BIN_OP_INT(fn,op) \
Value Value::fn(long long other) {\
	switch (type) {\
		case VALUE_DOUBLE:\
			return Value(val._flt op (double)other);\
		case VALUE_INT:\
			return Value(val._int op other);\
		case VALUE_BOOL:\
			return Value(((long long)val._bool) op other);\
		default:\
			return ERROR_VALUE;\
	}\
}
#define VALUE_BIN_OP_FLT(fn,op) \
Value Value::fn(double other) {\
	switch (type) {\
		case VALUE_DOUBLE:\
			return Value(val._flt op other);\
		case VALUE_INT:\
			return Value(((double)val._int) op other);\
		case VALUE_BOOL:\
			return Value(((double)val._bool) op other);\
		default:\
			return ERROR_VALUE;\
	}\
}

#define VALUE_BIN_OP_BOOL(fn,op) \
Value Value::fn(bool other) {\
	switch (type) {\
		case VALUE_DOUBLE:\
			return Value(val._flt op (double)other);\
		case VALUE_INT:\
			return Value(val._int op (long long)other);\
		case VALUE_BOOL:\
			return Value((bool)(val._bool op other));\
		default:\
			return ERROR_VALUE;\
	}\
}

#define VALUE_BIN_OP_OBJECT(fn,op) \
Value Value::fn(Object *other) {\
	switch (type) {\
		case VALUE_OBJECT:\
			return Value((*val._obj) op other);\
		default:\
			return ERROR_VALUE;\
	}\
}

#define VALUE_BIN_OP_CON(fn, fbool, op) \
Value Value::fn(Value other) {\
	switch (other.type) {\
		case VALUE_DOUBLE:\
			return fn(other.val._flt);\
		case VALUE_INT:\
			return fn(other.val._int);\
		case VALUE_BOOL:\
			return fbool(other.val._bool);\
		case VALUE_OBJECT:\
			return fn(other.val._obj);\
		default:\
			return ERROR_VALUE;\
	}\
}\

#define VALUE_BIN_OP(fn, fbool, op)\
VALUE_BIN_OP_INT(fn, op)\
VALUE_BIN_OP_FLT(fn, op)\
VALUE_BIN_OP_BOOL(fbool, op)\
VALUE_BIN_OP_OBJECT(fn,op)\
VALUE_BIN_OP_CON(fn, fbool, op)

VALUE_BIN_OP(operator+, opPlus, +)
VALUE_BIN_OP(operator-, opMinus, -)
VALUE_BIN_OP(operator*, opTimes, *)
VALUE_BIN_OP(operator/, opDivide, /)
VALUE_BIN_OP(operator==, opEquals, ==)
VALUE_BIN_OP(operator<, opLess, <)
VALUE_BIN_OP(operator>, opGreater, >)

#undef VALUE_BIN_OP_INT
#undef VALUE_BIN_OP_FLT
#undef VALUE_BIN_OP