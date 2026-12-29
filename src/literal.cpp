#include "literal.hpp"

#include "token.hpp"

using namespace literal;

int literal::hexValue(char c) {
	if ('0' <= c && c <= '9') return c-'0';
	if ('A' <= c && c <= 'F') return c-'A'+10;
	if ('a' <= c && c <= 'f') return c-'a'+10;
	return -1;
}

char literal::hexOf(int v) {
	if (v < 0 || v > 15) return '\0';
	if (v < 10) return (v + '0');
	return ((v-10) + 'a');
}

const char* literal::getErrorMessage(LiteralResult result) {
	switch (result) {
		case LIT_EMPTY_ESCAPE: return "Empty escape sequence";
		case LIT_INV_ESCAPE: return "Invalid escape sequence";
		case LIT_SHORT_HEX: return "Empty or short hex escape sequence";
		case LIT_INV_HEX: return "Invalid hex escape sequence";
		case LIT_INV_UNICODE: return "Invalid unicode escape sequence";
		case LIT_EMPTY_UNICODE: return "Empty unicode codepoint";
		case LIT_INV_CODEPOINT: return "Invalid unicode codepoint";
		case LIT_EMPTY_CHARACTER: return "Empty character char string";
		case LIT_LONG_CHARACTER: return "Multiple characters in char string";
		case LIT_INV_UTF8: return "Invalid UTF8 character";
		default: return "";
	}
}

LiteralResult literal::encodeUtf8(uint32_t point, std::string &output) {
	if (point > 0x10FFFF) return LIT_INV_CODEPOINT;
	if (0xD800 <= point && point <= 0xDFFF) return LIT_INV_CODEPOINT;
	if (point <= 0x7F) {
		output += (char)point;
	} else if (point <= 0x7FF) {
		output += (char)(0xC0 | (point>>6));
		output += (char)(0x80 | (point&0x3F));
	} else if (point <= 0xFFFF) {
		output += (char)(0xE0 | (point>>12));
		output += (char)(0x80 | ((point>>6)&0x3F));
		output += (char)(0x80 | (point&0x3F));
	} else {
		output += (char)(0xF0 | (point>>18));
		output += (char)(0x80 | ((point>>12)&0x3F));
		output += (char)(0x80 | ((point>>6)&0x3F));
		output += (char)(0x80 | (point&0x3F));
	}
	return LIT_OK;
}

LiteralResult literal::decodeEscape(std::string::iterator &pt, std::string::iterator end, uint32_t &output) {
	if (pt >= end) return LIT_EMPTY_ESCAPE;
	switch (*pt) {
		case 'n':  output = '\n'; return LIT_OK;
		case 't':  output = '\t'; return LIT_OK;
		case 'r':  output = '\r'; return LIT_OK;
		case '0':  output = '\0'; return LIT_OK;
		case '\\': output = '\\'; return LIT_OK;
		case '\'': output = '\''; return LIT_OK;
		case '"':  output = '"'; return LIT_OK;
		case 'x': {
			if (pt + 2 >= end) return LIT_SHORT_HEX;
			int hi = literal::hexValue(pt[1]);
			int lo = literal::hexValue(pt[2]);
			if (hi < 0 || lo < 0) return LIT_INV_HEX;
			uint32_t val = hi * 16 + lo;
			if (val > 0x7F) return LIT_INV_HEX;
			output = val;
			pt += 2;
			return LIT_OK;
		}
		case 'u': {
			pt++;
			if (pt >= end || *pt != '{') return LIT_INV_UNICODE;
			pt++;
			uint32_t cp = 0;
			int digits = 0;
			while (true) {
				if (pt >= end) return LIT_INV_UNICODE;
				if (*pt == '}') break;
				int d = literal::hexValue(*pt);
				if (d < 0) return LIT_INV_HEX;
				if (++digits > 6) return LIT_INV_UNICODE;
				cp = (cp << 4) | d;
				pt++;
			}
			if (digits == 0) return LIT_EMPTY_UNICODE;
			if (cp > 0x10FFFF) return LIT_INV_CODEPOINT;
			if (0xD800 <= cp && cp <= 0xDFFF) return LIT_INV_CODEPOINT;
			output = cp;
			return LIT_OK;
		}
		default: return LIT_INV_ESCAPE;
	}
}

LiteralResult literal::decodeUtf8(std::string::iterator &pt, std::string::iterator end, uint32_t &output) {
	unsigned char b = (unsigned char) *pt;
	int len;
	uint32_t minVal, cp;

	if (b <= 0x7F) {
		output = b; return LIT_OK;
	} else if ((b & 0xE0) == 0xC0) {
		len = 2; cp = b & 0x1F; minVal = 0x80;
	} else if ((b & 0xF0) == 0xE0) {
		len = 3; cp = b & 0x0F; minVal = 0x800;
	} else if ((b & 0xF8) == 0xF0) {
		len = 4; cp = b & 0x07; minVal = 0x10000;
	} else return LIT_INV_UTF8;

	while (--len) {
		pt++;
		if (pt >= end) return LIT_INV_UTF8;
		b = (unsigned char) *pt;
		if ((b & 0xC0) != 0x80) return LIT_INV_UTF8;
		cp = (cp << 6) | (b & 0x3F);
	}

	if (cp < minVal) return LIT_INV_UTF8;
	if (cp > 0x10FFFF) return LIT_INV_UTF8;
	if (0xD800 <= cp && cp <= 0xDFFF) return LIT_INV_UTF8;

	output = cp; return LIT_OK;
}

LiteralResult literal::decodeString(Token t, std::string &output) {
	output.clear();

	auto start = t.start+1;
	auto end = t.start+t.length-1;
	uint32_t cp;
	
	for (auto pt = start; pt < end; pt++) {
		LiteralResult res;
		if (*pt != '\\') {
			res = decodeUtf8(pt, end, cp);
		} else {
			pt++;
			res = decodeEscape(pt, end, cp);
		}
		if (res != LIT_OK) return res;
		res = encodeUtf8(cp, output);
		if (res != LIT_OK) return res;
	}

	return LIT_OK;

}

LiteralResult literal::decodeCharacter(Token t, uint32_t &output) {
	auto end = t.start+t.length-1;
	auto pt = t.start+1;

	if (pt >= end) return LIT_EMPTY_CHARACTER;
	if (*pt == '\\') {
		pt++;
		LiteralResult res = decodeEscape(pt, end, output);
		if (res != LIT_OK) return res;
	} else {
		LiteralResult res = decodeUtf8(pt, end, output);
		if (res != LIT_OK) return res;
	}
	
	if (++pt != end) return LIT_LONG_CHARACTER;

	return LIT_OK;

}