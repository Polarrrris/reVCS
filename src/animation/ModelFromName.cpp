// ModelFromName.cpp: finds the model of an animation group by its name (new in LCS; called by
// CAnimBlendAssocGroup::CreateAssociations)
#include "modelinfo.h"

extern const char *IGnames[]; // 0x48A048: "plr", "plr2" ... "plr16"
extern const char *CSnames[]; // 0x48A090: "csplr" ... "csplr12" and more, ends with an empty text; names ours
char gPlayerModelName[8] = "plr"; // 0x487408, the clothes of the player; name ours

CBaseModelInfo *
GetModelFromName(const char *name)
{
	uint32 key = CKeyGen::GetUppercaseKey(name);
	uint32 playerKey = CKeyGen::GetUppercaseKey(gPlayerModelName);
	if (key == CKeyGen::GetUppercaseKey("csplr")) {
		for (int32 i = 0; *CSnames[i] != '\0'; i++) {
			if (playerKey == CKeyGen::GetUppercaseKey(IGnames[i])) {
				name = CSnames[i];
				break;
			}
		}
	}
	key = CKeyGen::GetUppercaseKey(name);
	for (int32 i = 0; i < CModelInfo::GetNumModelInfos(); i++) {
		CBaseModelInfo *mi = CModelInfo::GetModelInfo(i);
		if (mi && mi->GetRslObject() && RslObjectGetType(mi->GetRslObject()) == RSL_ELEMENTGROUP &&
			mi->m_nameKey == key)
			return mi;
	}
	return nil;
}
