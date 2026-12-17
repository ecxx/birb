#ifndef birb_compiler_h
#define birb_compiler_h

#include "common.hpp"
#include "chunk.hpp"
#include "token.hpp"
#include "scanner.hpp"
#include "string.hpp"
#include "function.hpp"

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

struct Compiler;
struct Parser {
	Token current;
	Token previous;

	std::vector<Compiler*> compilers;
	std::unordered_set<StringObject*> known_constants;
	Compiler* compiler;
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

	void fnDecl();
	void function(FunctionType fntype);

	void call();
	size_t args();
	void returnStmt();
	void tailStmt();

	size_t identifierConstant();
	size_t identifierConstant(Token* tok);

	void literal();
	void integer();
	void decimal();
	void string();

	Token advance();
	bool match(TokenType type);
	bool check(TokenType type);
	void consume(TokenType type, const char* message);

	Chunk* currentChunk();
	void writeByte(InstCode byte);

	template<typename ...Args>
	void writeByte(InstCode byte, Args... bytes);

	void writeConstant(size_t cid);
	void writeConstant(Value v);
	void writeGlobalDefine(size_t cid);
	void writeGlobalRead(size_t cid);
	void writeGlobalSet(size_t cid);
	void writeLocalRead(size_t cid);
	void writeLocalSet(size_t cid);

	size_t writeJump(OpCode inst);
	size_t writeJump(OpCode inst, size_t target);
	void patchJump(size_t offset);

	void errorCurrent(const char* message);
	void error(const char* message);
	void error(Token *tok, const char* message);
};

typedef std::function<void(Parser&)> ParseFn;

typedef struct {
	ParseFn prefix;
	ParseFn infix;
	Precedence precedence;
} ParseRule;

struct Local {
	Token name;
	int depth;
	bool constant;
};

struct Compiler {
	std::vector<Local> locals = std::vector<Local>();
	std::unordered_map<Value, size_t> value_table;
	int scope = 0;
	Parser* parser;

	int loopScope = 0;
	size_t activeLoopStart;
	size_t activeLoopExit;

	size_t lastCall = -1;

	FunctionObject* function = nullptr;

	Compiler(Parser* p, FunctionType t);
	~Compiler();

	FunctionObject* endCompile();

	void scopeUp();
	void scopeDown();

	void loopUp();
	void loopDown();

	void addLocal(Token t, bool constant);
	size_t findLocal(Token t);
	bool isConstant(size_t local);
	
	size_t addConstant(Value value);

	void initialised();
};

#endif