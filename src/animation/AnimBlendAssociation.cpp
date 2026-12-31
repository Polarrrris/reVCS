// CAnimBlendAssociation (0x172D80-0x173330; UpdateTime and UpdateBlend at 0x1413D0). Shape after
// animation/AnimBlendAssociation.cpp of reVC, code from LCS
#include "animblend.h"
#include "bones.h"

CAnimBlendAssociation::CAnimBlendAssociation()
{
	flags = 0;
	timeStep = 0.0f;
	blendAmount = 1.0f;
	unk_14 = 0;
	nodes = nil;
	blendDelta = 0.0f;
	currentTime = 0.0f;
	speed = 1.0f;
	animId = -1;
	callbackType = 0;
	unk_40 = 0;
	next = nil;
	prev = nil;
}

CAnimBlendAssociation::CAnimBlendAssociation(CAnimBlendAssociation &other)
{
	timeStep = 0.0f;
	blendAmount = 1.0f;
	unk_14 = 0;
	nodes = nil;
	blendDelta = 0.0f;
	currentTime = 0.0f;
	speed = 1.0f;
	callbackType = 0;
	next = nil;
	prev = nil;
	Init(other);
}

CAnimBlendAssociation::~CAnimBlendAssociation()
{
	FreeAnimBlendNodeArray();
	if (prev)
		prev->next = next;
	if (next)
		next->prev = prev;
	next = nil;
	prev = nil;
}

// useIdleRoot: a root bone (6) without a sequence of its own takes the first one that was loaded
void
CAnimBlendAssociation::Init(RslElementGroup *group, CAnimBlendTree *hier, bool mirrored, bool useIdleRoot)
{
	int32 i, j;
	AnimBlendNodeData *node, *mirrorNode;
	CAnimBlendElementGroupData *data = RslElementGroupGetAnimBlend(group);

	numNodes = data->numNodes;
	AllocateAnimBlendNodeArray(numNodes);
	for (j = 0; j < numNodes; j++)
		nodes[j].association = this;

	hierarchy = hier;
	for (i = 0; i < hier->numSequences; i++) {
		CAnimBlendSequence *seq = &hier->sequences[i];
		if (seq->type & CAnimBlendSequence::KF_BONETAG) {
			int32 tag = (uint8)seq->boneTag;
			node = RslAnimBlendElementGroupFindBone(group, tag);
			// the bone on the other side
			if ((tag >= BONE_r_clavicle && tag <= BONE_r_finger) || (tag >= BONE_l_thigh && tag <= BONE_l_foot))
				tag += 10;
			else if ((tag >= BONE_l_clavicle && tag <= BONE_l_finger) || (tag >= BONE_r_thigh && tag <= BONE_r_foot))
				tag -= 10;
			if (tag == BONE_jaw && node && CAnimManager::Instance()->data->rootSequence == nil)
				CAnimManager::Instance()->data->rootSequence = seq;
			mirrorNode = RslAnimBlendElementGroupFindBone(group, tag);
		} else {
			mirrorNode = RslAnimBlendElementGroupFindNode(group, (const char *)(uintptr)seq->nameKey);
			node = mirrorNode;
		}
		if (node && (mirrorNode || mirrored)) {
			int32 n = node - data->nodes;
			if (seq->numFrames > 0)
				nodes[n].SetSequence(seq);
			if (mirrorNode) {
				int32 m = mirrorNode - data->nodes;
				if (seq->numFrames > 0)
					nodes[m].SetMirroredSequence(seq);
			}
		}
	}

	if (!mirrored && CAnimManager::Instance()->data->rootSequence) {
		AnimBlendNodeData *rootNode = RslAnimBlendElementGroupFindBone(group, 6);
		if (rootNode) {
			CAnimBlendNode *root = &nodes[rootNode - data->nodes];
			if (root && root->sequence == nil) {
				if (!useIdleRoot)
					root->SetSequence(CAnimManager::Instance()->data->rootSequence);
				else
					root->sequence = CAnimManager::Instance()->data->rootSequence;
			}
		}
	}
}

void
CAnimBlendAssociation::Init(CAnimBlendAssociation &other)
{
	int32 i;

	hierarchy = other.hierarchy;
	numNodes = other.numNodes;
	flags = other.flags;
	animId = other.animId;
	groupId = other.groupId;
	AllocateAnimBlendNodeArray(numNodes);
	for (i = 0; i < numNodes; i++) {
		nodes[i] = other.nodes[i];
		nodes[i].association = this;
	}
}

void
CAnimBlendAssociation::AllocateAnimBlendNodeArray(int32 n)
{
	int32 i;

	nodes = (CAnimBlendNode *)cMainMemoryManager::Instance()->AllocateAligned(n * sizeof(CAnimBlendNode), 64);
	for (i = 0; i < n; i++)
		nodes[i].Init();
}

void
CAnimBlendAssociation::FreeAnimBlendNodeArray()
{
	int32 i;

	if (nodes) {
		for (i = 0; i < numNodes; i++)
			nodes[i].Deinit();
		MainMemoryFree(nodes);
	}
}

void
CAnimBlendAssociation::SetCurrentTime(float time)
{
	int32 i;

	if (time < 0.0f)
		return;
	for (currentTime = time; currentTime >= hierarchy->totalLength; currentTime -= hierarchy->totalLength)
		if ((flags & ASSOC_REPEAT) == 0) {
			currentTime = hierarchy->totalLength;
			break;
		}
	for (i = 0; i < numNodes; i++)
		if (nodes[i].GetSequence())
			nodes[i].FindKeyFrame(currentTime);
}

void
CAnimBlendAssociation::SyncAnimation(CAnimBlendAssociation *other)
{
	SetCurrentTime(other->GetProgress() * hierarchy->totalLength);
}

CAnimBlendNode *
CAnimBlendAssociation::GetNode(int32 i)
{
	return &nodes[i];
}

void
CAnimBlendAssociation::Start(float time)
{
	flags |= ASSOC_RUNNING;
	SetCurrentTime(time);
}

void
CAnimBlendAssociation::SetDeleteCallback(void (*cb)(CAnimBlendAssociation *, void *), void *arg)
{
	callbackType = 2;
	callback = cb;
	callbackArg = arg;
}

void
CAnimBlendAssociation::SetFinishCallback(void (*cb)(CAnimBlendAssociation *, void *), void *arg)
{
	callbackType = 1;
	callback = cb;
	callbackArg = arg;
}

void
CAnimBlendAssociation::Remove()
{
	delete this;
}
