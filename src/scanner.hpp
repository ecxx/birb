#ifndef birb_scanner_h
#define birb_scanner_h

#include <string>

#include "common.hpp"
#include "token.hpp"

struct Scanner {

	std::string source;
	std::string::iterator start;
	std::string::iterator it;
	size_t line;

	Scanner(std::string src);

	Token scanToken();

	Token makeToken(TokenType t);
	Token makeErrorToken(TokenType t);

	char advance();
	char peek();
	bool match(char comp);
	static bool isDigit(char s);
	static bool isAlpha(char s);

	void skipWhitespace();

	Token scanDoubleString();
	Token scanSingleString();
	Token scanNumber();
	Token scanIdentifier();

};

#endif