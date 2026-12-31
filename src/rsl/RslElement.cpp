// Elements of the renderer library (0x2e8078-0x2e9238), as RpAtomic of RenderWare, with the function that draws them
#include "rsllib.h"
#include "matrix.h"
#include "camera.h"
#include "clock.h"
#include "timer.h"
#include "lights.h"
#include "streaming.h"
#include "visibility.h"
#include "waterlevel.h"
#include "display.h"
#include "modelinfo.h"
#include "cutscenemgr.h"
#include "vertexformats.h"

// The geometry as the converter wrote it, from the bounding sphere on. Names ours
struct sGeometryMesh { // size 0x30
	uint8 unk_0[0x10];
	float uvScale[2]; // 0x10, 1.0 is 2.0
	int32 mipmapBias; // 0x18
	uint32 offset;  // 0x1C, of the display list
	uint8 unk_20[2];
	uint16 material; // 0x22
	uint8 unk_24[0xC];
};
void *gpGlobalEnvironmentMap = nil; // 0x3D7C40
int32 unk_489EAC = 0;
struct sGeometryData { // 0x20 of RslGeometry
	RslV4 boundingSphere; // 0x00
	uint32 size : 20; // 0x10
	uint32 numMeshes : 12;
	uint32 vertexFormat; // 0x14
	uint16 unk_18;
	uint16 listsOffset; // 0x1A
	uint8 unk_1C[0xC];
	RslV3 scale;  // 0x28: the positions are whole numbers
	RslV3 position;  // 0x34
	// from 0x40 on
	sGeometryMesh *GetMesh(uint32 i) { return (sGeometryMesh *)((uint8 *)this + (0x40 + i * sizeof(sGeometryMesh))); }
};
// 0x07 texture, colour and normals; 0x0D texture and colour; 0x17 with weights of bones, 0x27 and 0x47 for environment
// maps
extern int32 gbInitialisingLanguage;
bool gbForceEnvOff = false, gGlassCarsCheat = false;
void gpuAddReference(CBaseModelInfo *mi); // 0x31EAB0, name ours: keeps the model until the frame is drawn

RslElement *
RslElementCreate()
{
	RslElement *element = new RslElement;
	RslObjectInit(&element->object, RSL_ELEMENT);
	CVisibilityComponents::SetElementModelInfo(element, nil);
	element->object.flags = rslELEMENTRENDER;
	RslElementSetNode(element, nil);
	element->modelId = -1;
	element->renderCallback = ElementDefaultRenderCallBack;
	element->geometry = nil;
	element->link.prev = nil;
	element->link.next = nil;
	element->group = nil;
	element->visibilityFlags = 0;
	element->animTree = nil;
	return element;
}

RslElement *
RslElementSetGeometry(RslElement *element, RslGeometry *geometry, uint32 flags)
{
	if (geometry != element->geometry) {
		if (geometry)
			RslGeometryAddRef(geometry);
		RslGeometry *old = element->geometry;
		if (old) {
			if (--old->refCount <= 0)
				RslGeometryDestroy(old);
		}
		element->geometry = geometry;
	}
	return element;
}

// 0x39E1D8: a geometry with room for the display lists that belong to these data. Names of the helpers ours
static RslGeometry *
RslGeometryCreate(sGeometryData *data)
{
	uint32 size = data->size + 0x20;
	RslGeometry *geometry = (RslGeometry *)new uint8[size];
	memset(geometry, 0, size);
	if (RslMaterialListInitialize(&geometry->materials) == nil)
		return nil;
	RslObjectInit((RslObject *)geometry, 8);
	geometry->refCount = 1;
	return geometry;
}

// 0x39E260
static RslMaterial *
CopyMatFX(RslMaterial *dst, const RslMaterial *src, int32, int32)
{
	if (src->matfx) {
		dst->matfx = new RslMatFX;
		*dst->matfx = *src->matfx;
		if (dst->matfx->texture)
			dst->matfx->texture->refCount++;
	}
	return dst;
}

// 0x39E2E0
static bool
RslSkinInitialize(RslSkin *skin, uint32 numBones, const RslMatrix *matrices)
{
	skin->numBones = numBones;
	skin->skinToBoneMatrices = (RslMatrix *)new uint8[numBones * sizeof(RslMatrix)];
	if (matrices)
		for (uint32 i = skin->numBones; i--;)
			skin->skinToBoneMatrices[i] = matrices[i];
	return true;
}

// 0x39E380
static RslSkin *
RslSkinCreate(uint32 numBones, const RslMatrix *matrices)
{
	//! GUESS: unused, inferred from the size of the frame
	char text[256];
	RslSkin *skin = new RslSkin;
	memset(skin, 0, sizeof(RslSkin));
	if (!RslSkinInitialize(skin, numBones, matrices)) {
		delete skin;
		return nil;
	}
	return skin;
}

// 0x39E3F8
RslElement *
RslElementDuplicate(RslElement *source, bool copyGeometry)
{
	RslElement *element = RslElementCreate();
	if (element == nil)
		return nil;
	*(RslObjectHasNode *)element = *(RslObjectHasNode *)source;
	element->object.flags = source->object.flags;
	RslElementSetNode(element, nil);
	if (copyGeometry) {
		sGeometryData *data = (sGeometryData *)((uint8 *)source->geometry + 0x20);
		uint32 size = (uint8 *)data - (uint8 *)source->geometry + data->size;
		RslGeometry *geometry = RslGeometryCreate(data);
		memcpy(geometry, source->geometry, size);
		RslMaterialListInitialize(&geometry->materials);
		for (int32 i = 0; i < source->geometry->materials.num; i++) {
			RslMaterial *old = source->geometry->materials.materials[i];
			RslMaterial *material = RslMaterialCreate();
			*material = *old;
			CopyMatFX(material, old, 0, 0);
			RslMaterialListAppendMaterial(&geometry->materials, material);
		}
		RslSkin *oldSkin = RslSkinGeometryGetSkin(source->geometry);
		if (oldSkin) {
			RslSkin *skin = RslSkinCreate(oldSkin->numBones, nil);
			skin->skinToBoneMatrices = (RslMatrix *)new uint8[oldSkin->numBones * sizeof(RslMatrix)];
			memcpy(skin->skinToBoneMatrices, oldSkin->skinToBoneMatrices, oldSkin->numBones * sizeof(RslMatrix));
			RslSkinGeometrySetSkin(geometry, skin);
		}
		RslElementSetGeometry(element, geometry, 0);
		geometry->refCount = 1;
	} else
		RslElementSetGeometry(element, source->geometry, 0);
	CStreaming::RegisterInstance(element, nil);
	element->renderCallback = source->renderCallback;
	element->animTree = source->animTree;
	element->modelId = source->modelId;
	element->visibilityFlags = source->visibilityFlags;
	return element;
}

extern bool gbDrawNoMeshes;
bool gbUseDepthOffset = false; // 0x489EB8
void PS2SetDepthOffset(float offset); // WorldStream.cpp
static uint32 sEnvironmentFrame; // 0x3D9AC8
static CVector sEnvironmentRight(1.0f, 0.0f, 0.0f); // 0x62CCF0
static CVector sEnvironmentUp(0.0f, 0.0f, -1.0f); // 0x62CD00

void
SetEnvironmentVectors() // 0x2E8248, name ours; once for each frame
{
	if (sEnvironmentFrame == CTimer::GetFrameCounter())
		return;
	sEnvironmentFrame = CTimer::GetFrameCounter();
	sEnvironmentRight = CrossProduct(sEnvironmentUp, TheCamera.GetForward());
	sEnvironmentRight.Normalise();
	RslV4 right, up;
	right.x = sEnvironmentRight.x;
	right.y = sEnvironmentRight.y;
	right.z = sEnvironmentRight.z;
	up.x = sEnvironmentUp.x;
	up.y = sEnvironmentUp.y;
	up.z = sEnvironmentUp.z;
	right.w = 1.0f;
	up.w = 1.0f;
	GetDisplayState()->environment->SetVectors(*(CVuVector *)&right, *(CVuVector *)&up);
	RslV4 waterRight, waterUp;
	// -0.2266876f; the original writes the bits of these two from integer registers
	*(uint32 *)&waterRight.x = 0xBE6820CB;
	*(uint32 *)&waterRight.y = 0x3F7955F0; // 0.97396755f
	waterRight.z = 0.0f;
	waterRight.w = 1.0f;
	waterUp.x = 0.0f;
	waterUp.y = 0.0f;
	waterUp.z = -1.0f;
	waterUp.w = 1.0f;
	if (!gbInitialisingLanguage)
		CWaterLevel::msWavyWaterModel->SetEnvMapUVVectors(*(CVuVector *)&waterRight, *(CVuVector *)&waterUp);
}

void
SetHalfAlphaColour(uint32 colour) // 0x2E83E0, name ours: 128 is 1.0 for the Graphics Synthesizer
{
	SetMaterialColour((colour & 0xFFFFFF) | ((colour >> 24) + 1) >> 1 << 24);
}

inline int32
EnvironmentAlpha(RslMaterial *material) // name ours
{
	float coefficient = RslMaterialGetEnvMapCoefficient(material);
	float time = CClock::ms_EnvMapTimeMultiplicator * 0.5f;
	coefficient *= time;
	float clamped;
	if (coefficient < 0.0f)
		clamped = 0.0f;
	else
		clamped = MinOp(coefficient, 1.0f);
	int32 alpha = clamped * 255.0f;
	alpha = (int32)(float)alpha;
	if (alpha > 255)
		alpha = 255;
	if (gbForceEnvOff || gbDrawNoMeshes)
		alpha = 0;
	if (gGlassCarsCheat)
		alpha = 255;
	return alpha;
}

RslElement *
ElementRenderEnvironmentGeometry(RslElement *element) // 0x2E8418, name ours
{
	RslGeometry *geometry = element->geometry;
	sDisplayState *state = GetDisplayState();
	cShader *shader = state->litShader; // read before the call (delay slot, 2e8468)
	PSPLightsForElement(element, true);
	sGeometryData *data = (sGeometryData *)geometry->boundingSphere;
	SetVertexFormat(VERTEXFORMAT_ENVIRONMENT);
	uint8 *lists = (uint8 *)data + data->listsOffset;
	SetShader(shader);

	for (uint32 i = 0; i < data->numMeshes; i++) {
		sGeometryMesh *mesh = data->GetMesh(i);
		C_Texture *texture = nil;
		RslMaterial *material = geometry->materials.materials[mesh->material];
		if (gbDrawNoMeshes)
			continue;
		if (RslMaterialGetEffects(material) & 2)
			continue;
		RslTexture *t = material->texture;
		if (t) {
			CStreaming::CheckPointer(material);
			texture = *(C_Texture **)t;
		}
		SetHalfAlphaColour(*(uint32 *)RslMaterialGetColor(material));
		if (texture) {
			cGSDevice *device = &gGSDevice;
			device->SetShaderConstantArrayVec4F(mesh->mipmapBias + (texture->flags & 63) * 16);
			device->SetTextureScale(mesh->uvScale[0] * 2.0f, mesh->uvScale[1] * 2.0f);
			SetTexture(texture, 1.0f);
			EnableTextureMapping(1);
			CallDisplayList(lists + mesh->offset); // and once more below: these are drawn twice
		} else
			EnableTextureMapping(0);
		CallDisplayList(lists + mesh->offset);
	}

	bool shaderSet = false;
	for (uint32 i = 0; i < data->numMeshes; i++) {
		sGeometryMesh *mesh = data->GetMesh(i);
		C_Texture *texture = nil;
		RslMaterial *material = geometry->materials.materials[mesh->material];
		if (gbDrawNoMeshes)
			continue;
		if ((RslMaterialGetEffects(material) & 2) == 0)
			continue;
		if (!shaderSet && !CCutsceneMgr::Instance()->m_cutsceneProcessing) {
			shaderSet = true;
			SetShader(state->environmentShader);
		}
		state->environment->SetAlpha(EnvironmentAlpha(material));
		RslTexture *t = material->texture;
		if (t) {
			CStreaming::CheckPointer(material);
			texture = *(C_Texture **)t;
		}
		SetHalfAlphaColour(*(uint32 *)RslMaterialGetColor(material));
		if (texture) {
			gGSDevice.SetShaderConstantArrayVec4F(mesh->mipmapBias + (texture->flags & 63) * 16);
			gGSDevice.SetTextureScale(mesh->uvScale[0] * 2.0f, mesh->uvScale[1] * 2.0f);
			SetTexture(texture, 1.0f);
			EnableTextureMapping(1);
		} else
			EnableTextureMapping(0);
		CallDisplayList(lists + mesh->offset);
	}
	EnableTextureMapping(1);
	AndysTurnOffTheLights();
	gGSDevice.SetTextureScale(1.0f, 1.0f);
	return element;
}

RslElement *
ElementDefaultRenderCallBack(RslElement *element)
{
	int32 id = element->modelId;
	CBaseModelInfo *mi = nil;
	if (id >= 0)
		mi = CModelInfo::GetModelInfo(id);
	CStreaming::CheckPointer(&element->geometry);
	for (int32 i = 0; i < element->geometry->materials.num; i++)
		CStreaming::CheckPointer(element->geometry->materials.materials[i]);
	RslGeometry *geometry = element->geometry;
	sGeometryData *data = (sGeometryData *)geometry->boundingSphere;
	RslSkin *skin = RslSkinGeometryGetSkin(geometry);
	mi = CVisibilityComponents::GetElementModelInfo(element);
	if (mi)
		gpuAddReference(mi);
	sDisplayState *state = GetDisplayState();
	CMatrix matrix(RslNodeGetLTM(element->object.parent), false);
	if (element->lowered && matrix.pz < -180.0f && matrix.px > 0.0f)
		matrix.pz = -200.0f;
	matrix.GetPosition() += gCurrentViewOffs;
	matrix.rw = matrix.fw = matrix.uw = 0.0f;
	matrix.pw = 1.0f;
	SetWorldMatrix2(matrix);

	int32 visible;
	if (skin) {
		CVuVector sphere = *(CVuVector *)&data->boundingSphere;
		if (data->size == 0xE8B0) // one model is never left out
			visible = 2;
		else {
			sphere.w *= 3.5f; // the bones may be anywhere
			visible = IsSphereInFrustum(&sphere, 1);
		}
	} else
		visible = IsSphereInFrustum((CVuVector *)&data->boundingSphere, 1);
	if (visible == 0)
		return element;
	SetClipping(visible == 2);

	matrix.GetPosition() += Multiply3x3(matrix, data->position);
	matrix.GetRight() *= data->scale.x;
	matrix.GetForward() *= data->scale.y;
	matrix.GetUp() *= data->scale.z;
	SetWorldMatrix2(matrix);

	uint32 format = data->vertexFormat;
	cShader *shader;
	switch (format) {
	case VERTEXFORMAT_PRELIT: shader = state->shader; break;
	case VERTEXFORMAT_LIT: shader = state->litShader; break;
	case VERTEXFORMAT_SKINNED: shader = state->skinShader; break;
	case VERTEXFORMAT_LIT_27:
		format = VERTEXFORMAT_LIT;
		shader = state->litShader;
		break;
	case VERTEXFORMAT_ENVIRONMENT: return ElementRenderEnvironmentGeometry(element);
	default: return element;
	}
	if (gbUseDepthOffset)
		PS2SetDepthOffset(3.0f);
	RslMatrix *matrices = nil;
	PSPLightsForElement(element, shader == state->litShader);
	SetVertexFormat(format);
	uint8 *lists = (uint8 *)data + data->listsOffset;

	if (skin) {
		SetBatchMode(1);
		RslMatrix *bones = nil;
		RslMatrix *skinToBone = RslSkinGetSkinToBoneMatrices(skin);
		RslTAnimTree *tree = RslSkinElementGetTAnimTree(element);
		if (tree)
			bones = RslTAnimTreeGetMatrixArray(tree);
		if (skinToBone && bones) {
			CVector scale(data->scale);
			SetSkinWorldMatrix();
			uint32 numBones = RslSkinGetNumBones(skin);
			matrices = (RslMatrix *)gDisplayList.ReserveAtEnd(numBones * sizeof(RslMatrix));
			state->skin->SetMatrices(matrices, numBones, false);
			for (uint32 i = 0; i < numBones; i++) {
				CMatrix bone;
				const CMatrix &toBone = *(CMatrix *)&skinToBone[i];
				bone = *(CMatrix *)&bones[i] * toBone;
				bone.Translate(Multiply3x3(bone, data->position));
				bone.GetRight() *= scale.x;
				bone.GetForward() *= scale.y;
				bone.GetUp() *= scale.z;
				bone.pw = 1.0f;
				bone.px += gCurrentViewOffs.x;
				bone.py += gCurrentViewOffs.y;
				bone.pz += gCurrentViewOffs.z;
				RslMatrixCopy(&matrices[i], (RslMatrix *)&bone);
			}
		}
	}

	bool shaderSet = false;
	for (uint32 i = 0; i < data->numMeshes; i++) {
		sGeometryMesh *mesh = data->GetMesh(i);
		C_Texture *texture = nil;
		RslMaterial *material = geometry->materials.materials[mesh->material];
		if (gbDrawNoMeshes)
			continue;
		if ((RslMaterialGetEffects(material) & 2) == 0)
			continue;
		if (!shaderSet && !CCutsceneMgr::Instance()->m_cutsceneProcessing) {
			shaderSet = true;
			SetShader(state->environmentShader);
		}
		state->environment->SetAlpha(EnvironmentAlpha(material));
		RslTexture *t = material->texture;
		if (t) {
			CStreaming::CheckPointer(material);
			texture = *(C_Texture **)t;
		}
		SetHalfAlphaColour(*(uint32 *)RslMaterialGetColor(material));
		if (texture) {
			cGSDevice *device = &gGSDevice;
			device->SetShaderConstantArrayVec4F(mesh->mipmapBias + (texture->flags & 63) * 16);
			device->SetTextureScale(mesh->uvScale[0] * 2.0f, mesh->uvScale[1] * 2.0f);
			SetTexture(texture, 1.0f);
			EnableTextureMapping(1);
		} else
			EnableTextureMapping(0);
		CallDisplayList(lists + mesh->offset);
	}
	SetShader(shader);
	for (uint32 i = 0; i < data->numMeshes; i++) {
		sGeometryMesh *mesh = data->GetMesh(i);
		C_Texture *texture = nil;
		RslMaterial *material = geometry->materials.materials[mesh->material];
		if (gbDrawNoMeshes)
			continue;
		if (RslMaterialGetEffects(material) & 2)
			continue;
		RslTexture *t = material->texture;
		if (t) {
			CStreaming::CheckPointer(material);
			texture = *(C_Texture **)t;
		}
		SetHalfAlphaColour(*(uint32 *)RslMaterialGetColor(material));
		if (texture) {
			cGSDevice *device = &gGSDevice;
			device->SetShaderConstantArrayVec4F(mesh->mipmapBias + (texture->flags & 63) * 16);
			device->SetTextureScale(mesh->uvScale[0] * 2.0f, mesh->uvScale[1] * 2.0f);
			SetTexture(texture, 1.0f);
			EnableTextureMapping(1);
		} else
			EnableTextureMapping(0);
		CallDisplayList(lists + mesh->offset);
	}
	if (skin)
		SetBatchMode(0);
	EnableTextureMapping(1);
	AndysTurnOffTheLights();
	gGSDevice.SetTextureScale(1.0f, 1.0f);
	return element;
}

bool
RslElementDestroy(RslElement *element)
{
	CStreaming::UnregisterInstance(element, nil);
	RslElementSetGeometry(element, nil, 0);
	RslObjectHasNodeReleaseNode(element);
	delete element;
	return true;
}

RslElement *
RslElementSetNode(RslElement *element, RslNode *node)
{
	RslObjectHasNodeSetNode(element, node);
	return element;
}

RslSphere *
RslElementGetBoundingSphere(RslElement *element)
{
	return (RslSphere *)element->geometry->boundingSphere;
}
