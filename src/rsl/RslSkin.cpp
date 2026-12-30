// Skins of the renderer library (0x3332c0-0x333858), as RpSkin of RenderWare
#include "rsllib.h"

RslSkin *
RslSkinGeometryGetSkin(RslGeometry *geometry)
{
	return geometry->skin;
}
RslGeometry *
RslSkinGeometrySetSkin(RslGeometry *geometry, RslSkin *skin)
{
	geometry->skin = skin;
	return geometry;
}
int32
RslSkinGetNumBones(RslSkin *skin)
{
	return skin->numBones;
}
RslMatrix *
RslSkinGetSkinToBoneMatrices(RslSkin *skin)
{
	return skin->skinToBoneMatrices;
}
RslTAnimTree *
RslSkinElementGetTAnimTree(const RslElement *element)
{
	return element->animTree;
}
