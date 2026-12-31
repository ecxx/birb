#include "scanner.hpp"

Scanner::Scanner(std::string src) {
	source = src;
	it = source.begin();
	line = 1;
}

Token Scanner::scanToken() {

	skipWhitespace();
	if (it == source.end()) return makeToken(TOKEN_EOF);

	start = it;
	char s = advance();

	if (isDigit(s)) return scanNumber();
	if (isAlpha(s)) return scanIdentifier();

	switch (s) {
		case '(': return makeToken(TOKEN_LT_PEREN);
		case ')': return makeToken(TOKEN_RT_PEREN);
		case '{': return makeToken(TOKEN_LT_BRACE);
		case '}': return makeToken(TOKEN_RT_BRACE);
		case '[': return makeToken(TOKEN_LT_SQUARE);
		case ']': return makeToken(TOKEN_RT_SQUARE);
		case ',': return makeToken(TOKEN_COMMA);
		case '.': return makeToken(TOKEN_PERIOD);
		case ':': return makeToken(TOKEN_COLON);
		case ';': return makeToken(TOKEN_SEMICOLON);

		case '+': return makeToken(match('=') ? TOKEN_PLUS_EQUAL : TOKEN_PLUS);
		case '-': return makeToken(match('=') ? TOKEN_MINUS_EQUAL : TOKEN_MINUS);
		case '*': return makeToken(match('=') ? TOKEN_STAR_EQUAL : TOKEN_STAR);
		case '/': return makeToken(match('=') ? TOKEN_SLASH_EQUAL : TOKEN_SLASH);
		case '%': return makeToken(match('=') ? TOKEN_PERCENT_EQUAL : TOKEN_PERCENT);

		case '<': return makeToken(
			match('=') ? TOKEN_LESS_EQUAL : 
			match('<') ? TOKEN_LESS_LESS : TOKEN_LESS);
		case '>': return makeToken(
			match('=') ? TOKEN_GREATER_EQUAL : 
			match('>') ? TOKEN_GREATER_GREATER : TOKEN_GREATER);;
		case '=': return makeToken(match('=') ? TOKEN_EQUAL_EQUAL : TOKEN_EQUAL);
		case '!': return makeToken(match('=') ? TOKEN_BANG_EQUAL : TOKEN_BANG);

		case '&': return makeToken(match('&') ? TOKEN_AMP_AMP : TOKEN_AMP);
		case '|': return makeToken(match('|') ? TOKEN_PIPE_PIPE : TOKEN_PIPE);
		case '^': return makeToken(TOKEN_CARET);
		case '~': return makeToken(TOKEN_TILDE);

		case '"': return scanDoubleString();
		case '\'': return scanSingleString();

	}

	return makeErrorToken(TOKEN_ERR_UNRECOGNISED);
}

Token Scanner::makeToken(TokenType t) {
	return {
		start,
		t,
		(size_t)(it-start),
		line
	};
}

Token Scanner::makeErrorToken(TokenType t) { 
	return {
		start,
		t,
		(size_t)(it-start),
		line
	};
}

char Scanner::advance() {
	return *(it++);
}

char Scanner::peek() {
	return *it;
}

bool Scanner::match(char comp) {
	return (*it==comp) && (!!*it++);
}

bool Scanner::isDigit(char c) {
	return ('0' <= c && c <= '9');
}

bool Scanner::isAlpha(char c) {
	return ('a' <= c && c <= 'z') || 
		   ('A' <= c && c <= 'Z') || 
		   (c == '_') || 
		   (c == '#');
}

void Scanner::skipWhitespace() {
	while(true) {
		if (*it == '/' && *(it+1) == '/') {
			while ((*it) && (*++it!='\n'));
		}
		if (
			(*it==' ') || 
			(*it=='\r') || 
			(*it=='\t') || 
			(*it=='\n'&&line++)
		) it++;
		else break;
	}
}

Token Scanner::scanDoubleString() {
	
	while(peek() != '"') {
		if (!*it) return makeErrorToken(TOKEN_ERR_UNT_STRING);
		if (*it=='\\') {
			if (!*++it) return makeErrorToken(TOKEN_ERR_UNT_STRING);
		}
		if (*it=='\n') line++;
		advance();
	}

	advance();
	return makeToken(TOKEN_STRING);

}

Token Scanner::scanSingleString() {

	while(peek() != '\'') {
		if (!*it) return makeErrorToken(TOKEN_ERR_UNT_STRING);
		if (*it=='\\') {
			if (!*++it) return makeErrorToken(TOKEN_ERR_UNT_STRING);
		}
		if (*it=='\n') line++;
		advance();
	}

	advance();
	return makeToken(TOKEN_STRING);

}

Token Scanner::scanNumber() {
	while (isDigit(peek())) advance(); 
	if (*it == '.') advance();
	else return makeToken(TOKEN_INTEGER);
	while (isDigit(peek())) advance();
	return makeToken(TOKEN_FLOAT);
}

Token Scanner::scanIdentifier() {

#define scanKW(str,tok)\
if((it-start == sizeof(str)-1) && std::equal(start, it, str))\
	return makeToken(tok);

	while (isDigit(peek()) || isAlpha(peek())) advance(); 

	switch(*start) {
		case 'b': 
			scanKW("break",TOKEN_BREAK); 
			break;
		case 'c': 
			scanKW("class",TOKEN_CLASS); 
			scanKW("const",TOKEN_CONST); 
			scanKW("continue",TOKEN_CONTINUE); 
			break;
		case 'e': scanKW("else",TOKEN_ELSE); break;
		case 'f': 
			scanKW("false",TOKEN_FALSE); 
			scanKW("fn",TOKEN_FN); 
			scanKW("for",TOKEN_FOR); 
			break;
		case 'i': scanKW("if",TOKEN_IF); break;
		case 'n': scanKW("nil",TOKEN_NIL); break;
		case 'p': scanKW("print",TOKEN_PRINT); break;
		case 'r': scanKW("return",TOKEN_RETURN); break;
		case 's': scanKW("super",TOKEN_SUPER); break;
		case 't': 
			scanKW("this",TOKEN_THIS);
			scanKW("true",TOKEN_TRUE);
			scanKW("tailout",TOKEN_TAILOUT);
			break;
		case 'v': scanKW("var", TOKEN_VAR); break;
		case 'w': scanKW("while", TOKEN_WHILE); break;
		default:
			break;
	}
	return makeToken(TOKEN_IDENTIFIER);

#undef scanKW
}