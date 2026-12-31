// The places that belong to a model (beds, chairs, tables and the like, each with a type, a number and a letter); names
// ours
#pragma once
#include "vector.h"
#include "singleton.h"

struct sModelPoint { // size 0x30
	uint8 type, number;
	int8 letter;
	CVector pos; // 0x10
	float heading; // 0x20
};
class cModelPoints : public base::cSingleton<cModelPoints> {
public: // pointer 0x48FF48, CreateInstance 0x475FA0
	struct sList {
		int32 num;
		sModelPoint *points;
		sModelPoint *GetPoint(uint8 i) { return &points[i]; }
	};
	struct sData {
		int32 unk_0;
		sList lists[64];
	} *data; // 0xC
	sModelPoint *Find(int32 list, int32 nth, int32 type, int32 number, int32 letter); // 0x1B5158, -1: any
	int32 Count(int32 list, int32 type, int32 number); // -1: any
	int32 Count(int32 list, int32 type, int32 number, const char *letter);
	cModelPoints(); // 0x1B50F0
	~cModelPoints(); // 0x1B5108
	void SetData(void *p); // 0x1B5150
};
