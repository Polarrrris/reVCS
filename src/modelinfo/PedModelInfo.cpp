// CPedModelInfo. A resource chunk holds the hit collision model in LCS, so CreateHitColModelSkinned is only a fallback
#include "tostring.h"
#include "tinyxml.h"
#include "animblend.h"
#include "ped.h"
#include "surface.h"
#include "menu.h"
#include "chunkclassinfo.h"

#ifdef LCS_LIBRW
#include "native.h"
#endif

ColNodeInfo CPedModelInfo::m_pColNodeInfos[NUM_PED_COL_NODES] = { // 0x392320
	{ nil, 2, 6, 0.0f, 0.05f, 0.15f }, // head
	{ nil, 1, 0, 0.0f, 0.15f, 0.2f }, // torso
	{ nil, 1, 0, 0.0f, -0.05f, 0.25f }, { nil, 1, 1, 0.0f, -0.25f, 0.25f }, // mid
	{ nil, 3, 2, 0.03f, -0.05f, 0.16f }, // left arm
	{ nil, 4, 3, -0.03f, -0.05f, 0.16f }, // right arm
	{ nil, 12, 4, 0.0f, 0.15f, 0.2f }, // left leg
	{ nil, 11, 5, 0.0f, 0.15f, 0.2f }, // right leg
	{ nil, 9, 4, 0.0f, 0.15f, 0.15f }, { nil, 10, 5, 0.0f, 0.15f, 0.15f }
};

void
CPedModelInfo::DeleteRslObject()
{
	CStreaming::UnregisterPointer(&m_hitColModel, 2);
	for (uint32 i = 0; i < NUM_COLOURS; i++)
		if (m_materials[i].m_material)
			CStreaming::UnregisterPointer(&m_materials[i].m_material, 2);
	CElementGroupModelInfo::DeleteRslObject();
#ifdef LCS_64
	if (m_hitColModel) { // not a part of the chunk (HitColModel)
		delete[] m_hitColModel->spheres;
		m_hitColModel->spheres = nil;
		delete m_hitColModel;
	}
#endif
	m_hitColModel = nil;
}

#ifdef LCS_64
// The model of the file has spheres and nothing else, and it moves in the streaming heap
static CColModel *
HitColModel(const uint8 *file)
{
	if (file == nil)
		return nil;
	CColModel *model = new CColModel;
	model->boundingSphere = *(const CSphere *)file;
	model->boundingBox = *(const CBox *)(file + 0x10);
	model->numSpheres = file[0x34];
	model->level = file[0x37];
	model->spheres = new CColSphere[model->numSpheres];
	memcpy(model->spheres, FromDisc(*(const uint32 *)(file + 0x38)), model->numSpheres * sizeof(CColSphere));
	return model;
}
#endif

void
CPedModelInfo::LoadModel(void *data, const void *chunk)
{
	// name ours
	struct PedModelData {
		CColModel *hitColModel;
		RslElementGroup *group;
		RslMaterial *materials[NUM_COLOURS];
	};
	PedModelData *d = (PedModelData *)data;
#ifdef LCS_64
	const uint32 *file = (const uint32 *)data;
	PedModelData native = { HitColModel(FromDisc(file[0])), (RslElementGroup *)FromDisc(file[1]) };
	for (uint32 i = 0; i < NUM_COLOURS; i++)
		native.materials[i] = (RslMaterial *)FromDisc(file[2 + i]);
	d = &native;
#endif
#ifndef LCS_LIBRW
	for (uint32 i = 0; i < NUM_COLOURS; i++) {
		m_materials[i].m_material = d->materials[i];
		if (m_materials[i].m_material)
			CStreaming::RegisterPointer(&m_materials[i].m_material, 2, true);
	}
#endif
	m_hitColModel = d->hitColModel;
	CStreaming::RegisterPointer(&m_hitColModel, 2, true);
#ifndef LCS_LIBRW
	CElementGroupModelInfo::LoadModel(d->group, chunk);
#else
	cNativeReader reader(data);
	SetGroup(reader.Group(d->group), chunk);
	for (uint32 i = 0; i < NUM_COLOURS; i++) { // those that are drawn, not those of the chunk
		m_materials[i].m_material = reader.Material(d->materials[i]);
		if (m_materials[i].m_material)
			CStreaming::RegisterPointer(&m_materials[i].m_material, 2, true);
	}
#endif
}

bool
CPedModelInfo::CreateHitColModelSkinned(RslElementGroup *group)
{
	GetAnimTreeFromSkinElementGroup(group); // result not used
	CColModel *colmodel = new CColModel;
	CColSphere *spheres = (CColSphere *)new uint8[NUM_PED_COL_NODES * sizeof(CColSphere)];
	CVector center(0.0f, 0.0f, 0.0f);
	CVector pos;

	for (int32 i = 0; i < NUM_PED_COL_NODES; i++) {
		pos = center; // not used
		*(RslV3 *)&spheres[i].center = CVector(0.0f, 0.0f, 0.0f);
		spheres[i].radius = m_pColNodeInfos[i].radius;
		spheres[i].surface.type = SURFACE_PED;
		spheres[i].surface.piece = m_pColNodeInfos[i].pieceType;
	}
	colmodel->spheres = spheres;
	colmodel->numSpheres = NUM_PED_COL_NODES;
	colmodel->boundingSphere.Set(2.0f, CVector(0.0f, 0.0f, 0.0f));
	colmodel->boundingBox.Set(CVector(-0.5f, -0.5f, -1.2f), CVector(0.5f, 0.5f, 1.2f));
	colmodel->level = 0;
	m_hitColModel = colmodel;
	return true;
}

CColModel *
CPedModelInfo::AnimatePedColModelSkinned(RslElementGroup *group)
{
	if (m_hitColModel == nil) {
		CreateHitColModelSkinned(group);
		return m_hitColModel;
	}
	RslTAnimTree *tree = GetAnimTreeFromSkinElementGroup(group);
	CVector zero(0.0f, 0.0f, 0.0f);
	CVector pos;
	RslMatrix invmatrix, matrix;
	RslMatrix *invmat = &invmatrix;
	RslMatrix *mat = &matrix;
	RslMatrixInvert(invmat, RslNodeGetMatrix((RslNode *)RslObjectGetParent(group)));

	for (int32 i = 0; i < NUM_PED_COL_NODES; i++) {
		pos = zero;
		*mat = *invmat;
		int32 idx = RslTAnimIDGetIndex(tree, ConvertPedNode2BoneTag(m_pColNodeInfos[i].pedNode));
		RslMatrixTransform(mat, &RslTAnimTreeGetMatrixArray(tree)[idx], rslCOMBINEPRECONCAT);
		RslV3TransformPoints(&pos, &pos, 1, mat);
		CVector center = pos + CVector(m_pColNodeInfos[i].x, 0.0f, m_pColNodeInfos[i].z);
		*(RslV3 *)&m_hitColModel->spheres[i].center = center;
	}
	return m_hitColModel;
}

CColModel *
CPedModelInfo::AnimatePedColModelSkinnedWorld(RslElementGroup *group)
{
	if (m_hitColModel == nil)
		CreateHitColModelSkinned(group);
	RslTAnimTree *tree = GetAnimTreeFromSkinElementGroup(group);
	CVector zero(0.0f, 0.0f, 0.0f);

	for (int32 i = 0; i < NUM_PED_COL_NODES; i++) {
		CVector pos = zero;
		int32 idx = RslTAnimIDGetIndex(tree, ConvertPedNode2BoneTag(m_pColNodeInfos[i].pedNode));
		RslV3TransformPoints(&pos, &pos, 1, &RslTAnimTreeGetMatrixArray(tree)[idx]);
		CVector center = pos + CVector(m_pColNodeInfos[i].x, 0.0f, m_pColNodeInfos[i].z);
		*(RslV3 *)&m_hitColModel->spheres[i].center = center;
	}
	return m_hitColModel;
}

// Colours. 0x329330
uint8
CPedModelInfo::ChoosePedColour(CRGBA *colours)
{
	if (++m_lastColour >= m_numColours || cMenu::Instance()->IsActive() && cMenu::Instance()->unk_3B6B18())
		m_lastColour = 0;
	for (int32 i = 0; i < NUM_COLOURS; i++) { // there are only four in a set: the last two are those of the next one
		if (m_numColours == 0)
			colours[i] = CRGBA(255, 255, 255, 255);
		else
			colours[i] = GetColour(m_lastColour, i);
	}
	return m_lastColour;
}

void
CPedModelInfo::GetColourSet(int32 set, CRGBA *colours)
{
	for (int32 i = 0; i < NUM_COLOURS; i++) {
		if (m_numColours == 0)
			colours[i] = CRGBA(255, 255, 255, 255);
		else
			colours[i] = GetColour(set, i);
	}
}

void
CPedModelInfo::GetScriptColourSet(int32 set, CRGBA *colours)
{
	for (int32 i = 0; i < NUM_COLOURS; i++) {
		if (m_numColours == 0)
			colours[i] = CRGBA(255, 255, 255, 255);
		else
			colours[i] = GetScriptColour(set, i);
	}
}

void
CPedModelInfo::SetMaterialColours(CRGBA *colours)
{
	for (int32 i = 0; i < NUM_COLOURS; i++)
		if (m_materials[i].m_material)
			*(uint32 *)&m_materials[i].m_material->color = *(uint32 *)&colours[m_materials[i].m_colour];
}

CRGBA
CPedModelInfo::GetColour(int32 set, int32 n)
{
	CRGBA result;
	int32 colour = m_colours[set][n];
	cColourPalette::tColour *c;
	if (colour >= FIRST_OWN_COLOUR)
		c = &m_ownColours[colour - FIRST_OWN_COLOUR];
	else
		c = &cColourPalette::Instance()->m_colours[colour];
	result.r = c->r;
	result.g = c->g;
	result.b = c->b;
	result.a = 255;
	return result;
}

CRGBA
CPedModelInfo::GetScriptColour(int32 set, int32 n)
{
	CRGBA result;
	int32 colour = m_scriptColours[set][n];
	cColourPalette::tColour *c;
	if (colour >= FIRST_OWN_COLOUR)
		c = &m_ownColours[colour - FIRST_OWN_COLOUR];
	else
		c = &cColourPalette::Instance()->m_colours[colour];
	result.r = c->r;
	result.g = c->g;
	result.b = c->b;
	result.a = 255;
	return result;
}

void
cColourPalette::SetData(void *colours)
{
	m_colours = (tColour *)colours;
} // 0x3297A8

static CPedModelInfo sInstance; // 426eb0, see SimpleModelInfo.cpp
CVector2D unk_6EE3C8; // not used
CVector unk_6EE3D0;  // not used
static base::cRelocatableChunkClassInfo sClassInfo("CPedModelInfo", &sInstance, 0x28); // 426ef8
