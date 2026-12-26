#include <algorithm>

#include "token.hpp"

bool Token::isError() {
	return type >= TOKEN_ERROR;
}

const char* Token::getErrorMessage() {
	switch (type) {
		case TOKEN_ERR_UNRECOGNISED:
			return "Unrecognised Token";
		case TOKEN_ERR_UNT_STRING:
			return "Unterminated String";
		case TOKEN_ERR_UNT_CHAR:
			return "Unterminated Character";
		default:
			return "Unknown Error";
	}
}

bool Token::equal(Token other) {
	// for equal identifier only.
	if (length != other.length) return false;
	return std::equal(start, start+length, other.start);
}