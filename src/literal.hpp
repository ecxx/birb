#ifndef birb_literal_h
#define birb_literal_h

#include <string>

#include "common.hpp"

struct Token;

typedef enum {
	LIT_OK,
	LIT_EMPTY_ESCAPE,
	LIT_INV_ESCAPE,
	LIT_SHORT_HEX,
	LIT_INV_HEX,
	LIT_INV_UNICODE,
	LIT_EMPTY_UNICODE,
	LIT_INV_CODEPOINT,
	LIT_EMPTY_CHARACTER,
	LIT_LONG_CHARACTER,
	LIT_INV_UTF8,
} LiteralResult;

namespace literal {

	int hexValue(char c);
	char hexOf(int v);

	const char* getErrorMessage(LiteralResult result);
	
	LiteralResult encodeUtf8(uint32_t point, std::string &output); 
	LiteralResult decodeUtf8(std::string::iterator &pt, std::string::iterator end, uint32_t &output);
	LiteralResult decodeEscape(std::string::iterator &pt, std::string::iterator end, uint32_t &output);
	LiteralResult decodeString(Token t, std::string &output);
	LiteralResult decodeCharacter(Token t, uint32_t &output);

}

#endif