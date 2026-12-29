#ifndef birb_debug_h
#define birb_debug_h

#include "common.hpp"

struct Chunk;

void debugChunkCode(Chunk* chunk);
size_t debugInst(Chunk* chunk, size_t offset);

size_t debugInstSimple(const char* name, size_t offset);
size_t debugInstConstant(const char* name, Chunk* chunk, size_t offset);
size_t debugInstJump(const char* name, Chunk* chunk, size_t offset);
size_t debugInstByte(const char* name, Chunk* chunk, size_t offset);
size_t debugInstVarInt(const char* name, Chunk* chunk, size_t offset);
size_t debugInstClosure(const char* name, Chunk* chunk, size_t offset);
size_t debugInstInvoke(const char* name, Chunk* chunk, size_t offset);

void debugChunkValues(Chunk* chunk);

#endif