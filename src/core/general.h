// CGeneral
#pragma once
#include "types.h"
#ifdef LCS_LIBRW
#include "rsl.h" // the headers of C++ that librw includes must not see the macros below
#endif
#ifndef LCS_PC
#define DEGTORAD(x) ((x) * 3.1415927f / 180.0f)
#endif
#ifndef LCS_LIBRW
extern const char _ctype_[]; // 0x3CD790, table of the C library; bit 1 = lower case
// the cutscene code calls the function (0x356290), CAnimBlendAssocGroup::GetAnimation has the macro of ctype.h
#ifndef ISLOWER_FUNCTION
#define islower(c) ((_ctype_ + 1)[c] & 2) // a macro in CAnimBlendAssocGroup::GetAnimation
#endif
#else
#undef islower
#define islower(c) ((c) >= 'a' && (c) <= 'z')
#endif
#define ToUpper(c) (islower(c) ? (char)((c) - 'a' + 'A') : (c)) // a macro: the character is read again for each use
class CGeneral {
public:
	// false if equal, as in Vice City (from the frontend tree)
	static bool faststrcmp(const char *str1, const char *str2)
	{
		for (; *str1; str1++, str2++)
			if (*str1 != *str2)
				return true;
		return *str2 != '\0';
	}
	static bool faststrncmp(const char *str1, const char *str2, uint32 count)
	{
		for (uint32 i = 0; i < count; i++, str1++, str2++) {
			if (*str1 != *str2)
				return true;
			if (*str1 == '\0')
				return false;
		}
		return false;
	}
	static bool faststricmp(const char *str1, const char *str2)
	{
		for (; *str1; str1++, str2++) {
			char c1 = ToUpper(*str1);
			char c2 = ToUpper(*str2);
			if (c1 != c2)
				return true;
		}
		if (*str2)
			return true;
		return false;
	}
	static float GetAngleBetweenPoints(float x1, float y1, float x2, float y2);
	// 0 to 2 pi
	static float GetATanOfXY(float x, float y)
	{
		float a = atan2f(y, x);
		if (a < 0.0f)
			a += TWOPI;
		return a;
	}
	static float LimitAngle(float angle);
	static float GetRadianAngleBetweenPoints(float x1, float y1, float x2, float y2)
	{
		return atan2f(x2 - x1, y1 - y2);
	}
	static float LimitRadianAngle(float angle);
	static uint16 GetNodeHeadingFromVector(float x, float y);
	static bool SolveQuadratic(float a, float b, float c, float &root1, float &root2);
	static uint16 GetRandomNumber() { return base::Random(); }
	static void SetRandomSeed(int32 seed) { base::SeedRandom(seed); }
	static bool GetRandomChance(float chance) { return base::RandomReal() <= chance; } // name ours
	static bool GetRandomTrueFalse() { return GetRandomNumber() & 1; }

	// references: proven by CPedShelterAttractor::GetDisplacement, ComputeAttractHeading and RenderOneRainStreak
	PC_ONLY(__attribute__((noipa))) static float GetRandomNumberInRange(const float &low, const float &high)
	{
		return low + (high - low) * base::RandomReal();
	}
	static int32 GetRandomNumberInRange(int32 low, int32 high)
	{
		return low + (int32)(((uint64)(uint32)base::Random() * (high - low)) >> 31);
	}
	// name ours; has to be spelled with two returns (movn)
	static bool GetRandomOneInTwo()
	{
		if (GetRandomNumberInRange(0, 2) == 0)
			return true;
		return false;
	}
};
// name ours: takes references of two types (CGangs::SetAccuracy stores its byte on the stack without need)
template<class T, class U> inline T
MinV2(const T &a, const U &b)
{
	return a > b ? b : a;
}
template<class T, class U> inline T
MaxV2(const T &a, const U &b)
{
	return a < b ? b : a;
}
