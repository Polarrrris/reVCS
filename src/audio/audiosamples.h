// Sample numbers of cSampleManager (values from the machine code, names from Vice City where the use is the same)
#pragma once
#include "types.h"
#include "modelinfo.h"
// The table aVehicleSettings of LCS is gone: each CVehicleModelInfo holds its data
inline tVehicleSampleData *
GetVehicleSampleData(int32 model)
{
	return &((CVehicleModelInfo *)CModelInfo::GetModelInfo(model))->m_sampleData;
}
extern bool8 HornPattern[8][44]; // AudioLogic.cpp
