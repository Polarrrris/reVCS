// CAnimBlendAssocGroup (0x1B9818-0x1B9FF0). Shape after animation/AnimBlendAssocGroup.cpp of reVC, code from LCS
#include "animblend.h"
#include "general.h"
#include "modelinfo.h"

extern const char *IGnames[]; // 0x48A048: "plr", "plr2" ... "plr16"
extern const char *CSnames[]; // 0x48A090: "csplr" ... "csplr12" and more, ends with an empty text; names ours

CAnimBlendAssocGroup::CAnimBlendAssocGroup()
{
	animBlock = nil;
	firstAnimDesc = -1;
	assocList = nil;
	numAssociations = 0;
}

CAnimBlendAssocGroup::~CAnimBlendAssocGroup() { DestroyAssociations(); }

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

// a block of a cutscene: every animation belongs to the model of the same name
void
CAnimBlendAssocGroup::CreateAssociations(const char *blockName)
{
	int32 i;

	if (assocList)
		DestroyAssociations();

	animBlock = CAnimManager::Instance()->GetAnimationBlock(blockName);
	assocList = new CAnimBlendAssociation[animBlock->numAnims];
	numAssociations = 0;
	for (i = 0; i < animBlock->numAnims; i++) {
		CAnimBlendTree *anim = CAnimManager::Instance()->GetAnimation(i + animBlock->firstIndex);
		CBaseModelInfo *model = GetModelFromName(anim->name);
		if (!model) {
			numAssociations++;
			continue;
		} else {
			RslElementGroup *clump = (RslElementGroup *)model->CreateInstance();
			RslAnimBlendElementGroupInit(clump);
			assocList[i].Init(clump, anim, false, true);
			if (IsElementGroupSkinned(clump))
				RslElementGroupForAllElements(clump, ElementRemoveAnimFromSkinCB, nil);
			RslElementGroupDestroy(clump);
			assocList[i].SetAnimId(i + firstAnimDesc);
			assocList[i].SetGroupId(groupId);
		}
		numAssociations++;
	}
	numAssociations = animBlock->numAnims;
}

// the same with a table that gives the model for each animation
void
CAnimBlendAssocGroup::CreateAssociations(
	const char *blockName, const char *animNames, const char *modelNames, int32 stride)
{
	int32 i, j;

	if (modelNames == nil) {
		CreateAssociations(blockName);
		return;
	}
	if (assocList)
		DestroyAssociations();

	animBlock = CAnimManager::Instance()->GetAnimationBlock(blockName);
	assocList = new CAnimBlendAssociation[animBlock->numAnims];
	numAssociations = 0;
	for (i = 0; i < animBlock->numAnims; i++) {
		CAnimBlendTree *anim = CAnimManager::Instance()->GetAnimation(i + animBlock->firstIndex);
		int32 index = -1;
		const char *name = animNames;
		for (j = 0; j < animBlock->numAnims; j++, name += stride)
			if (strcasecmp(anim->name, name) == 0)
				index = j;
		if (index != -1) {
			CBaseModelInfo *model = GetModelFromName(&modelNames[stride * index]);
			if (model) {
				RslElementGroup *clump = (RslElementGroup *)model->CreateInstance();
				RslAnimBlendElementGroupInit(clump);
				assocList[numAssociations].Init(clump, anim, true, true);
				if (IsElementGroupSkinned(clump))
					RslElementGroupForAllElements(clump, ElementRemoveAnimFromSkinCB, nil);
				RslElementGroupDestroy(clump);
				assocList[numAssociations].SetAnimId(i + firstAnimDesc);
				assocList[numAssociations].SetGroupId(groupId);
				numAssociations++;
			}
		}
	}
}

// the names of the animations and their ids come from the descriptions of CAnimManager
void
CAnimBlendAssocGroup::CreateAssociations(const char *blockName, RslElementGroup *group, int32 numAssocs)
{
	int32 i;
	bool useIdleRoot;

	if (assocList)
		DestroyAssociations();

	animBlock = CAnimManager::Instance()->GetAnimationBlock(blockName);
	assocList = new CAnimBlendAssociation[numAssocs];
	useIdleRoot = true;
	if (blockName &&
		(strcasecmp(blockName, "ped") == 0 || strcasecmp(blockName, "fight") == 0 ||
			strcasecmp(blockName, "swim") == 0 || strcasecmp(blockName, "driveby") == 0))
		useIdleRoot = false;
	numAssociations = 0;
	for (i = 0; i < numAssocs; i++) {
		const char *name = CAnimManager::Instance()->GetAnimAssocDesc(i + firstAnimDesc)->name;
		CAnimBlendTree *anim = CAnimManager::Instance()->GetAnimation(name, animBlock);
		assocList[i].Init(group, anim, false, useIdleRoot);
		assocList[i].SetAnimId(i + CAnimManager::Instance()->GetAnimAssocDesc(firstAnimDesc)->animId);
		assocList[i].SetGroupId(groupId);
		numAssociations++;
	}
	numAssociations = numAssocs;
}

void
CAnimBlendAssocGroup::DestroyAssociations()
{
	if (assocList) {
		delete[] assocList;
		assocList = nil;
		numAssociations = 0;
		animBlock = nil;
	}
}

CAnimBlendAssociation *
CAnimBlendAssocGroup::GetAnimation(const char *name)
{
	for (int32 i = 0; i < numAssociations; i++)
		if (!CGeneral::faststricmp(assocList[i].hierarchy->name, name))
			return &assocList[i];
	for (int32 i = 0; i < numAssociations; i++)
		; // a debug listing of the names in the original
	return nil;
}

CAnimBlendAssociation *
CAnimBlendAssocGroup::GetAnimation(uint32 id)
{
	id -= CAnimManager::Instance()->GetAnimAssocDesc(firstAnimDesc)->animId;
	return &assocList[id];
}

CAnimBlendAssociation *
CAnimBlendAssocGroup::CopyAnimation(const char *name)
{
	CAnimBlendAssociation *anim = GetAnimation(name);
	if (anim)
		return new CAnimBlendAssociation(*anim);
	return nil;
}

CAnimBlendAssociation *
CAnimBlendAssocGroup::CopyAnimation(uint32 id)
{
	CAnimBlendAssociation *anim = GetAnimation(id);
	if (anim)
		return new CAnimBlendAssociation(*anim);
	return nil;
}
