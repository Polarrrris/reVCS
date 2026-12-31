// The blips on the radar that all players of a network game see, and the messages for the markers over vehicles (new in
// VCS, a remainder of the PSP version). Names ours
#include "tostring.h"
#include "notext.h"
#include "formats.h"
#include "tinyxml.h"
#include "netblips.h"
#include "netmessages.h"

cNetMessageType gNetMsgSet3dMarker("SET_3D_MARKER", 44);
cNetMessageType gNetMsgRemove3dMarker("REMOVE_3D_MARKER", 45);

cNetBlipState::cNetBlipState()
{
	memset(&m_trace, 0, sizeof(m_trace));
	m_trace.unk_2C = 255;
}

cNetBlipState::cNetBlipState(const sRadarTrace &trace) : m_trace(trace) { m_trace.m_flags.m_bHidden = false; }

bool
cNetBlipState::operator==(const cNetBlipState &other) const
{
	return m_trace.m_nColor == other.m_trace.m_nColor && m_trace.m_eBlipType == other.m_trace.m_eBlipType &&
		m_trace.m_nEntityHandle == other.m_trace.m_nEntityHandle && m_trace.m_vecPos == other.m_trace.m_vecPos &&
		m_trace.m_BlipIndex == other.m_trace.m_BlipIndex && m_trace.m_flags.m_bDim == other.m_trace.m_flags.m_bDim &&
		m_trace.m_flags.m_bInUse == other.m_trace.m_flags.m_bInUse &&
		m_trace.m_flags.m_bShortRange == other.m_trace.m_flags.m_bShortRange &&
		m_trace.m_flags.m_bInterior == other.m_trace.m_flags.m_bInterior &&
		m_trace.m_Radius == other.m_trace.m_Radius && m_trace.m_wScale == other.m_trace.m_wScale &&
		m_trace.m_flags.m_eBlipDisplay == other.m_trace.m_flags.m_eBlipDisplay &&
		m_trace.m_eRadarSprite == other.m_trace.m_eRadarSprite && m_trace.unk_2C == other.m_trace.unk_2C;
}

cNetBlipStates::cNetBlipStates(int32 blip)
{
	m_blip = CRadar::Instance()->GetActualBlipArrayIndex(blip);
	unk_vt50();
	AddState(m_time, new cNetBlipState(CRadar::Instance()->ms_RadarTrace[m_blip]));
}

cNetBlipStates::cNetBlipStates() { m_blip = -1; }

cNetBlipStates::~cNetBlipStates() { RemoveBlip(); }

void
cNetBlipStates::SetTime(tNetTime t)
{
	cNetPedStates::SetTime(t);
	if (!gNetGame.IsLocalPlayer(GetPlayerIndex())) {
		const sRadarTrace &trace = ((cNetBlipState *)FindAt(t))->m_trace;
		if (trace.m_flags.m_bInUse) {
			if (m_blip == -1) {
				for (m_blip = 0; CRadar::Instance()->ms_RadarTrace[m_blip].m_flags.m_bInUse && m_blip < NUMRADARBLIPS;
					m_blip++)
					;
			}
			CRadar::Instance()->ms_RadarTrace[m_blip] = trace;
		} else if (m_blip != -1)
			RemoveBlip();
	}
}

void
cNetBlipStates::RemoveBlip()
{
	if (m_blip != -1) {
		CRadar::Instance()->ms_RadarTrace[m_blip].m_flags.m_bInUse = false;
		CRadar::Instance()->ms_RadarTrace[m_blip].m_eBlipType = BLIP_NONE;
		CRadar::Instance()->ms_RadarTrace[m_blip].m_flags.m_eBlipDisplay = BLIP_DISPLAY_NEITHER;
		CRadar::Instance()->ms_RadarTrace[m_blip].m_flags.m_bInterior = false;
		CRadar::Instance()->ms_RadarTrace[m_blip].unk_2C = 255;
		CRadar::Instance()->ms_RadarTrace[m_blip].m_eRadarSprite = 0;
		m_blip = -1;
	}
}

void
cNetBlipStates::Record(tNetTime t)
{
	AddState(t, new cNetBlipState(CRadar::Instance()->ms_RadarTrace[m_blip]));
}

bool
cNetBlipStates::Write(cNetWriter *writer, tNetTime t, tNetTime last)
{
	bool dropped = last < m_states.front().first; // not there any more
	if (dropped) {
		WriteState(writer, (cNetBlipState *)FindAt(t), 0xFF);
		return true;
	}
	cNetBlipState *state = (cNetBlipState *)FindAt(t);
	cNetBlipState *old = (cNetBlipState *)FindExactAt(last);
	return WriteChanges(writer, state, old);
}

bool
cNetBlipStates::WriteChanges(cNetWriter *writer, cNetBlipState *state, cNetBlipState *old)
{
	uint32 changes = !(old->m_trace.m_vecPos == state->m_trace.m_vecPos);
	if (old->m_trace.m_Radius != state->m_trace.m_Radius)
		changes |= 2;
	if (old->m_trace.unk_2C != state->m_trace.unk_2C)
		changes |= 4;
	if (changes) {
		WriteState(writer, state, changes);
		return true;
	}
	return false;
}

void
cNetBlipStates::WriteState(cNetWriter *writer, cNetBlipState *state, uint32 changes)
{
	writer->WriteUint8(changes);
	writer->WriteUint8(*(uint8 *)&state->m_trace.m_flags);
	if (changes & 1) {
		writer->WriteUint32(state->m_trace.m_nColor);
		writer->WriteUint8(state->m_trace.m_eBlipType);
		writer->WriteUint32(state->m_trace.m_nEntityHandle);
		writer->Write(state->m_trace.m_vecPos);
		writer->WriteUint8(state->m_trace.m_wScale);
		writer->WriteUint8(state->m_trace.m_eRadarSprite);
	}
	if (changes & 2)
		writer->WriteFloat(state->m_trace.m_Radius);
	if (changes & 4)
		writer->WriteUint8(state->m_trace.unk_2C);
}

void
cNetBlipStates::Read(cNetReader *reader, cNetState *s)
{
	cNetBlipState *state = (cNetBlipState *)s;
	uint8 changes = reader->ReadUint8();
	*(uint8 *)&state->m_trace.m_flags = reader->ReadUint8();
	if (changes & 1) {
		state->m_trace.m_nColor = reader->ReadUint32();
		state->m_trace.m_eBlipType = reader->ReadUint8();
		state->m_trace.m_nEntityHandle = reader->ReadUint32();
		reader->Read(state->m_trace.m_vecPos);
		state->m_trace.m_wScale = reader->ReadUint8();
		state->m_trace.m_eRadarSprite = reader->ReadUint8();
	}
	if (changes & 2)
		state->m_trace.m_Radius = reader->ReadFloat();
	if (changes & 4)
		state->m_trace.unk_2C = reader->ReadUint8();
}

void
ProcessSet3dMarker(const tNetVehicleMessage &message, int32, const tNetTime &, bool)
{
	int32 player = ((const tNetUnaligned<int32> *)&message.m_player)->value;
	int32 vehicle = ((const tNetUnaligned<int32> *)&message.m_vehicle)->value;
	CRadar::Instance()->unk_117E28(player, vehicle);
}

void
ProcessRemove3dMarker(const tNetVehicleMessage &message, int32, const tNetTime &, bool)
{
	int32 player = ((const tNetUnaligned<int32> *)&message.m_player)->value;
	int32 vehicle = ((const tNetUnaligned<int32> *)&message.m_vehicle)->value;
	CRadar::Instance()->RemoveObjects(player, vehicle);
}
