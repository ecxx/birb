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

Value::Value(Value* v) {
	type = v->type;
	val = v->val;
}

void Value::printDef(FILE* fd) {
	switch (type) {
		case VALUE_DOUBLE:
			fprintf(fd, "Float [%f]", val._flt); break;
		case VALUE_INT:
			fprintf(fd, "Int [%d]", val._int); break;
		case VALUE_BOOL:
			fprintf(fd, "Bool [%s]", val._bool ? "True" : "False"); break;
		case VALUE_NIL:
			fprintf(fd, "nil []"); break;
		case VALUE_OBJECT:
			val._obj->printDef(fd); break;
	}
}

void Value::printVal(FILE* fd) {
	switch (type) {
		case VALUE_DOUBLE:
			fprintf(fd, "%f", val._flt); break;
		case VALUE_INT:
			fprintf(fd, "%d", val._int); break;
		case VALUE_BOOL:
			fprintf(fd, "%s", val._bool ? "True" : "False"); break;
		case VALUE_NIL:
			fprintf(fd, "nil"); break;
		case VALUE_OBJECT:
			val._obj->printVal(fd); break;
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
		case VALUE_DOUBLE: return (val._flt == 0.0);
		case VALUE_INT: return (val._flt == 0LL);
		case VALUE_BOOL: return (!val._bool);
		default: return false;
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
		case VALUE_DOUBLE: return Value(-val._flt);
		case VALUE_INT: return Value(-val._int);
		default:\
			return ERROR_VALUE;\
	}
}

Value Value::opLogicNot() {
	switch (type) {
		case VALUE_DOUBLE: return Value(val._flt == 0.0);
		case VALUE_INT: return Value(val._int == 0LL);
		case VALUE_BOOL: return Value(!val._bool);
		case VALUE_NIL: return Value(true);
		default:\
			return ERROR_VALUE;\
	}
}

Value Value::opBinaryNot() {
	switch (type) {
		case VALUE_INT: return Value(~(val._int));
		case VALUE_BOOL: return Value(val._bool ? 0LL : 1LL);
		default: return ERROR_VALUE;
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

#define VALUE_BIN_OP_CON(fn, op) \
Value Value::fn(Value other) {\
	if (type == VALUE_OBJECT) return (*val._obj).fn(other); \
	switch (other.type) {\
		case VALUE_DOUBLE:\
			return fn(other.val._flt);\
		case VALUE_INT:\
			return fn(other.val._int);\
		case VALUE_BOOL:\
			return fn(other.val._bool);\
		case VALUE_OBJECT:\
			return fn(other.val._obj);\
		default:\
			return ERROR_VALUE;\
	}\
}

#define VALUE_BIN_OP_COERCE_INT(fn, op) \
Value Value::fn(Value other) {\
	long long self_, other_;\
	switch (type) {\
		case VALUE_INT: self_ = val._int; break;\
		case VALUE_BOOL: self_ = val._bool ? 1LL : 0LL; break;\
		default: return ERROR_VALUE;\
	}\
	switch (other.type) {\
		case VALUE_INT: other_ = other.val._int; break;\
		case VALUE_BOOL: other_ = other.val._bool ? 1LL : 0LL; break;\
		default: return ERROR_VALUE;\
	}\
	return Value(self_ op other_);\
}

#define VALUE_BIN_OP(fn, op)\
VALUE_BIN_OP_INT(fn, op)\
VALUE_BIN_OP_FLT(fn, op)\
VALUE_BIN_OP_BOOL(fn, op)\
VALUE_BIN_OP_CON(fn, op)

VALUE_BIN_OP(opPlus, +)
VALUE_BIN_OP(opMinus, -)
VALUE_BIN_OP(opTimes, *)
VALUE_BIN_OP(opDivide, /)
VALUE_BIN_OP(opEquals, ==)
VALUE_BIN_OP(opLess, <)
VALUE_BIN_OP(opGreater, >)

VALUE_BIN_OP_COERCE_INT(opRemainder, %)
VALUE_BIN_OP_COERCE_INT(opBinaryAnd, &)
VALUE_BIN_OP_COERCE_INT(opBinaryOr, |)
VALUE_BIN_OP_COERCE_INT(opBinaryXor, ^)
VALUE_BIN_OP_COERCE_INT(opLShift, <<)
VALUE_BIN_OP_COERCE_INT(opRShift, >>)

#undef VALUE_BIN_OP_INT
#undef VALUE_BIN_OP_FLT
#undef VALUE_BIN_OP

size_t std::hash<Value>::operator()(const Value& v) const noexcept {
	return v.hash();
}