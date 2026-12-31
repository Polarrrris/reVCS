// Blips on the radar that the Lua scripts of a network game can make and that all players see ("radarblip"). States and
// queues as for the vehicles (netped.h). New in VCS, a remainder of the PSP version; all names ours
#pragma once
#include "netped.h"
#include "radar.h"
class cNetBlipState : public cNetState {
public: // vtable 0x490F00, size 0x40
	sRadarTrace m_trace; // 0x10
	cNetBlipState(); // 0x330848
	cNetBlipState(const sRadarTrace &trace); // 0x330898
	bool operator==(const cNetBlipState &other) const; // 0x330938
};
inline void *
BlipType()
{
	return (void *)BlipType;
}
// vtable 0x490E40; its base 0x490EA0
class cNetBlipStates : public tNetStates<cNetPedStates, cNetBlipState, NETKIND_BLIP, BlipType> {
public:
	int32 m_blip; // 0x88, index in CRadar::ms_RadarTrace, -1: none
	cNetBlipStates(int32 blip); // 0x330A38
	cNetBlipStates(); // 0x330B18
	virtual ~cNetBlipStates(); // 0x330B58
	virtual void SetTime(tNetTime t); // 0x330BB8
	void RemoveBlip(); // 0x330D80
	virtual void Record(tNetTime t); // 0x330EE8
	virtual bool Write(cNetWriter *writer, tNetTime t, tNetTime last); // 0x330F88
	bool WriteChanges(cNetWriter *writer, cNetBlipState *state, cNetBlipState *old); // 0x3310B0
	void WriteState(cNetWriter *writer, cNetBlipState *state, uint32 changes); // 0x331160
	virtual void Read(cNetReader *reader, cNetState *state); // 0x3313C8
};
