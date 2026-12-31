// Floats of 16 bits: 1 bit sign, 5 bits exponent, 10 bits mantissa (key frames and data of the world)
#pragma once
#include "types.h"
float HalfToFloat(uint16 half); // name ours
uint16 FloatToHalf(float f); // name ours
struct CompressedFloat { // name ours
	uint16 v;
	CompressedFloat() {}
	// makes the compiler keep the temporaries in memory, as in the original
	CompressedFloat(const CompressedFloat &f) { v = f.v; }
	CompressedFloat(float f) { v = FloatToHalf(f); }
	operator float() const { return HalfToFloat(v); }
};
// name ours (the table: operator-(CompressedAnimVector const&, CompressedAnimVector const&))
uint16 SubtractHalf(uint16 a, uint16 b);
inline CompressedFloat
operator-(const CompressedFloat &a, const CompressedFloat &b)
{
	CompressedFloat r(a);
	r.v = SubtractHalf(r.v, b.v);
	return r;
}
inline CompressedFloat
operator-(const CompressedFloat &a)
{
	CompressedFloat r(0.0f);
	r.v = SubtractHalf(r.v, a.v);
	return r;
}

// Behind the operators and constructors, which therefore call them
inline float
HalfToFloat(uint16 half)
{
	uint32 f;
	if ((half & 0x7FFF) == 0) {
		f = half << 16;
		return *(float *)&f;
	}
	uint32 sign = half >> 15;
	int32 exp = half >> 10 & 0x1F;
	int32 mant = half & 0x3FF;
	f = sign << 31 | (exp + 0x70) << 23 | mant << 13;
	return *(float *)&f;
}

union FloatBits {
	int32 i;
	float f;
};

inline float
HalfToFloatBits(uint16 half)
{
	FloatBits f;
	if ((half & 0x7FFF) == 0) {
		f.i = half << 16;
		return f.f;
	}
	uint32 sign = half >> 15;
	int32 exp = half >> 10 & 0x1F;
	int32 mant = half & 0x3FF;
	f.i = sign << 31 | (exp + 0x70) << 23 | mant << 13;
	return f.f;
}

inline uint16
FloatBitsToHalf(int32 i) // name ours
{
	int32 mant = i & 0x7FFFFF;
	int32 exp = (i >> 23 & 0xFF) - 127;
	uint32 sign = (uint32)i >> 31;
	if (exp < -14) {
		exp = -15;
		mant = 0;
	} else if (exp > 15) {
		if (exp == 128) {
			exp = 16;
			if (mant) {
				if (mant & 0x40000)
					mant = (i & 0x3FF) | 0x400;
				else
					mant = i & 0x3FF;
			}
		} else {
			exp = 16;
			mant = 0;
		}
	} else
		mant >>= 13;
	return sign << 15 | (exp + 15 & 0x1F) << 10 | mant;
}

inline uint16
FloatToHalf(float f)
{
	return FloatBitsToHalf(*(int32 *)&f);
}

inline uint16
SubtractHalf(uint16 a, uint16 b)
{
	FloatBits r;
	r.f = HalfToFloatBits(a) - HalfToFloatBits(b);
	return FloatBitsToHalf(r.i);
}
