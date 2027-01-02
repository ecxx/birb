#ifndef birb_parser_h
#define birb_parser_h

#include <string>
#include <unordered_set>
#include <vector>

#include "common.hpp"
#include "opcode.hpp"
#include "token.hpp"

struct Compiler;
struct Chunk;
struct ClassCompiler;
struct FunctionObject;
struct Scanner;
struct StringObject;
struct Value;


typedef enum {
	PREC_NONE,
	PREC_ASSIGN, // =
	PREC_LOGIC_OR, // ||
	PREC_LOGIC_AND, // &&
	PREC_BIT_OR, // |
	PREC_BIT_XOR, // ^
	PREC_BIT_AND, // &
	PREC_EQ, // == !=
	PREC_COMP, // > < >= <=
	PREC_SHIFT, // << >>
	PREC_TERM, // + -
	PREC_FACTOR, // * / %
	PREC_UNARY, // ! ~ -
	PREC_MEMBER, // . : ()
	PREC_PRIMITIVE,
} Precedence;

struct Parser {
	Token current;
	Token previous;

	std::vector<Compiler*> compilers;
	std::vector<ClassCompiler*> classCompilers;
	std::unordered_set<StringObject*> knownConstants;
	Compiler* compiler;
	ClassCompiler* classCompiler = nullptr;
	Scanner* scanner;

	int flagError = 0;
	bool panicMode = false;
	bool assignFlag = true;

	Parser();
	~Parser();

	FunctionObject* compile(std::string source);
	FunctionObject* endCompile();

	void parsePrecedence(Precedence prec);

	void decl();
	void stmt();
	void expr();
	void block();
	void group();
	void binary();
	void unary();

	void print();

	void ifStmt();
	void whileStmt();
	void forStmt();

	void breakStmt();
	void contStmt();

	void variable();
	void varGet(Token tok);
	void varDecl();
	void constDecl();
	size_t varName(const char* message, bool constant);
	void varDefine(size_t glob);

	void fnDecl(bool constant = false);
	void function(FunctionType fntype);

	size_t clsName(const char* message, bool constant);
	void clsDecl(bool constant = false);
	void method(bool constant = false);

	void call();
	size_t args();
	void returnStmt();
	void tailStmt();

	void index();
	void array();

	void writeReturn();

	void dot();
	void ths();
	void supr();

	size_t identifierConstant();
	size_t identifierConstant(Token* tok);

	InstCode inPlaceOperator();

	void literal();
	void integer();
	void decimal();
	void string();

	Token advance();
	bool match(TokenType type);
	bool check(TokenType type);
	void consume(TokenType type, const char* message);

	size_t findUpvalue(Token t);
	size_t findUpvalue(Token t, size_t index);

	Chunk* currentChunk();
	void writeByte(InstCode byte);

	template<typename ...Args>
	void writeByte(InstCode byte, Args... bytes);

	void writeConstant(size_t cid);
	void writeConstant(InstCode op, size_t cid);

	void writeConstant(Value v);
	void writeConstant(InstCode op, Value v);

	size_t writeJump(OpCode inst);
	size_t writeJump(OpCode inst, size_t target);
	void patchJump(size_t offset);

	void errorCurrent(const char* message);
	void error(const char* message);
	void error(Token *tok, const char* message);
};

#endif