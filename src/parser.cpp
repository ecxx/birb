#include <algorithm>
#include <functional>
#include <memory>
#include <string>

#include "parser.hpp"

#include "chunk.hpp"
#include "compiler.hpp"
#include "function.hpp"
#include "literal.hpp"
#include "scanner.hpp"
#include "string.hpp"
#include "value.hpp"

typedef std::function<void(Parser&)> ParseFn;

typedef struct {
	ParseFn prefix;
	ParseFn infix;
	Precedence precedence;
} ParseRule;

#define P &Parser
ParseRule rules[] = {
	[TOKEN_LT_PEREN] 		= {P::group,	P::call,	PREC_MEMBER},
	[TOKEN_RT_PEREN] 		= {nullptr, 	nullptr,	PREC_NONE},
	[TOKEN_LT_BRACE] 		= {nullptr, 	nullptr,	PREC_NONE},
	[TOKEN_RT_BRACE] 		= {nullptr, 	nullptr,	PREC_NONE},
	[TOKEN_LT_SQUARE] 		= {P::array, 	P::index,	PREC_MEMBER},
	[TOKEN_RT_SQUARE] 		= {nullptr, 	nullptr,	PREC_NONE},
	[TOKEN_COMMA] 			= {nullptr,		nullptr,	PREC_NONE},
	[TOKEN_PERIOD]			= {nullptr, 	P::dot,		PREC_MEMBER},
	[TOKEN_COLON]			= {nullptr,		nullptr,	PREC_NONE},
	[TOKEN_SEMICOLON]		= {nullptr,		nullptr,	PREC_NONE},
	[TOKEN_PLUS] 			= {nullptr,		P::binary,	PREC_TERM},
	[TOKEN_MINUS]			= {P::unary, 	P::binary,	PREC_TERM},
	[TOKEN_STAR]			= {nullptr,		P::binary,	PREC_FACTOR},
	[TOKEN_SLASH]			= {nullptr,		P::binary,	PREC_FACTOR},
	[TOKEN_PERCENT]			= {nullptr,		P::binary,	PREC_FACTOR},
	[TOKEN_PLUS_EQUAL] 		= {nullptr,		nullptr,	PREC_NONE},
	[TOKEN_MINUS_EQUAL]		= {nullptr,		nullptr,	PREC_NONE},
	[TOKEN_STAR_EQUAL]		= {nullptr,		nullptr,	PREC_NONE},
	[TOKEN_SLASH_EQUAL]		= {nullptr,		nullptr,	PREC_NONE},
	[TOKEN_PERCENT_EQUAL]	= {nullptr,		nullptr,	PREC_NONE},
	[TOKEN_LESS] 			= {nullptr, 	P::binary,	PREC_COMP},
	[TOKEN_LESS_EQUAL] 		= {nullptr, 	P::binary,	PREC_COMP},
	[TOKEN_LESS_LESS] 		= {nullptr,		P::binary,	PREC_SHIFT},
	[TOKEN_GREATER] 		= {nullptr,		P::binary,	PREC_COMP},
	[TOKEN_GREATER_EQUAL]	= {nullptr, 	P::binary,	PREC_COMP},
	[TOKEN_GREATER_GREATER]	= {nullptr,		P::binary,	PREC_SHIFT},
	[TOKEN_EQUAL]			= {nullptr,		nullptr,	PREC_NONE},
	[TOKEN_EQUAL_EQUAL]		= {nullptr,		P::binary,	PREC_EQ},
	[TOKEN_BANG]			= {P::unary,	nullptr,	PREC_UNARY},
	[TOKEN_BANG_EQUAL]		= {nullptr,		P::binary,	PREC_EQ},
	[TOKEN_PIPE]			= {nullptr,		P::binary,	PREC_BIT_OR},
	[TOKEN_PIPE_PIPE]		= {nullptr,		P::binary,	PREC_LOGIC_OR},
	[TOKEN_AMP]				= {nullptr,		P::binary,	PREC_BIT_AND},
	[TOKEN_AMP_AMP]			= {nullptr,		P::binary,	PREC_LOGIC_AND},	
	[TOKEN_CARET]			= {nullptr,		P::binary,	PREC_BIT_XOR},
	[TOKEN_TILDE]			= {P::unary,	nullptr,	PREC_UNARY},
	[TOKEN_VAR]				= {nullptr,		nullptr,	PREC_NONE},
	[TOKEN_CONST]			= {nullptr,		nullptr,	PREC_NONE},
	[TOKEN_IF]				= {nullptr,		nullptr,	PREC_NONE},
	[TOKEN_ELSE]			= {nullptr,		nullptr,	PREC_NONE},
	[TOKEN_FOR]				= {nullptr,		nullptr,	PREC_NONE},	
	[TOKEN_WHILE]			= {nullptr,		nullptr,	PREC_NONE},
	[TOKEN_BREAK]			= {nullptr,		nullptr,	PREC_NONE},	
	[TOKEN_CONTINUE]		= {nullptr,		nullptr,	PREC_NONE},
	[TOKEN_FN]				= {nullptr,		nullptr,	PREC_NONE},
	[TOKEN_RETURN]			= {nullptr,		nullptr,	PREC_NONE},
	[TOKEN_TAILOUT]			= {nullptr,		nullptr,	PREC_NONE},
	[TOKEN_CLASS]			= {nullptr,		nullptr,	PREC_NONE},
	[TOKEN_SUPER]			= {P::supr,		nullptr,	PREC_NONE},
	[TOKEN_THIS]			= {P::ths,		nullptr,	PREC_NONE},
	[TOKEN_PRINT]			= {nullptr,		nullptr,	PREC_NONE},
	[TOKEN_IDENTIFIER]		= {P::variable,	nullptr,	PREC_NONE},
	[TOKEN_INTEGER]			= {P::integer,	nullptr,	PREC_NONE},	
	[TOKEN_FLOAT]			= {P::decimal,	nullptr,	PREC_NONE},
	[TOKEN_STRING]			= {P::string,	nullptr,	PREC_NONE},
	[TOKEN_TRUE]			= {P::literal,	nullptr,	PREC_NONE},
	[TOKEN_FALSE]			= {P::literal,	nullptr,	PREC_NONE},
	[TOKEN_NIL]				= {P::literal,	nullptr,	PREC_NONE},
	[TOKEN_EOF]				= {nullptr,		nullptr,	PREC_NONE},
};
#undef P

Parser::Parser() {
}

Parser::~Parser() {
}

FunctionObject* Parser::compile(std::string source) {
	Compiler c(this, FNTYPE_SCRIPT);
	compiler = &c;
	compilers.push_back(compiler);
	Scanner s(source);
	scanner = &s;
	flagError = 0;
	panicMode = false;

	advance();
	while (!match(TOKEN_EOF)) decl();

	FunctionObject* fn = endCompile();
	compilers.pop_back();
	compiler = nullptr;
	scanner = nullptr;
	return flagError ? nullptr : fn;
}

FunctionObject* Parser::endCompile() {
	writeReturn();
	return compiler->endCompile();
}

void Parser::parsePrecedence(Precedence prec) {
	advance();

	bool old_assignflag = assignFlag;
	assignFlag = prec <= PREC_ASSIGN;
	ParseFn prefix = rules[previous.type].prefix;
	if (prefix == nullptr) {
		std::swap(old_assignflag, assignFlag);
		return error("Expected expression.");
	}
	prefix(*this);

	while (prec <= rules[current.type].precedence) {
		advance();
		ParseFn infix = rules[previous.type].infix;
		infix(*this);
	}

	if (assignFlag && (match(TOKEN_EQUAL) || inPlaceOperator())) {
		error("Invalid assignment target.");
	}

	std::swap(old_assignflag, assignFlag);
}

void Parser::decl() {
	stmt();

	//if (panicMode) sync();
}

void Parser::stmt() {
	switch (current.type) {
		case TOKEN_SEMICOLON: advance(); return;
		case TOKEN_PRINT: advance(); 
			return print();
		case TOKEN_VAR: advance(); 
			return varDecl();
		case TOKEN_CONST: advance(); 
			return constDecl();
		case TOKEN_LT_BRACE: advance();
			compiler->scopeUp();
			block();
			compiler->scopeDown();
			break;
		case TOKEN_IF: advance();
			return ifStmt();
		case TOKEN_WHILE: advance();
			return whileStmt();
		case TOKEN_FOR: advance();
			return forStmt();
		case TOKEN_BREAK: advance();
			return breakStmt();
		case TOKEN_CONTINUE: advance();
			return contStmt();
		case TOKEN_FN: advance();
			return fnDecl();
		case TOKEN_CLASS: advance();
			return clsDecl();
		case TOKEN_RETURN: advance();
			return returnStmt();
		case TOKEN_TAILOUT: advance();
			return tailStmt();
		default:
			expr();
			consume(TOKEN_SEMICOLON, "Expect ';' after expression.");
			writeByte(OP_POP);
	}
}

void Parser::expr() {
	parsePrecedence(PREC_ASSIGN);
}

void Parser::group() {
	expr();
	consume(TOKEN_RT_PEREN, "Expected ')' after expression.");
}

void Parser::binary() {
	TokenType operatorType = previous.type;
	ParseRule rule = rules[operatorType];

	size_t logic_jump;
	switch (operatorType) {
		case TOKEN_AMP_AMP:
			logic_jump = writeJump(OP_J_FALSE);
			writeByte(OP_POP); 
			break;
		case TOKEN_PIPE_PIPE:
			logic_jump = writeJump(OP_J_TRUE);
			writeByte(OP_POP); 
			break;
		default: break;
	}

	parsePrecedence((Precedence)(rule.precedence + 1));
	switch (operatorType) {
		case TOKEN_PLUS: return writeByte(OP_ADD);
		case TOKEN_MINUS: return writeByte(OP_SUB);
		case TOKEN_STAR: return writeByte(OP_MUL);
		case TOKEN_SLASH: return writeByte(OP_DIV);
		case TOKEN_PERCENT: return writeByte(OP_MOD);
		case TOKEN_EQUAL_EQUAL: return writeByte(OP_EQUAL);
		case TOKEN_LESS: return writeByte(OP_LESS);
		case TOKEN_GREATER: return writeByte(OP_GREATER);
		case TOKEN_BANG_EQUAL: return writeByte(OP_EQUAL, OP_LNOT);
		case TOKEN_LESS_EQUAL: return writeByte(OP_GREATER, OP_LNOT);
		case TOKEN_GREATER_EQUAL: return writeByte(OP_LESS, OP_LNOT);
		case TOKEN_AMP: return writeByte(OP_BIN_AND);
		case TOKEN_PIPE: return writeByte(OP_BIN_OR);
		case TOKEN_CARET: return writeByte(OP_BIN_XOR);
		case TOKEN_LESS_LESS: return writeByte(OP_LSHIFT);
		case TOKEN_GREATER_GREATER: return writeByte(OP_RSHIFT);
		case TOKEN_AMP_AMP:
		case TOKEN_PIPE_PIPE:
			return patchJump(logic_jump);
		default: return; // Unreachable.
	}
}

void Parser::block() {
	while (!check(TOKEN_RT_BRACE) && !check(TOKEN_EOF)) decl();
	consume(TOKEN_RT_BRACE, "Expect '}' after block.");
}

void Parser::unary() {
	TokenType operatorType = previous.type;
	parsePrecedence(PREC_UNARY);
	switch (operatorType) {
		case TOKEN_MINUS: writeByte(OP_NEGATE); break;
		case TOKEN_BANG: writeByte(OP_LNOT); break;
		case TOKEN_TILDE: writeByte(OP_BNOT); break;
		default: return;
	} 
}

void Parser::print() {
	expr();
	consume(TOKEN_SEMICOLON, "Expect ';' after value.");
	writeByte(OP_PRINT);
}


void Parser::ifStmt() {
	consume(TOKEN_LT_PEREN, "Expect '(' after if.");
	expr();
	consume(TOKEN_RT_PEREN, "Expect ')' after condition.");

	size_t i_jmp = writeJump(OP_J_FALSE);
	writeByte(OP_POP);
	stmt();

	size_t e_jmp = writeJump(OP_JMP);
	patchJump(i_jmp);
	writeByte(OP_POP);
	if (match(TOKEN_ELSE)) stmt();
	patchJump(e_jmp);

}

void Parser::whileStmt() {
	size_t loopStart = currentChunk()->code.size();
	consume(TOKEN_LT_PEREN, "Expect '(' after while.");
	expr();
	consume(TOKEN_RT_PEREN, "Expect ')' after condition.");

	size_t ex_jmp = writeJump(OP_J_FALSE);
	writeByte(OP_POP);
	stmt();
	writeJump(OP_J_NEG, loopStart);

	patchJump(ex_jmp);
	writeByte(OP_POP);
}

void Parser::forStmt() {
	compiler->loopUp();
	consume(TOKEN_LT_PEREN, "Expect '(' after for.");
	if (match(TOKEN_SEMICOLON)) {
	} else if (match(TOKEN_VAR)) {
		varDecl();
	} else if (match(TOKEN_CONST)) {
		constDecl();
	} else {
		expr();
	}
	size_t loopStart = currentChunk()->code.size();
	if (match(TOKEN_SEMICOLON)) {
		writeByte(OP_TRUE);
	} else {
		expr();
		consume(TOKEN_SEMICOLON, "Expect ';' after loop condition.");
	}
	size_t loopExit = currentChunk()->code.size();
	size_t e_jmp = writeJump(OP_J_FALSE);
	writeByte(OP_POP);
	if (!match(TOKEN_RT_PEREN)) {
		size_t bodyJump = writeJump(OP_JMP);
		size_t incrementStart = currentChunk()->code.size();
		expr();
		writeByte(OP_POP);
		consume(TOKEN_RT_PEREN, "Expect ')' after for clause.");

		writeJump(OP_J_NEG, loopStart);
		loopStart = incrementStart;
		patchJump(bodyJump);
	}

	std::swap(compiler->activeLoopStart, loopStart);
	std::swap(compiler->activeLoopExit, loopExit);

	stmt();

	std::swap(compiler->activeLoopStart, loopStart);
	std::swap(compiler->activeLoopExit, loopExit);

	writeJump(OP_J_NEG, loopStart);

	patchJump(e_jmp);
	writeByte(OP_POP);

	compiler->loopDown();
}

void Parser::breakStmt() {
	if (compiler->loopScope == 0) return error("'break' found outside loop.");
	writeByte(OP_FALSE);
	writeJump(OP_J_NEG, compiler->activeLoopExit);
	consume(TOKEN_SEMICOLON, "Expect ';' after break.");
}

void Parser::contStmt() {
	if (compiler->loopScope == 0) return error("'continue' found outside loop.");	
	writeJump(OP_J_NEG, compiler->activeLoopStart);
	consume(TOKEN_SEMICOLON, "Expect ';' after continue.");
}

void Parser::variable() {
	varGet(previous);
}

void Parser::varGet(Token tok) {
	size_t arg = compiler->findLocal(tok);

	OpCode getter, setter;
	bool isConst;
	
	if (arg != SZ_NOTFOUND) {
		getter = OP_GETLOCAL;
		setter = OP_SETLOCAL;
		isConst = compiler->localIsConstant(arg);
	} else if ((arg = findUpvalue(tok)) != SZ_NOTFOUND) {
		getter = OP_GETUPV;
		setter = OP_SETUPV;
		isConst = compiler->upvalueIsConstant(arg);
	} else {
		arg = identifierConstant(&tok);
		getter = OP_GETGLOB;
		setter = OP_SETGLOB;
		StringObject* ob = (StringObject*) currentChunk()->values[arg].val._obj;
		isConst = (knownConstants.find(ob) != knownConstants.end());
	}

	InstCode op;
	if (assignFlag && match(TOKEN_EQUAL)) {
		if (isConst) error(&tok, "Attempted assignment of constant variable.");
		expr();
		writeConstant(setter, arg);
	} else if (assignFlag && (op = inPlaceOperator())) {
		if (isConst) error(&tok, "Attempted assignment of constant variable.");
		writeConstant(getter, arg);
		expr();
		writeByte(op);
		writeConstant(setter, arg);
	} else {
		writeConstant(getter, arg);
	}
}

void Parser::varDecl() {
	size_t glob = varName("Expected variable name after 'var'.", false);
	if (match(TOKEN_EQUAL)) {
		expr();
	} else {
		writeByte(OP_NIL);
	}
	consume(TOKEN_SEMICOLON, "Expect ';' after variable declaration.");
	varDefine(glob);
}

void Parser::constDecl() {
	if (match(TOKEN_FN)) {
		return fnDecl(true);
	} else if (match(TOKEN_CLASS)) {
		return clsDecl(true);
	}
	size_t glob = varName("Expected variable name after 'const'.", true);
	consume(TOKEN_EQUAL, "Expected '=' after constant name.");
	expr();
	consume(TOKEN_SEMICOLON, "Expect ';' after variable declaration.");
	varDefine(glob);
}

size_t Parser::varName(const char* message, bool constant) {
	consume(TOKEN_IDENTIFIER, message);
	if (compiler->scope) {
		compiler->addLocal(previous, constant);
		return 0;
	} else {
		size_t iden = identifierConstant();
		StringObject* ob = (StringObject*) currentChunk()->values[iden].val._obj;
		if (knownConstants.find(ob) != knownConstants.end()) {
			error("Redeclaration of constant variable.");
		}
		if (constant) knownConstants.insert(ob);
		return iden;
	}
}

void Parser::varDefine(size_t glob) {
	if (compiler->scope) return compiler->initialised();
	writeConstant(OP_DEFGLOB, glob);
}

void Parser::fnDecl(bool constant) {
	size_t glob = varName("Expect function name.", constant);
	compiler->initialised();
	function(FNTYPE_FN);
	varDefine(glob);
}

void Parser::function(FunctionType fntype) {
	Compiler c(this, fntype);
	compilers.push_back(&c);
	compiler = &c;
	compiler->scopeUp();

	consume(TOKEN_LT_PEREN, "Expect '(' after function name.");
	if (!check(TOKEN_RT_PEREN)) {
		do {
			compiler->function->arity++;
			if (compiler->function->arity > 255) {
				errorCurrent("Can't have more than 255 parameters.");
			}
			size_t constant = varName("Expect parameter name.", false);
			varDefine(constant);
		} while (match(TOKEN_COMMA));
	}
	consume(TOKEN_RT_PEREN, "Expect ')' after parameters.");
	consume(TOKEN_LT_BRACE, "Expect '{' before function body.");
	block();

	FunctionObject* fn = endCompile();
	compilers.pop_back();
	compiler = compilers.back();
	writeConstant(OP_CLOSURE, Value::ofObject(fn));
	for (size_t i = 0; i < fn->upvalueCount; i++) {
		InstCode enc = (c.upvalues[i].local) ? 1 : 0;
		writeConstant(enc, c.upvalues[i].index);
	}
}

size_t Parser::clsName(const char* message, bool constant) {
	consume(TOKEN_IDENTIFIER, message);
	size_t iden = identifierConstant();
	if (compiler->scope) {
		compiler->addLocal(previous, constant);
		return iden;
	} else {
		StringObject* ob = (StringObject*) currentChunk()->values[iden].val._obj;
		if (knownConstants.find(ob) != knownConstants.end()) {
			error("Redeclaration of constant variable.");
		}
		if (constant) knownConstants.insert(ob);
		return iden;
	}
}

void Parser::clsDecl(bool constant) {
	size_t glob = clsName("Expect class name.", constant);
	compiler->initialised();
	writeConstant(OP_CLASS, glob);
	varDefine(glob);
	Token className = previous;

	bool old_assignFlag = assignFlag;
	ClassCompiler cc {this, className, false};
	classCompilers.push_back(&cc);
	classCompiler = &cc;

	if (match(TOKEN_COLON)) {
		consume(TOKEN_IDENTIFIER, "Expect superclass name.");
		assignFlag = false;
		variable();
		compiler->scopeUp();
		compiler->addLocal(Token::emptyToken(TOKEN_SUPER), true);
		varDefine(0);
		varGet(className);
		writeByte(OP_INHERIT);
		classCompiler->hasSuper = true;
	}

	varGet(className);
	consume(TOKEN_LT_BRACE, "Expect '{' before class body.");
	while (!check(TOKEN_RT_BRACE) && !check(TOKEN_EOF)) {
		method();
	}
	consume(TOKEN_RT_BRACE, "Expect '}' after class body.");
	writeByte(OP_POP);

	if (classCompiler->hasSuper) {
		std::swap(old_assignFlag, assignFlag);
		compiler->scopeDown();
	}

	classCompilers.pop_back();
	if (classCompilers.empty()) classCompiler = nullptr;
	else classCompiler = classCompilers.back();
}

void Parser::method(bool constant) {
	consume(TOKEN_IDENTIFIER, "Expect method name.");
	size_t name = identifierConstant();
	FunctionType type = (previous.length == 4 && std::equal(previous.start, previous.start + 4, "init"))
		? FNTYPE_INIT : FNTYPE_METHOD;
	function(type);
	writeConstant(OP_METHOD, name);
}

void Parser::call() {
	uint8_t argc = args();
	compiler->lastCall = currentChunk()->code.size();
	writeByte(OP_CALL, argc);
	compiler->lastCallEnd = currentChunk()->code.size();
}

size_t Parser::args() {
	uint8_t argc = 0;
	if (!check(TOKEN_RT_PEREN)) {
		do {
			expr();
			argc++;
		} while (match(TOKEN_COMMA));
	}
	consume(TOKEN_RT_PEREN, "Expected ')' after arguments.");
	return argc;
}

void Parser::returnStmt() {
	if (compiler->function->type == FNTYPE_SCRIPT) 
		error("Return statement invalid in main script.");
	
	if (match(TOKEN_SEMICOLON)) {
		writeReturn();
	} else {
		if (compiler->function->type == FNTYPE_INIT) {
			error("Return statement with value invalid in initialiser method.");
		}
		expr();
		consume(TOKEN_SEMICOLON, "Expected ';' after return value");
		writeByte(OP_RETURN);
	}
}

void Parser::tailStmt() {
	if (compiler->function->type == FNTYPE_SCRIPT) 
		return error("Tailout statement invalid in main script.");
	if (compiler->function->type == FNTYPE_INIT) 
		return error("Tailout statement invalid in initialiser method.");

	parsePrecedence(PREC_MEMBER);
	if (compiler->lastCallEnd != currentChunk()->code.size()) {
		return error("Invalid tailout expression.");
	}

	if (currentChunk()->code[compiler->lastCall] == OP_CALL)
		currentChunk()->code[compiler->lastCall] = OP_TAIL;
	else if (currentChunk()->code[compiler->lastCall] == OP_INVOKE)
		currentChunk()->code[compiler->lastCall] = OP_INVOKE_TAIL;
	else if (currentChunk()->code[compiler->lastCall] == OP_INVOKE_SUPER)
		currentChunk()->code[compiler->lastCall] = OP_INVOKE_SUPER_TAIL;
	consume(TOKEN_SEMICOLON, "Expected ';' after return call");
	writeByte(OP_RETURN);
}

void Parser::index() {
	expr();
	consume(TOKEN_RT_SQUARE, "Expect ']' after index access.");
	InstCode op;
	if (assignFlag && match(TOKEN_EQUAL)) {
		expr();
		writeByte(OP_SETINDEX);
	} else if (assignFlag && (op = inPlaceOperator())) {
		writeByte(OP_DUP2, OP_GETINDEX);
		expr();
		writeByte(op, OP_SETINDEX);
	} else {
		writeByte(OP_GETINDEX);
	}
}

void Parser::array() {
	size_t argc = 0;
	if (!check(TOKEN_RT_SQUARE)) {
		do {
			expr();
			argc++;
		} while (match(TOKEN_COMMA));
	}
	if (argc > BIRB_VAR_OP_MAX) {
		error("Exceeded maximum size of []-initialised array.");
	} else {
		writeConstant(OP_ARRAY, argc);
	}
	consume(TOKEN_RT_SQUARE, "Expect ']' after array initialiser.");
}

void Parser::writeReturn() {
	if (compiler->function->type == FNTYPE_INIT) {
		writeConstant(OP_GETLOCAL, 0);
	} else {
		writeByte(OP_NIL);
	}
	writeByte(OP_RETURN);
}

void Parser::dot() {
	consume(TOKEN_IDENTIFIER, "Expect property name after '.' operator.");
	size_t arg = identifierConstant();

	InstCode op;
	if (assignFlag && match(TOKEN_EQUAL)) {
		expr();
		writeConstant(OP_SETPROP, arg);
	} else if (assignFlag && (op = inPlaceOperator())) {
		writeByte(OP_DUP);
		writeConstant(OP_GETPROP, arg);
		expr();
		writeByte(op);
		writeConstant(OP_SETPROP, arg);
	} else if (match(TOKEN_LT_PEREN)) {
		uint8_t argc = args();
		compiler->lastCall = currentChunk()->code.size();
		writeConstant(OP_INVOKE, arg);
		writeByte(argc);
		compiler->lastCallEnd = currentChunk()->code.size();
	} else {
		writeConstant(OP_GETPROP, arg);
	}
}

void Parser::ths() {
	if (classCompiler == nullptr) {
		return error("Invocation of 'this' outside class.");
	}
	variable();
}

void Parser::supr() {
	if (classCompiler == nullptr) {
		return error("Invocation of 'super' outside class.");
	} else if (classCompiler->hasSuper == false) {
		return error("Invocation of 'super' in base class.");
	}
	consume(TOKEN_PERIOD, "Expect '.' after 'super'.");
	consume(TOKEN_IDENTIFIER, "Expect superclass method name.");
	size_t name = identifierConstant();

	bool _assign = false;
	std::swap(assignFlag, _assign);
	varGet(Token::emptyToken(TOKEN_THIS));
	std::swap(assignFlag, _assign);

	if (match(TOKEN_LT_PEREN)) {
		uint8_t argc = args();
		varGet(Token::emptyToken(TOKEN_SUPER));
		compiler->lastCall = currentChunk()->code.size();
		writeConstant(OP_INVOKE_SUPER, name);
		writeByte(argc);
		compiler->lastCallEnd = currentChunk()->code.size();
	} else {
		varGet(Token::emptyToken(TOKEN_SUPER));
		writeConstant(OP_GETSUPER, name);
	}

}

size_t Parser::identifierConstant() {
	return identifierConstant(&previous);
}

size_t Parser::identifierConstant(Token* tok) {
	Object* obj = StringObject::intern(tok->start, tok->start + tok->length);
	return compiler->addConstant(Value::ofObject(obj));
}

InstCode Parser::inPlaceOperator() {
	if (match(TOKEN_PLUS_EQUAL)) return OP_ADD;
	if (match(TOKEN_MINUS_EQUAL)) return OP_SUB;
	if (match(TOKEN_STAR_EQUAL)) return OP_MUL;
	if (match(TOKEN_SLASH_EQUAL)) return OP_DIV;
	if (match(TOKEN_PERCENT_EQUAL)) return OP_MOD;
	return 0;
}

void Parser::literal() {
	switch (previous.type) {
		case TOKEN_NIL: return writeByte(OP_NIL);
		case TOKEN_FALSE: return writeByte(OP_FALSE);
		case TOKEN_TRUE: return writeByte(OP_TRUE);
		default: return; // Unreachable.
	}
}

void Parser::integer() {
	std::string temp(previous.start, previous.start + previous.length);
	writeConstant(Value::ofInt(std::stoll(temp)));
}

void Parser::decimal() {
	std::string temp(previous.start, previous.start + previous.length);
	writeConstant(Value::ofFloat(std::stod(temp)));;
}

void Parser::string() {
	std::string temp = "";
	LiteralResult res = literal::decodeString(previous, temp);
	if (res != LIT_OK) {
		return error(literal::getErrorMessage(res));
	}
	Object *obj = StringObject::intern(temp.begin(), temp.end());
	writeConstant(Value::ofObject(obj));
}

Token Parser::advance() {
	previous = current;
	while ((current = scanner->scanToken()).isError()) {
		errorCurrent(current.getErrorMessage());
	}
	return current;
}

bool Parser::match(TokenType type) {
	if (current.type != type) return false;
	advance();
	return true;
}

bool Parser::check(TokenType type) {
	return (current.type == type);
}


void Parser::consume(TokenType type, const char* message) {
	if (current.type == type) advance();
	else errorCurrent(message);
}

size_t Parser::findUpvalue(Token tok) {
	return findUpvalue(tok, compilers.size()-1);
}

size_t Parser::findUpvalue(Token tok, size_t index) {
	if (index==0) return SZ_NOTFOUND;

	size_t loc = compilers[index-1]->findLocal(tok);
	if (loc != SZ_NOTFOUND) {
		bool constant = compilers[index-1]->localIsConstant(loc);
		compilers[index-1]->locals[loc].captured = true;
		return compilers[index]->addUpvalue(loc, true, constant);
	}

	size_t upv = findUpvalue(tok, index-1);
	if (upv != SZ_NOTFOUND) {
		bool constant = compilers[index-1]->upvalueIsConstant(upv);
		return compilers[index]->addUpvalue(upv, false, constant);
	}

	return SZ_NOTFOUND;
}

Chunk* Parser::currentChunk() {
	return &compiler->function->chunk;
}

void Parser::writeByte(InstCode byte) {
	currentChunk()->writeCode(byte, current.line);
}

template<typename ...Args>
void Parser::writeByte(InstCode byte, Args... bytes) {
	writeByte(byte);
	writeByte(bytes...);
}

void Parser::writeConstant(InstCode op, size_t cid) {
	currentChunk()->writeOpVar(op, cid, current.line);
}

void Parser::writeConstant(size_t cid) {
	writeConstant(OP_CONSTANT, cid);
}

void Parser::writeConstant(Value v) {
	writeConstant(compiler->addConstant(v));
}

void Parser::writeConstant(InstCode op, Value v) {
	writeConstant(op, compiler->addConstant(v));
}

size_t Parser::writeJump(OpCode inst) {
	currentChunk()->writeOpFixed(inst, 0, current.line);
	return currentChunk()->code.size();
}

size_t Parser::writeJump(OpCode inst, size_t target) {
	size_t offset = currentChunk()->code.size() - target + 1 + BIRB_FIXED_OP_SIZE;
	int result = currentChunk()->writeOpFixed(inst, offset, current.line);
	if (result != 0) error("<E> Out of instruction memory.");
	return currentChunk()->code.size();
}

void Parser::patchJump(size_t offset) {
	size_t jump = currentChunk()->code.size() - offset;
	if (jump > BIRB_FIXED_OP_MAX) {
		error("<E> Out of instruction memory.");
	}
	currentChunk()->patchOpFixed(offset-BIRB_FIXED_OP_SIZE, jump);
}

void Parser::errorCurrent(const char* message) {
	return error(&current, message);
}

void Parser::error(const char* message) {
	return error(&previous, message);
}

void Parser::error(Token *tok, const char* message) {
	if (panicMode) return;
	panicMode = true;
	fprintf(stderr, "[Line %zu] Error", tok->line);
	if (tok->isError()) {
		fprintf(stderr, " at '%.*s'", (int)tok->length, std::to_address(tok->start));
	} else if (tok->type == TOKEN_EOF) {
		fprintf(stderr, " at end");
	} else {
		fprintf(stderr, " at '%.*s'", (int)tok->length, std::to_address(tok->start));
	}
	fprintf(stderr, ": %s\n", message);
	flagError = true;
}
