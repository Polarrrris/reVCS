// CAnimManager (0x224D90-0x225AF0). Shape after animation/AnimManager.cpp of reVC, code from VCS.
// The tables of LCS (names of the animations, their ids and flags, the groups) are in the resource image now:
// CAnimManager::Data. The loader of the .ifp format (LoadAnimFile, RemoveLastAnimFile) is gone.
#include "tostring.h"
#include "animblend.h"
#include "modelinfo.h"
#include "modelindices.h"
#include "ped.h"
#include "pools.h"
#include "general.h"
#include "streaming.h"

// These stand in the files of their classes
void
CAnimManager::SetData(Data *p)
{
	data = p;
} // 0x224D80

CAnimBlock *
CAnimManager::GetAnimationBlock(const char *name)
{
	int32 i;

	for (i = 0; i < data->numAnimBlocks; i++)
		if (strcasecmp(data->animBlocks[i].name, name) == 0)
			return &data->animBlocks[i];
	return nil;
}

int32
CAnimManager::GetAnimationBlockIndex(const char *name)
{
	CAnimBlock *block = GetAnimationBlock(name);
	if (block == nil)
		return -1;
	return block - data->animBlocks;
}

CAnimBlendTree *
CAnimManager::GetAnimation(const char *name, CAnimBlock *block)
{
	int32 i;
	CAnimBlendTree *tree = &data->trees[block->firstIndex];

	for (i = 0; i < block->numAnims; i++) {
		if (strcasecmp(tree->name, name) == 0)
			return tree;
		tree++;
	}
	return nil;
}

const char *
CAnimManager::GetAnimGroupName(AssocGroupId group)
{
	return data->assocDefinitions[group].name;
}

CAnimBlendAssociation *
CAnimManager::CreateAnimAssociation(AssocGroupId group, AnimationId anim)
{
	return data->assocGroups[group].CopyAnimation(anim);
}

CAnimBlendAssociation *
CAnimManager::GetAnimAssociation(AssocGroupId group, AnimationId anim)
{
	return data->assocGroups[group].GetAnimation(anim);
}

// CAnimBlendLink::Prepend of Vice City
inline void
PrependAssociation(CAnimBlendElementGroupData *data, CAnimBlendAssociation *anim)
{
	if (data->link.next)
		data->link.next->prev = (CAnimBlendLink *)anim;
	anim->next = (CAnimBlendAssociation *)data->link.next;
	anim->prev = (CAnimBlendAssociation *)data;
	data->link.next = (CAnimBlendLink *)anim;
}

CAnimBlendAssociation *
CAnimManager::AddAnimation(RslElementGroup *group, AssocGroupId groupId, AnimationId animId)
{
	CAnimBlendAssociation *anim = CreateAnimAssociation(groupId, animId);
	CAnimBlendElementGroupData *groupData = RslElementGroupGetAnimBlend(group);
	if (anim->flags & ASSOC_MOVEMENT) {
		CAnimBlendAssociation *sync;
		for (sync = (CAnimBlendAssociation *)groupData->link.next; sync; sync = sync->next)
			if (sync->flags & ASSOC_MOVEMENT)
				break;
		if (sync) {
			anim->SyncAnimation(sync);
			anim->flags |= ASSOC_RUNNING;
		} else
			anim->Start(0.0f);
	} else
		anim->Start(0.0f);

	anim->unk_40 = 1;
	PrependAssociation(groupData, anim);
	return anim;
}

CAnimBlendAssociation *
CAnimManager::AddAnimationAndSync(
	RslElementGroup *group, CAnimBlendAssociation *sync, AssocGroupId groupId, AnimationId animId)
{
	CAnimBlendAssociation *anim = CreateAnimAssociation(groupId, animId);
	CAnimBlendElementGroupData *groupData = RslElementGroupGetAnimBlend(group);
	if (anim->flags & ASSOC_MOVEMENT && sync) {
		anim->SyncAnimation(sync);
		anim->flags |= ASSOC_RUNNING;
	} else
		anim->Start(0.0f);

	PrependAssociation(groupData, anim);
	anim->unk_40 = 1;
	return anim;
}

CAnimBlendAssociation *
CAnimManager::BlendAnimation(RslElementGroup *group, AssocGroupId groupId, AnimationId animId, float delta)
{
	CAnimBlendAssociation *anim, *movementAnim, *found;
	int32 removePrevAnim;
	found = nil;
	removePrevAnim = 0;
	movementAnim = nil;
	CAnimBlendElementGroupData *groupData = RslElementGroupGetAnimBlend(group);
	bool isMovement = GetAnimAssociation(groupId, animId)->HasFlag(ASSOC_MOVEMENT) != 0;
	bool isPartial = GetAnimAssociation(groupId, animId)->HasFlag(ASSOC_PARTIAL) != 0;

	if ((GetAnimAssociation(groupId, animId)->flags & ASSOC_INDEPENDENT) == 0)
		for (anim = (CAnimBlendAssociation *)groupData->link.next; anim; anim = anim->next) {
			if (isMovement && anim->flags & ASSOC_MOVEMENT)
				movementAnim = anim;
			if (anim->animId == animId)
				found = anim;
			else if ((anim->flags & ASSOC_INDEPENDENT) == 0) {
				if ((anim->HasFlag(ASSOC_PARTIAL) != 0) == isPartial) {
					if (anim->blendAmount > 0.0f) {
						float blendDelta = -delta * anim->blendAmount;
						if (blendDelta < anim->blendDelta || !isPartial)
							anim->blendDelta = blendDelta;
					} else
						anim->blendDelta = -1.0f;
					anim->flags |= ASSOC_DELETEFADEDOUT;
					removePrevAnim = 1;
				}
			}
		}
	if (found == nil) {
		found = AddAnimationAndSync(group, movementAnim, groupId, animId);
		if (!removePrevAnim && !isPartial) {
			found->blendAmount = 1.0f;
			return found;
		}
		found->blendDelta = delta;
		found->blendAmount = 0.0f;
	} else {
		found->blendDelta = (1.0f - found->blendAmount) * delta;
		if ((found->flags & ASSOC_RUNNING) == 0 && found->currentTime == found->hierarchy->totalLength)
			found->Start(0.0f);
	}
	return found;
}

void
CAnimManager::CreateAnimAssocGroups()
{
	uint32 i, j;

	for (i = 0; i < data->numAssocGroups; i++) {
		data->assocGroups[i].groupId = i;
		CAnimBlock *block = GetAnimationBlock(data->assocDefinitions[i].blockName);
		if (block == nil || !block->isLoaded || data->assocGroups[i].animBlock)
			continue;

		CBaseModelInfo *mi = CModelInfo::GetModelInfo(8); // the policeman
		mi->GetRslObject(); // result unused
		RslElementGroup *group = (RslElementGroup *)mi->CreateInstance();
		RslAnimBlendElementGroupInit(group);
		data->assocGroups[i].firstAnimDesc = data->assocDefinitions[i].firstDesc;
		data->assocGroups[i].CreateAssociations(
			data->assocDefinitions[i].blockName, group, data->assocDefinitions[i].numAnims);
		for (j = 0; j < data->assocGroups[i].GetNumAssociations(); j++) {
			int32 id = data->assocDescs[data->assocDefinitions[i].firstDesc + j].animId;
			data->assocGroups[i].GetAnimation(id)->flags |=
				data->assocDescs[data->assocDefinitions[i].firstDesc + j].flags;
		}
		if (IsElementGroupSkinned(group))
			RslElementGroupForAllElements(group, ElementRemoveAnimFromSkinCB, nil);
		RslElementGroupDestroy(group);
	}
}

#ifdef LCS_64
#include "../rw/DiscObjects.h"
enum { NUM_ANIM_CHUNKS = 256 }; // 139 blocks in the image
// for each block: copy of the chunk, the trees made from it
static void *gAnimChunks[NUM_ANIM_CHUNKS], *gAnimObjects[NUM_ANIM_CHUNKS];
#endif

void
CAnimManager::RemoveAnimBlock(int32 id)
{
	uint32 i;
	CAnimBlock *block = GetAnimationBlock(id);

	// the bikes share their animation ids: no ped may keep one of this block
	int32 group = -1;
	if (id == GetAnimationBlockIndex("bikes"))
		group = ASSOCGRP_BIKE_STANDARD;
	if (id == GetAnimationBlockIndex("bikeh"))
		group = ASSOCGRP_BIKE_HARLEY;
	if (id == GetAnimationBlockIndex("bikev"))
		group = ASSOCGRP_BIKE_VESPA;
	if (id == GetAnimationBlockIndex("biked"))
		group = ASSOCGRP_BIKE_DIRT;

	CPedPool *pool = CPools::ms_pPedPool;
	for (int32 j = 0; j < pool->GetSize(); j++) {
		CPed *ped = pool->GetSlot(j);
		if (ped && ped->m_rslObject) {
			CAnimBlendAssociation *assoc =
				RslAnimBlendElementGroupGetFirstAssociation((RslElementGroup *)ped->m_rslObject);
			while (assoc) {
				CAnimBlendAssociation *remove = nil;
				if (assoc->groupId == group)
					remove = assoc;
				assoc = assoc->next;
				if (remove)
					remove->Remove();
			}
		}
	}

	for (i = 0; i < data->numAssocGroups; i++)
		if (data->assocGroups[i].animBlock == block)
			data->assocGroups[i].DestroyAssociations();
	if (block->chunk) {
		for (i = 0; i < block->numAnims; i++)
			CStreaming::UnregisterPointer(&data->trees[block->firstIndex + i], 4);
		CStreaming::UnregisterPointer(&block->chunk, 4);
		cSmallHeap::msInstance.Free(block->chunk);
	}
	block->chunk = nil;
#ifdef LCS_64
	if (gAnimChunks[id]) {
		cMainMemoryManager::Instance()->Free(gAnimChunks[id]);
		cDiscObjects::FreeMemory(gAnimObjects[id]);
		gAnimChunks[id] = gAnimObjects[id] = nil;
	}
#endif
	block->isLoaded = false;
	block->refCount = 0;
}

void
CAnimManager::AddAnimBlockRef(int32 id)
{
	GetAnimationBlock(id)->refCount++;
}

void
CAnimManager::RemoveAnimBlockRef(int32 id)
{
	if (--GetAnimationBlock(id)->refCount == 0)
		CStreaming::RemoveAnim(id);
}

void
CAnimManager::RemoveAnimBlockRefWithoutDelete(int32 id)
{
	GetAnimationBlock(id)->refCount--;
}

int32
CAnimManager::GetNumRefsToAnimBlock(int32 id)
{
	return GetAnimationBlock(id)->refCount;
}

bool
CAnimManager::IsAnimPlaying(RslElementGroup *group, AnimationId anim)
{
	CAnimBlendAssociation *assoc;

	for (assoc = (CAnimBlendAssociation *)RslElementGroupGetAnimBlend(group); assoc; assoc = assoc->next)
		if (assoc->animId == anim)
			return true;
	return false;
}

void
CAnimManager::LoadAnimBlock(int32 id, void *treeList, void *chunk)
{
	uint32 i;
	CAnimBlock *block = GetAnimationBlock(id);
	CAnimBlendTree **trees = (CAnimBlendTree **)treeList;

#ifdef LCS_64
	{
		base::sChunkHeader *header = (base::sChunkHeader *)treeList - 1;
		cDiscObjects disc(header, "animation");
		trees = (CAnimBlendTree **)disc.Array(
			cDiscObjects::Address(treeList), DISC_POINTERS, block->numAnims, DISC_CAnimBlendTree);
		for (i = 0; i < (uint32)block->numAnims; i++) {
			CAnimBlendTree *tree = disc.Of(trees[i], DISC_CAnimBlendTree, 1);
			disc.Of(tree->sequences, DISC_CAnimBlendSequence, tree->numSequences);
		}
		disc.Finish();
		disc.NumUnused();
		gAnimChunks[id] = header;
		gAnimObjects[id] = disc.TakeMemory();
	}
#endif
	for (i = 0; i < block->numAnims; i++) {
		CAnimBlendTree *tree = &data->trees[block->firstIndex + i];
		*tree = *trees[i];
		CStreaming::RegisterPointer(tree, 4, true);
	}
	CreateAnimAssocGroups();
	block->chunk = chunk;
	block->isLoaded = true;
	CStreaming::RegisterPointer(&block->chunk, 4, true);
}
