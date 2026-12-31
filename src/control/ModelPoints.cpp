// Points of the models, from the resource image. Names ours
#include "tostring.h"
#include "general.h"
#include "modelpoints.h"

cModelPoints::cModelPoints() { data = nil; }

cModelPoints::~cModelPoints() {}

void
cModelPoints::SetData(void *p)
{
	data = (sData *)p;
}

#ifdef LCS_LIBRW
static inline int32
ToLower(int32 c)
{
	return c >= 'A' && c <= 'Z' ? c + 32 : c;
}
#else
static inline int32
ToLower(int32 c)
{
	int32 lower = c + 32;
	if (((_ctype_ + 1)[c] & 1) == 0)
		lower = c;
	return lower;
}
#endif

sModelPoint *
cModelPoints::Find(int32 list, int32 nth, int32 type, int32 number, int32 letter)
{
	sList *pList = &data->lists[list];
	int32 found = 0;
	for (int32 i = 0; i < pList->num; i++) {
		sModelPoint *pPoint = pList->GetPoint(i);
		if (pPoint->type == type && (pPoint->number == number || number < 0) &&
			(ToLower(pPoint->letter) == ToLower(letter) || letter < 0)) {
			if (found == nth)
				return pPoint;
			found++;
		}
	}
	return nil;
}
