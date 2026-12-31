// RslElement.cpp : elements on rw::Atomic. Drawing: ModelPipeline.cpp
#include "rsllib.h"
#include "visibility.h"
#include "streaming.h"
#include "native.h"
void *gpGlobalEnvironmentMap = nil;
int32 unk_489EAC = 0; // only written

rw::ObjPipeline *GetModelPipeline(); // ModelPipeline.cpp

RslElement *
RslElementCreate()
{
	RslElement *element = RslElement::create();
	element->object.object.flags = rslELEMENTRENDER;
	RslElementSetRenderCallBack(element, nil);
	element->pipeline = GetModelPipeline();
	GetElementPlugin(element)->place = HeapPlace(ELEMENT_PLACE);
	return element;
}

RslElement *
RslElementSetGeometry(RslElement *element, RslGeometry *geometry, uint32 flags)
{
	if (geometry != element->geometry)
		element->setGeometry(geometry, RslElement::SAMEBOUNDINGSPHERE); // the node is not marked
	if (geometry)
		element->boundingSphere = *RslGeometryGetBoundingSphere(geometry);
	return element;
}

RslElement *
#ifndef GTA_VCS
// render callback, flags, geometry, tree, model and visibility go along; group and node do not
RslElementDuplicate(RslElement *source)
#else /* GTA_VCS */
// render callback, flags, geometry, tree, model and visibility go along; group and node do not
RslElementDuplicate(RslElement *source, bool copyGeometry)
#endif /* GTA_VCS */
{
#ifdef GTA_VCS
	// new in VCS: with a geometry of its own, whose materials can be changed. Nothing that is written so far asks for
	// it
	if (copyGeometry)
		DebugPrintf("RslElementDuplicate: THE GEOMETRY IS SHARED, NOT COPIED\n");
#endif /* GTA_VCS */
	return source->clone();
}

bool
RslElementDestroy(RslElement *element)
{
	if (element->clump)
		RslElementGroupRemoveElement(element->clump, element);
	RslObjectHasNodeSetNode(element, nil);
	element->destroy();
	return true;
}

RslElement *
RslElementSetNode(RslElement *element, RslNode *node)
{
	RslObjectHasNodeSetNode(element, node);
	return element;
}

#ifndef GTA_VCS
const RslSphere *
RslElementGetBoundingSphere(RslElement *element)
{
	return RslGeometryGetBoundingSphere(element->geometry);
}
#else /* GTA_VCS */
RslSphere *
RslElementGetBoundingSphere(RslElement *element)
{
	return RslGeometryGetBoundingSphere(element->geometry);
}
#endif /* GTA_VCS */
