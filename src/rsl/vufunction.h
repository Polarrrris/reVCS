// For the functions written in assembler for vector unit 0: the results by value go straight to the address in $4,
// which is not returned in $2, and most of the functions do not start at a multiple of 8. Next to each group stands the
// same in C++ for other machines. Differences in the last bit are possible: the vector unit rounds towards zero and has
// no NaN and no denormals
#pragma once
#include "vumath.h"

#ifndef LCS_PC
#define VU_FUNCTION(name, code) \
	__asm__(".text\n.align 3\n.globl " #name "\n.ent " #name "\n" #name ":\n.set noreorder\n.set noat\n" code \
			".set at\n.set reorder\n.end " #name "\n");
#endif

#ifdef LCS_64 // the same multiplications and additions in the same order, four at a time: x86-64 and ARM64 alike
// In place, not as calls: a CVuVector goes back in registers and from there through memory, for which a small processor
// waits every time
typedef float vFloats __attribute__((vector_size(16)));
typedef int32 vInts __attribute__((vector_size(16)));
struct sRows {
	vFloats right, up, at, pos;
};
static inline vFloats
Load(const void *p)
{
	vFloats v;
	__builtin_memcpy(&v, p, 16);
	return v;
}
static inline void
Store(void *p, vFloats v)
{
	__builtin_memcpy(p, &v, 16);
}
static inline sRows
LoadRows(const cVuMatrix &m)
{
	sRows r = { Load(&m.right), Load(&m.up), Load(&m.at), Load(&m.pos) };
	return r;
}
static inline vFloats
Transform(const sRows &m, vFloats v)
{
	return m.right * v[0] + m.up * v[1] + m.at * v[2] + m.pos * v[3];
}
static inline void
Multiply(cVuMatrix *r, const cVuMatrix &a, const cVuMatrix &b) // r may be a or b
{
	const sRows m = LoadRows(a), n = LoadRows(b);
	Store(&r->right, Transform(m, n.right));
	Store(&r->up, Transform(m, n.up));
	Store(&r->at, Transform(m, n.at));
	Store(&r->pos, Transform(m, n.pos));
}
#endif
