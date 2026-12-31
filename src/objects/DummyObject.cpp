// DummyObject.cpp
#include "tostring.h"
#include "object.h"
#include "chunkclassinfo.h"

CDummyObject::CDummyObject() {}

CDummyObject::CDummyObject(CObject *obj)
{
	SetModelIndexNoCreate(obj->GetModelIndex());
	if (obj->m_rslObject)
		AttachToRslObject(obj->m_rslObject);
	obj->DetachFromRslObject();
	m_level = obj->m_level;
	m_area = obj->m_area;
}

CDummyObject::~CDummyObject() {}

// see SimpleModelInfo.cpp
static CDummyObject sInstance;
static base::cRelocatableChunkClassInfo sClassInfo("CDummyObject", &sInstance, 0x60);
