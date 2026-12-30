// Materials of the renderer library (0x337ef8-0x338080), as RpMaterial of RenderWare. The tables call
// RslMaterialDestroy RslMaterialListDeinitialize, RslMaterialSetTexture RslMaterialDestroy and
// RslMaterialListDeinitialize GeometryAnnihilate
#include "rsllib.h"
#include "heap.h"

// 0x42C010
RslMaterial *
RslMaterialCreate()
{
	RslMaterial *material = new RslMaterial;
	material->refCount = 1;
	material->texture = nil;
	material->color.r = material->color.g = material->color.b = material->color.a = 255;
	material->matfx = nil;
	return material;
}

bool
RslMaterialDestroy(RslMaterial *material)
{
	if (--material->refCount == 0) {
		if (material->matfx)
			delete material->matfx;
		RslMaterialSetTexture(material, nil);
		delete material;
	}
	return true;
}

RslMaterial *
RslMaterialSetColor(RslMaterial *material, const RslRGBA *color)
{
	*(RslRGBA *)&material->color = *color;
	return material;
}

RslMaterial *
RslMaterialSetTexture(RslMaterial *material, RslTexture *texture)
{
	if (texture)
		texture->refCount++;
	material->texture = texture; // the reference of the old one is not given back, unlike RenderWare
	return material;
}

const RslRGBA *
RslMaterialGetColor(const RslMaterial *material)
{
	return (const RslRGBA *)&material->color;
}

// 337f90, name ours
int32
RslMaterialGetEffects(const RslMaterial *material)
{
	return material->matfx ? material->matfx->type : 0;
}

RslMaterialList *
RslMaterialListDeinitialize(RslMaterialList *list)
{
	if (list->materials) {
		for (int32 i = 0; i < list->num; i++) {
			RslMaterialDestroy(list->materials[i]);
			list->materials[i] = nil;
		}
		delete[] list->materials;
		list->materials = nil;
	}
	list->space = 0;
	list->num = 0;
	return list;
}

// 0x42C1C0
RslMaterialList *
RslMaterialListInitialize(RslMaterialList *list)
{
	list->space = 0;
	list->materials = nil;
	list->num = 0;
	return list;
}

// 0x42C1D8. Returns the number of the material or -1
int32
RslMaterialListAppendMaterial(RslMaterialList *list, RslMaterial *material)
{
	if (list->space > list->num) {
		list->materials[list->num++] = material;
		RslMaterialAddRef(material);
		return list->num - 1;
	} else {
		RslMaterial **materials;
		int32 space = list->space + 16;
		if (list->materials)
			materials = (RslMaterial **)cMainMemoryManager::Instance()->Reallocate(
				list->materials, space * sizeof(RslMaterial *), true);
		else
			materials = (RslMaterial **)new uint8[space * sizeof(RslMaterial *)];
		if (!materials)
			return -1;
		list->materials = materials;
		list->space += 16;
		list->materials[list->num++] = material;
		RslMaterialAddRef(material);
		return list->num - 1;
	}
}

// 0x42C2B8
RslMaterial *
RslMaterialAddRef(RslMaterial *material)
{
	material->refCount++;
	return material;
}

// 338070, name ours
float
RslMaterialGetEnvMapCoefficient(const RslMaterial *material)
{
	return material->matfx->coefficient;
}
