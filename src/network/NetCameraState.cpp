// The state of a player for the others: position, camera and keys, new in VCS (0x127810 to 0x128D38), a remainder of
// the PSP version; the network game never runs. Names ours
#include "netmessages.h"
#include "netplayerstates.h"
#include "playerinfo.h"
#include "ped.h"
#include "camera.h"
#include "pad.h"
#include "radar.h"
#include "render.h"
#include "world.h"

cNetMessageType gNetMsgSetPlayerBlipVisibleState("SETPLAYERBLIPVISIBLESTATE", 48);
cNetMessageType gNetMsgPlayerRespawn("PLAYER_RESPAWN", 49);

void
ProcessSetPlayerBlipVisibleState(const tNetBlipVisibleMessage &message, int32, const tNetTime &, bool)
{
	if (gNetGame.GetLocalPlayer()->GetNumber() == message.m_player) {
		CPlayerPed *ped = FindPlayerPed();
		if (message.m_bVisible == 0)
			ped->unk_154 |= 8;
		else
			ped->unk_154 &= ~8;
	}
}

void
ProcessPlayerRespawn(const tNetPlayerRespawnMessage &, int32, const tNetTime &, bool)
{
}

cNetCameraState::cNetCameraState()
{
	m_state = 0;
	m_bonus = 0;
}

cNetCameraState::cNetCameraState(const CVector &pos, uint8 keys, const CVector &front, const CVector &source,
	const CVector &up, float fov, uint8 bonus, uint16 state)
	: m_pos(pos), m_keys(keys), m_front(front), m_source(source), m_up(up), m_fov(fov), m_state(state), m_bonus(bonus)
{
}

cNetPlayerStates::cNetPlayerStates() : m_blip(-1) {}

// Another player gets a blip on the radar
void
cNetPlayerStates::SetPlayerAndNumber(uint16 player, uint16 number)
{
	cNetPedStates::SetPlayerAndNumber(player, number);
	if (m_nPlayer != gNetGame.GetLocalPlayer()->GetNumber()) {
		m_blip = CRadar::Instance()->SetEntityBlip((eBlipType)6, m_nPlayer << 16, 1, BLIP_DISPLAY_BOTH);
		CRadar::Instance()->SetBlipSprite(m_blip, 15);
		CRadar::Instance()->ChangeBlipScale(m_blip, 3);
	}
}

cNetPlayerStates::~cNetPlayerStates()
{
	if (m_blip != -1)
		CRadar::Instance()->ClearBlip(m_blip);
	RemoveEffects();
}

void
cNetPlayerStates::Record(tNetTime t)
{
	CVector pos = CWorld::Players[0].GetPos();
	int32 keys = 0;
	if (Pads[0].GetHorn())
		keys |= NETKEY_HORN;
	if (Pads[0].GetExitVehicleForScript())
		keys |= NETKEY_EXIT;
	if (Pads[0].GetLookLeft())
		keys |= NETKEY_LOOK_LEFT;
	if (Pads[0].GetLookRight())
		keys |= NETKEY_LOOK_RIGHT;
	uint16 state = CWorld::Players[CWorld::PlayerInFocus].m_WBState;
	CVector front = TheCamera.Cams[TheCamera.ActiveCam].Front;
	CVector source = TheCamera.Cams[TheCamera.ActiveCam].Source;
	CVector up = TheCamera.Cams[TheCamera.ActiveCam].Up;
	float fov = CDraw::GetFOV();
	uint8 bonus = *FindPlayerPed()->GetMultiplayerFlags();
	AddState(t, new cNetCameraState(pos, keys, front, source, up, fov, bonus, state));
}

bool
cNetPlayerStates::Write(cNetWriter *writer, tNetTime t, tNetTime last)
{
	if (last < m_states.front().first) { // not there any more
		WriteState(writer, (cNetCameraState *)FindAt(t), NETCAMERA_ALL);
		return true;
	}
	cNetCameraState *state = (cNetCameraState *)FindAt(t);
	return WriteChanges(writer, state, (cNetCameraState *)FindExactAt(last));
}

// Small differences are not sent; the state then keeps the old value, so that they cannot add up
bool
cNetPlayerStates::WriteChanges(cNetWriter *writer, cNetCameraState *state, cNetCameraState *old)
{
	tNetCameraChanges changes(0);
	if (!IsSame(old->m_pos.x, state->m_pos.x, 0.5f))
		changes.flags |= NETCAMERA_X;
	else
		state->m_pos.x = old->m_pos.x;
	if (!IsSame(old->m_pos.y, state->m_pos.y, 0.5f))
		changes.flags |= NETCAMERA_Y;
	else
		state->m_pos.y = old->m_pos.y;
	if (!IsSame(old->m_pos.z, state->m_pos.z, 0.5f))
		changes.flags |= NETCAMERA_Z;
	else
		state->m_pos.z = old->m_pos.z;
	if (old->m_keys != state->m_keys)
		changes.flags |= NETCAMERA_KEYS;
	if (IsDifferent(old->m_front, state->m_front, 0.05f))
		changes.flags |= NETCAMERA_FRONT;
	else
		state->m_front = old->m_front;
	if (IsDifferent(old->m_up, state->m_up, 0.05f))
		changes.flags |= NETCAMERA_UP;
	else
		state->m_up = old->m_up;
	if (IsDifferent(old->m_source, state->m_source, 0.2f))
		changes.flags |= NETCAMERA_SOURCE;
	else
		state->m_source = old->m_source;
	if (old->m_fov != state->m_fov)
		changes.flags |= NETCAMERA_FOV;
	if (old->m_bonus != state->m_bonus || FindPlayerPed()->HasBonus())
		changes.flags |= NETCAMERA_BONUS;
	if (old->m_state != state->m_state)
		changes.flags |= NETCAMERA_STATE;
	if (changes.flags != 0) {
		WriteState(writer, state, changes);
		return true;
	}
	return false;
}

void
cNetPlayerStates::WriteState(cNetWriter *writer, cNetCameraState *state, tNetCameraChanges changes)
{
	writer->WriteUint16(changes.flags);
	if (changes.flags & NETCAMERA_X)
		writer->WriteFloat(state->m_pos.x);
	if (changes.flags & NETCAMERA_Y)
		writer->WriteFloat(state->m_pos.y);
	if (changes.flags & NETCAMERA_Z)
		writer->WriteFloat(state->m_pos.z);
	if (changes.flags & NETCAMERA_KEYS)
		writer->WriteUint8(state->m_keys);
	if (changes.flags & NETCAMERA_SOURCE)
		writer->Write(state->m_source);
	if (changes.flags & NETCAMERA_FRONT)
		writer->Write(state->m_front);
	if (changes.flags & NETCAMERA_UP)
		writer->Write(state->m_up);
	if (changes.flags & NETCAMERA_FOV)
		writer->WriteFloat(state->m_fov);
	if (changes.flags & NETCAMERA_BONUS)
		writer->WriteUint8(state->m_bonus);
	if (changes.flags & NETCAMERA_STATE)
		writer->WriteUint16(state->m_state);
}

void
cNetPlayerStates::Read(cNetReader *reader, cNetState *s)
{
	cNetCameraState *state = (cNetCameraState *)s;
	int32 changes = reader->ReadUint16();
	if (changes & NETCAMERA_X)
		state->m_pos.x = reader->ReadFloat();
	if (changes & NETCAMERA_Y)
		state->m_pos.y = reader->ReadFloat();
	if (changes & NETCAMERA_Z)
		state->m_pos.z = reader->ReadFloat();
	if (changes & NETCAMERA_KEYS)
		state->m_keys = reader->ReadUint8();
	if (changes & NETCAMERA_SOURCE)
		reader->Read(state->m_source);
	if (changes & NETCAMERA_FRONT)
		reader->Read(state->m_front);
	if (changes & NETCAMERA_UP)
		reader->Read(state->m_up);
	if (changes & NETCAMERA_FOV)
		state->m_fov = reader->ReadFloat();
	if (changes & NETCAMERA_BONUS)
		state->m_bonus = reader->ReadUint8();
	if (changes & NETCAMERA_STATE)
		state->m_state = reader->ReadUint16();
}

const CVector &
cNetPlayerStates::GetPosition()
{
	return ((cNetCameraState *)Get())->m_pos;
}

void
cNetPlayerStates::RemoveEffects()
{
}

static inline CMatrix
Inverse(const CMatrix &matrix) // name ours; Invert that is not inline
{
	CMatrix inv;
	return InvertMatrix(matrix, inv);
}

// Also makes the matrix of the camera and the numbers that tell what this player sees
void
cNetPlayerStates::SetTime(tNetTime t)
{
	cNetPedStates::SetTime(t);
#define STATE ((cNetCameraState *)FindAt(t))
	CVector right = CrossProduct(STATE->m_front, STATE->m_up);
	m_view.rx = right.x;
	m_view.fx = STATE->m_front.x;
	m_view.ux = STATE->m_up.x;
	m_view.ry = right.y;
	m_view.fy = STATE->m_front.y;
	m_view.uy = STATE->m_up.y;
	m_view.rz = right.z;
	m_view.fz = STATE->m_front.z;
	m_view.uz = STATE->m_up.z;
	m_view.px = STATE->m_source.x;
	m_view.py = STATE->m_source.y;
	m_view.pz = STATE->m_source.z;
	m_view = Inverse(m_view);
	float angle = DEGTORAD(STATE->m_fov / 2.0f);
	m_cos = Cos(angle);
	m_sin = Sin(angle);
	m_cosY = m_cos * 0.7f;
	m_sinY = m_sin * 0.7f;
#undef STATE
}
