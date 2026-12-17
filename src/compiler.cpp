#include "compiler.hpp"
#include "scanner.hpp"
#include "vm.hpp"

#define P &Parser
ParseRule rules[] = {
	[TOKEN_LT_PEREN] 		= {P::group,	P::call,	PREC_MEMBER},
	[TOKEN_RT_PEREN] 		= {nullptr, 	nullptr,	PREC_NONE},
	[TOKEN_LT_BRACE] 		= {nullptr, 	nullptr,	PREC_NONE},
	[TOKEN_RT_BRACE] 		= {nullptr, 	nullptr,	PREC_NONE},
	[TOKEN_COMMA] 			= {nullptr,		nullptr,	PREC_NONE},
	[TOKEN_PERIOD]			= {nullptr, 	nullptr,	PREC_NONE},
	[TOKEN_COLON]			= {nullptr,		nullptr,	PREC_NONE},
	[TOKEN_SEMICOLON]		= {nullptr,		nullptr,	PREC_NONE},
	[TOKEN_PLUS] 			= {nullptr,		P::binary,	PREC_TERM},
	[TOKEN_MINUS]			= {P::unary, 	P::binary,	PREC_TERM},
	[TOKEN_STAR]			= {nullptr,		P::binary,	PREC_FACTOR},
	[TOKEN_SLASH]			= {nullptr,		P::binary,	PREC_FACTOR},
	[TOKEN_PERCENT]			= {nullptr,		nullptr,	PREC_FACTOR},
	[TOKEN_LESS] 			= {nullptr, 	P::binary,	PREC_COMP},
	[TOKEN_LESS_EQUAL] 		= {nullptr, 	P::binary,	PREC_COMP},
	[TOKEN_LESS_LESS] 		= {nullptr,		nullptr,	PREC_NONE},
	[TOKEN_GREATER] 		= {nullptr,		P::binary,	PREC_COMP},
	[TOKEN_GREATER_EQUAL]	= {nullptr, 	P::binary,	PREC_COMP},
	[TOKEN_GREATER_GREATER]	= {nullptr,		nullptr,	PREC_NONE},
	[TOKEN_EQUAL]			= {nullptr,		nullptr,	PREC_NONE},
	[TOKEN_EQUAL_EQUAL]		= {nullptr,		P::binary,	PREC_EQ},
	[TOKEN_BANG]			= {P::unary,	nullptr,	PREC_UNARY},
	[TOKEN_BANG_EQUAL]		= {nullptr,		P::binary,	PREC_EQ},
	[TOKEN_PIPE]			= {nullptr,		nullptr,	PREC_NONE},
	[TOKEN_PIPE_PIPE]		= {nullptr,		P::binary,	PREC_LOGIC_OR},
	[TOKEN_AMP]				= {nullptr,		nullptr,	PREC_NONE},
	[TOKEN_AMP_AMP]			= {nullptr,		P::binary,	PREC_LOGIC_AND},	
	[TOKEN_CARET]			= {nullptr,		nullptr,	PREC_NONE},
	[TOKEN_TILDE]			= {nullptr,		nullptr,	PREC_NONE},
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
	[TOKEN_SUPER]			= {nullptr,		nullptr,	PREC_NONE},
	[TOKEN_THIS]			= {nullptr,		nullptr,	PREC_NONE},
	[TOKEN_PRINT]			= {nullptr,		nullptr,	PREC_NONE},
	[TOKEN_IDENTIFIER]		= {P::variable,	nullptr,	PREC_NONE},
	[TOKEN_INTEGER]			= {P::integer,	nullptr,	PREC_NONE},	
	[TOKEN_FLOAT]			= {P::decimal,	nullptr,	PREC_NONE},
	[TOKEN_STRING]			= {P::string,	nullptr,	PREC_NONE},
	[TOKEN_CHAR]			= {nullptr,		nullptr,	PREC_NONE},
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
	writeByte(OP_NIL);
	writeByte(OP_RETURN);
	return compiler->endCompile();
}

void Parser::parsePrecedence(Precedence prec) {
	advance();

	assignFlag = prec <= PREC_ASSIGN;
	ParseFn prefix = rules[previous.type].prefix;
	if (prefix == nullptr) {
		return error("Expected expression.");
	}
	prefix(*this);

	while (prec <= rules[current.type].precedence) {
		advance();
		ParseFn infix = rules[previous.type].infix;
		infix(*this);
	}

	if (assignFlag && match(TOKEN_EQUAL)) {
		error("Invalid assignment target.");
	}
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
		case TOKEN_EQUAL_EQUAL: return writeByte(OP_EQUAL);
		case TOKEN_LESS: return writeByte(OP_LESS);
		case TOKEN_GREATER: return writeByte(OP_GREATER);
		case TOKEN_BANG_EQUAL: return writeByte(OP_EQUAL, OP_LNOT);
		case TOKEN_LESS_EQUAL: return writeByte(OP_GREATER, OP_LNOT);
		case TOKEN_GREATER_EQUAL: return writeByte(OP_LESS, OP_LNOT);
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
	size_t loopStart = currentChunk()->code->size();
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
	size_t loopStart = currentChunk()->code->size();
	if (match(TOKEN_SEMICOLON)) {
		writeByte(OP_TRUE);
	} else {
		expr();
		consume(TOKEN_SEMICOLON, "Expect ';' after loop condition.");
	}
	size_t loopExit = currentChunk()->code->size();
	size_t e_jmp = writeJump(OP_J_FALSE);
	writeByte(OP_POP);
	if (!match(TOKEN_RT_PEREN)) {
		size_t bodyJump = writeJump(OP_JMP);
		size_t incrementStart = currentChunk()->code->size();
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
	
	if (arg != -1) {
		if (assignFlag && match(TOKEN_EQUAL)) {
			if (compiler->isConstant(arg)) {
				error(&tok, "Attempted assignment of constant variable.");
			}
			expr();
			writeLocalSet(arg);
		} else {
			writeLocalRead(arg);
		}
	} else {
		arg = identifierConstant(&tok);
		if (assignFlag && match(TOKEN_EQUAL)) {
			StringObject* ob = (StringObject*) currentChunk()->values->at(arg).val._obj;
			if (known_constants.find(ob) != known_constants.end()) {
				error(&tok, "Attempted assignment of constant variable.");
			}
			expr();
			writeGlobalSet(arg);
		} else {
			writeGlobalRead(arg);
		}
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
		StringObject* ob = (StringObject*) currentChunk()->values->at(iden).val._obj;
		if (known_constants.find(ob) != known_constants.end()) {
			error("Redeclaration of constant variable.");
		}
		if (constant) known_constants.insert(ob);
		return iden;
	}
}

void Parser::varDefine(size_t glob) {
	if (compiler->scope) return compiler->initialised();
	writeGlobalDefine(glob);
}

void Parser::fnDecl() {
	size_t glob = varName("Expect function name.", false);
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
	writeConstant(Value(fn));
	
}

void Parser::call() {
	uint8_t argc = args();
	compiler->lastCall = currentChunk()->code->size();
	writeByte(OP_CALL, argc);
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
		writeByte(OP_NIL, OP_RETURN);
	} else {
		expr();
		consume(TOKEN_SEMICOLON, "Expected ';' after return value");
		writeByte(OP_RETURN);
	}
}

void Parser::tailStmt() {
	if (compiler->function->type == FNTYPE_SCRIPT) 
		return error("Tail-out statement invalid in main script.");

	parsePrecedence(PREC_MEMBER);
	size_t loc = currentChunk()->code->size() - 2;
	if (currentChunk()->code->size() < 2 || compiler->lastCall != loc) {
		error("Invalid tail-out expression.");
	}
	(*currentChunk()->code)[loc] = OP_TAIL;
	consume(TOKEN_SEMICOLON, "Expected ';' after return call");
	writeByte(OP_RETURN);
}

size_t Parser::identifierConstant() {
	return identifierConstant(&previous);
}

size_t Parser::identifierConstant(Token* tok) {
	Object* obj = StringObject::intern(tok->start, tok->start + tok->length);
	return compiler->addConstant(Value(obj));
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
	writeConstant(Value(std::stoll(temp)));
}

void Parser::decimal() {
	std::string temp(previous.start, previous.start + previous.length);
	writeConstant(Value(std::stod(temp)));;
}

void Parser::string() {
	Object *obj = StringObject::intern(
		previous.start+1, 
		previous.start+previous.length-1
	);
	writeConstant(Value(obj));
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

Chunk* Parser::currentChunk() {
	return compiler->function->chunk;
}

void Parser::writeByte(InstCode byte) {
	currentChunk()->writeCode(byte, current.line);
}

template<typename ...Args>
void Parser::writeByte(InstCode byte, Args... bytes) {
	writeByte(byte);
	writeByte(bytes...);
}

void Parser::writeConstant(size_t cid) {
	currentChunk()->writeConstant(cid, current.line);
}

void Parser::writeConstant(Value v) {
	writeConstant(compiler->addConstant(v));
}

void Parser::writeGlobalDefine(size_t cid) {
	currentChunk()->writeConstant(cid, current.line, OP_DEFGLOB, OP_DEFGLOB_LONG);
}

void Parser::writeGlobalRead(size_t cid) {
	currentChunk()->writeConstant(cid, current.line, OP_GETGLOB, OP_GETGLOB_LONG);
}

void Parser::writeGlobalSet(size_t cid) {
	currentChunk()->writeConstant(cid, current.line, OP_SETGLOB, OP_SETGLOB_LONG);
}

void Parser::writeLocalRead(size_t cid) {
	currentChunk()->writeConstant(cid, current.line, OP_GETLOCAL, OP_GETLOCAL_LONG);
}

void Parser::writeLocalSet(size_t cid) {
	currentChunk()->writeConstant(cid, current.line, OP_SETLOCAL, OP_SETLOCAL_LONG);
}

size_t Parser::writeJump(OpCode inst) {
	currentChunk()->writeConstantLong(0, current.line, inst);
	return currentChunk()->code->size();
}

size_t Parser::writeJump(OpCode inst, size_t target) {
	size_t offset = currentChunk()->code->size() - target + 1 + BIRB_CHUNK_CONST_LONG_SZ;
	int result = currentChunk()->writeConstantLong(offset, current.line, inst);
	if (result != 0) error("<E> Out of instruction memory.");
	return currentChunk()->code->size();
}

void Parser::patchJump(size_t offset) {
	size_t jump = currentChunk()->code->size() - offset;
	if (jump >= BIRB_CHUNK_CONST_LONG_MAX) {
		error("<E> Out of instruction memory.");
	}
	size_t _j = jump;
	for (size_t i = offset-3; i < offset; i++) {
		(*currentChunk()->code)[i] = (InstCode) _j&255;
		_j >>= BIRB_CHUNK_INST_SIZE;
	}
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
	fprintf(stderr, "[Line %d] Error", tok->line);
	if (tok->isError()) {
		fprintf(stderr, " at '%.*s'", tok->length, tok->start);
	} else if (tok->type == TOKEN_EOF) {
		fprintf(stderr, " at end");
	} else {
		fprintf(stderr, " at '%.*s'", tok->length, tok->start);
	}
	fprintf(stderr, ": %s\n", message);
	flagError = true;
}


// compiler stuff
Compiler::Compiler(Parser* p, FunctionType t) {
	parser = p;
	function = new FunctionObject(t);

	locals.push_back({
		{std::string::iterator(), TOKEN_IDENTIFIER, 0, 0}, 
		0
	});

	if (t == FNTYPE_FN) {
		function->name = StringObject::intern(parser->previous.start, parser->previous.start + parser->previous.length);
	}
}

Compiler::~Compiler() {
}

FunctionObject* Compiler::endCompile() {
	return function;
}

void Compiler::scopeUp() {
	scope++;
}

void Compiler::scopeDown() {
	scope--;
	while (locals.size() && locals.back().depth > scope) {
		parser->writeByte(OP_POP);
		locals.pop_back();
	}
}

void Compiler::loopUp() {
	loopScope++;
	scopeUp();
}

void Compiler::loopDown() {
	loopScope--;
	scopeDown();
}

void Compiler::addLocal(Token t, bool constant) {
	for (std::vector<Local>::reverse_iterator it = locals.rbegin(); it != locals.rend(); it++) {
		if (it->depth != -1 && it->depth < scope) break;
		if (parser->previous.equal(it->name)) {
			parser->error("Variable defined twice in this scope");
		}
	}

	if (locals.size() == BIRB_CHUNK_CONST_LONG_MAX) {
		parser->error("Too many local variables.");
	} else {
		locals.push_back({t, -1, constant});
	}
}

size_t Compiler::findLocal(Token tok) {
	for (std::vector<Local>::reverse_iterator it = locals.rbegin(); it != locals.rend(); it++) {
		if (tok.equal(it->name)) {
			if (it->depth == -1) {
    			parser->error("Access of variable during initialisation.");
    		}
			return std::distance(it, locals.rend()) - 1;
		}
	}
	return -1;
}

bool Compiler::isConstant(size_t local) {
	return locals[local].constant;
}

size_t Compiler::addConstant(Value value) {
	if (value_table.find(value) == value_table.end()) {
		size_t val = function->chunk->addConstant(value);
		value_table[value] = val;
	}
	return value_table[value];
}

void Compiler::initialised() {
	if (scope == 0) return;
	locals[locals.size()-1].depth = scope;
}