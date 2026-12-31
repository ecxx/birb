#include <type_traits>

#include "value.hpp"

#include "literal.hpp"
#include "object.hpp"

namespace {

	template<typename T>
	Value buildValue(T x) {
		if constexpr (std::is_same_v<T, long long>) return Value::ofInt(x);
		else if constexpr (std::is_same_v<T, double>) return Value::ofFloat(x);
		else if constexpr (std::is_same_v<T, bool>) return Value::ofBool(x);
		else static_assert(sizeof(T) == 0, "buildValue: unsupported type");
	}

}

Value::Value() {
	type = VALUE_NIL;
	val._int = 0;
}

Value::Value(ValueType t) {
	type = t;
	val._int = 0; // default
}

Value Value::ofInt(long long i) {
	Value val = Value(VALUE_INT);
	val.val._int = i;
	return val;
}

Value Value::ofFloat(double f) {
	Value val = Value(VALUE_DOUBLE);
	val.val._flt = f;
	return val;
}

Value Value::ofBool(bool b) {
	Value val = Value(VALUE_BOOL);
	val.val._bool = b;
	return val;
}

Value Value::ofObject(Object* o) {
	Value val = Value(VALUE_OBJECT);
	val.val._obj = o;
	return val;
}

Value Value::error(const char* message) {
	Value val = Value(VALUE_ERROR);
	val.val._err = message;
	return val;
}

void Value::printDef(FILE* fd) {
	switch (type) {
		case VALUE_DOUBLE:
			fprintf(fd, "Float [%f]", val._flt); break;
		case VALUE_INT:
			fprintf(fd, "Int [%lld]", val._int); break;
		case VALUE_BOOL:
			fprintf(fd, "Bool [%s]", val._bool ? "True" : "False"); break;
		case VALUE_NIL:
			fprintf(fd, "nil []"); break;
		case VALUE_OBJECT:
			val._obj->printDef(fd); break;
		case VALUE_ERROR:
			fprintf(fd, "<Invalid Value>"); break; // unreachable
	}
}

void Value::printVal(FILE* fd) {
	switch (type) {
		case VALUE_DOUBLE:
			fprintf(fd, "%f", val._flt); break;
		case VALUE_INT:
			fprintf(fd, "%lld", val._int); break;
		case VALUE_BOOL:
			fprintf(fd, "%s", val._bool ? "True" : "False"); break;
		case VALUE_NIL:
			fprintf(fd, "nil"); break;
		case VALUE_OBJECT:
			val._obj->printVal(fd); break;
		case VALUE_ERROR:
			fprintf(fd, "<Invalid Value>"); break; // unreachable
	}
}

bool Value::operator==(Value other) {
	if (type != other.type) return false;
	switch (type) {
		case VALUE_DOUBLE: return val._flt == other.val._flt;
		case VALUE_INT: return val._int == other.val._int;
		case VALUE_BOOL: return val._bool == other.val._bool;
		case VALUE_NIL: return true;
		case VALUE_OBJECT: return val._obj == other.val._obj;
		default: return false;
	}
}

bool Value::operator==(const Value& other) const {
	if (type != other.type) return false;
	switch (type) {
		case VALUE_DOUBLE: return val._flt == other.val._flt;
		case VALUE_INT: return val._int == other.val._int;
		case VALUE_BOOL: return val._bool == other.val._bool;
		case VALUE_NIL: return true;
		case VALUE_OBJECT: return val._obj == other.val._obj;
		default: return false;
	}
}

bool Value::truthValue() {
	switch (type) {
		case VALUE_DOUBLE:
			return (val._flt != 0.0);
		case VALUE_INT:
			return (val._int != 0LL);
		case VALUE_BOOL:
			return (val._bool);
		case VALUE_NIL:
			return false;
		default:
			return true;
	}
}

bool Value::isZero() {
	switch (type) {
		case VALUE_INT: return (val._int == 0LL);
		case VALUE_DOUBLE: return (val._flt == 0.0);
		case VALUE_BOOL: return (!val._bool);
		default: return false;
	}
}

bool Value::isIntegral() {
	return type == VALUE_INT || type == VALUE_BOOL;
}

bool Value::isNumber() {
	return type == VALUE_INT || type == VALUE_BOOL || type == VALUE_DOUBLE;
}

long long Value::integerValue() {
	switch (type) {
		case VALUE_INT: return val._int;
		case VALUE_BOOL: return val._bool ? 1LL : 0LL;
		default: return 0;
	}
}

double Value::floatValue() {
	switch (type) {
		case VALUE_INT: return (double)val._int;
		case VALUE_DOUBLE: return val._flt;
		case VALUE_BOOL: return val._bool ? 1.0 : 0.0;
		default: return 0.0;
	}
}

size_t Value::hash() const {
	size_t hash = (std::hash<int>{}(type) * 0x9e3779b97f4a7c15ULL);
	switch (type) {
		case VALUE_INT: return hash ^ std::hash<long long>{}(val._int);
		case VALUE_DOUBLE: return hash ^ std::hash<double>{}(val._flt == 0.0 ? 0.0 : val._flt);
		case VALUE_BOOL: return hash ^ std::hash<bool>{}(val._bool);
		case VALUE_OBJECT: return hash ^ std::hash<Object*>{}(val._obj);
		default: return hash;
	}
}

Value Value::opMinus() {
	switch (type) {
		case VALUE_DOUBLE: return buildValue(-val._flt);
		case VALUE_INT: return buildValue(-val._int);
		default:\
			return ERROR_VALUE;\
	}
}

Value Value::opLogicNot() {
	switch (type) {
		case VALUE_DOUBLE: return buildValue(val._flt == 0.0);
		case VALUE_INT: return buildValue(val._int == 0LL);
		case VALUE_BOOL: return buildValue(!val._bool);
		case VALUE_NIL: return buildValue(true);
		default:\
			return ERROR_VALUE;\
	}
}

Value Value::opBinaryNot() {
	switch (type) {
		case VALUE_INT: return buildValue(~(val._int));
		case VALUE_BOOL: return buildValue(val._bool ? 0LL : 1LL);
		default: return ERROR_VALUE;
	}
}

#define VALUE_BIN_OP_INT(fn,op) \
Value Value::fn(long long other) {\
	switch (type) {\
		case VALUE_DOUBLE:\
			return buildValue(val._flt op (double)other);\
		case VALUE_INT:\
			return buildValue(val._int op other);\
		case VALUE_BOOL:\
			return buildValue(((long long)val._bool) op other);\
		default:\
			return ERROR_VALUE;\
	}\
}
#define VALUE_BIN_OP_FLT(fn,op) \
Value Value::fn(double other) {\
	switch (type) {\
		case VALUE_DOUBLE:\
			return buildValue(val._flt op other);\
		case VALUE_INT:\
			return buildValue(((double)val._int) op other);\
		case VALUE_BOOL:\
			return buildValue(((double)val._bool) op other);\
		default:\
			return ERROR_VALUE;\
	}\
}

#define VALUE_BIN_OP_BOOL(fn,op) \
Value Value::fn(bool other) {\
	switch (type) {\
		case VALUE_DOUBLE:\
			return buildValue(val._flt op (double)other);\
		case VALUE_INT:\
			return buildValue(val._int op (long long)other);\
		case VALUE_BOOL:\
			return buildValue((bool)(val._bool op other));\
		default:\
			return ERROR_VALUE;\
	}\
}

#define VALUE_BIN_OP(fn, op) \
VALUE_BIN_OP_INT(fn, op)\
VALUE_BIN_OP_FLT(fn, op)\
VALUE_BIN_OP_BOOL(fn, op)\
Value Value::fn(Value other) {\
	if (type == VALUE_OBJECT) return (*val._obj).fn(other); \
	switch (other.type) {\
		case VALUE_DOUBLE:\
			return fn(other.val._flt);\
		case VALUE_INT:\
			return fn(other.val._int);\
		case VALUE_BOOL:\
			return fn(other.val._bool);\
		default:\
			return ERROR_VALUE;\
	}\
}

#define VALUE_BIN_OP_COERCE_INT(fn, op) \
Value Value::fn(Value va) {\
	if (type == VALUE_OBJECT) return (*val._obj).fn(va);\
	if (!isIntegral()) return ERROR_VALUE;\
	if (!va.isIntegral()) return ERROR_VALUE;\
	long long self = integerValue(), other = va.integerValue();\
	return buildValue(self op other);\
}

VALUE_BIN_OP(opPlus, +)
VALUE_BIN_OP(opMinus, -)
VALUE_BIN_OP(opTimes, *)

Value Value::opDivide(Value va) {
	if (type == VALUE_OBJECT) return val._obj->opDivide(va);
	if (!isNumber() || !va.isNumber()) return ERROR_VALUE;
	if (type == VALUE_DOUBLE || va.type == VALUE_DOUBLE) {
		double self = floatValue(), other = va.floatValue();
		return Value::ofFloat(self / other);
	}
	long long self = integerValue(), other = va.integerValue();
	if (other == 0) return Value::error("Attempted division by zero.");
	return Value::ofInt(self / other);
}

VALUE_BIN_OP(opEquals, ==)
VALUE_BIN_OP(opLess, <)
VALUE_BIN_OP(opGreater, >)

Value Value::opRemainder(Value va) {
	if (type == VALUE_OBJECT) return (*val._obj).opRemainder(va);
	if (!isIntegral() || !va.isIntegral()) return ERROR_VALUE;
	long long self = integerValue(), other = va.integerValue();
	if (other == 0) return Value::error("Attempted division by zero.");
	if (other == -1) return buildValue(0LL);
	return buildValue(self % other);
}

VALUE_BIN_OP_COERCE_INT(opBinaryAnd, &)
VALUE_BIN_OP_COERCE_INT(opBinaryOr, |)
VALUE_BIN_OP_COERCE_INT(opBinaryXor, ^)

Value Value::opLShift(Value va) {
	if (type == VALUE_OBJECT) return val._obj->opLShift(va);
	if (!isIntegral()) return ERROR_VALUE;
	if (!va.isIntegral()) return ERROR_VALUE;
	long long self = integerValue(), other = va.integerValue();
	if (other < 0 || other > 63) return Value::error("Attempted shift out of bounds.");
	return buildValue(self << other);
}

Value Value::opRShift(Value va) {
	if (type == VALUE_OBJECT) return val._obj->opRShift(va);
	if (!isIntegral()) return ERROR_VALUE;
	if (!va.isIntegral()) return ERROR_VALUE;
	long long self = integerValue(), other = va.integerValue();
	if (other < 0 || other > 63) return Value::error("Attempted shift out of bounds.");
	return buildValue(self >> other);
}

#undef VALUE_BIN_OP_INT
#undef VALUE_BIN_OP_FLT
#undef VALUE_BIN_OP_BOOL
#undef VALUE_BIN_OP_CHAR
#undef VALUE_BIN_OP
#undef VALUE_BIN_OP_COERCE_INT

size_t std::hash<Value>::operator()(const Value& v) const noexcept {
	return v.hash();
}