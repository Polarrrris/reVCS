// Sample numbers of cSampleManager (values from the machine code, names from Vice City where the use is the same)
#pragma once
#include "types.h"
#include "modelinfo.h"
struct tVehicleSampleData { // size 0x1C
	uint32 m_nAccelerationSampleIndex; // 0x00
	uint8 m_nBank;  // 0x04
	uint32 m_nHornSample; // 0x08
	int32 m_nHornFrequency; // 0x0C
	uint32 m_nSirenOrAlarmSample; // 0x10
	int32 m_nSirenOrAlarmFrequency; // 0x14
	uint8 m_bDoorType; // 0x18
};
// The table aVehicleSettings of LCS is gone: each CVehicleModelInfo holds its data at 0x284. To become a member of that
// class (group base)
inline tVehicleSampleData *
GetVehicleSampleData(int32 model)
{
	return (tVehicleSampleData *)&((CVehicleModelInfo *)CModelInfo::GetModelInfo(model))->unk_280[4];
}
// to become a member of CVehicleModelInfo
inline tVehicleSampleData *
SampleData(CBaseModelInfo *mi)
{
	return (tVehicleSampleData *)&((CVehicleModelInfo *)mi)->unk_280[4];
}
