// The states of a player of the network game: position, camera and keys (new in VCS, a remainder of the PSP version;
// see NetCameraState.cpp). All names are ours
#pragma once
#include "netped.h"
enum {
	NETKEY_HORN = 1,
	NETKEY_EXIT = 2,
	NETKEY_LOOK_LEFT = 4,
	NETKEY_LOOK_RIGHT = 8,
};
enum { // what a message holds
	NETCAMERA_X = 1,
	NETCAMERA_Y = 2,
	NETCAMERA_Z = 4,
	NETCAMERA_KEYS = 8,
	NETCAMERA_FRONT = 0x10,
	NETCAMERA_SOURCE = 0x20,
	NETCAMERA_UP = 0x40,
	NETCAMERA_FOV = 0x80,
	NETCAMERA_BONUS = 0x100,
	NETCAMERA_STATE = 0x200,
	NETCAMERA_ALL = 0xFF,
};
struct tNetCameraChanges {
	int32 flags;
	tNetCameraChanges(int32 value) : flags(value) {}
};
class cNetCameraState : public cNetState {
public: // vtable 0x48F810, size 0x70
	CVector m_pos; // 0x10, of the player
	uint8 m_keys; // 0x20, NETKEY_
	CVector m_front, m_source, m_up; // 0x30, of the camera
	float m_fov; // 0x60
	uint16 m_state; // 0x64, CPlayerInfo::m_WBState
	uint8 m_bonus; // 0x66, the flags of CPlayerPed::GetMultiplayerFlags
	cNetCameraState(); // 0x127878
	// 0x127898
	cNetCameraState(const CVector &pos, uint8 keys, const CVector &front, const CVector &source, const CVector &up,
		float fov, uint8 bonus, uint16 state);
	bool operator==(const cNetCameraState &other) const
	{
		return m_pos == other.m_pos && m_keys == other.m_keys && m_front == other.m_front &&
			m_source == other.m_source && m_up == other.m_up;
	}
};
inline void *
PlayerType() // 0x472CE8
{
	return (void *)PlayerType;
}
class cNetPlayerStates : public tNetStates<cNetPedStates, cNetCameraState, NETKIND_PLAYER, PlayerType> {
public: // vtable 0x48F750, size 0xF0
	int32 m_blip; // 0x88, on the radar, or -1
	CMatrix m_view; // 0x90, from the world to the camera
	float m_cos, m_sin; // 0xE0, of half the field of view
	float m_cosY, m_sinY; // 0xE8, the same for the height
	cNetPlayerStates(); // 0x127950
	virtual ~cNetPlayerStates(); // 0x127A70
	virtual void SetTime(tNetTime t); // 0x128808
	virtual void Record(tNetTime t); // 0x127B30
	virtual bool Write(cNetWriter *writer, tNetTime t, tNetTime last); // 0x127D08
	virtual void Read(cNetReader *reader, cNetState *state); // 0x1284F8
	virtual void unk_vt50() {} // 0x472968
	virtual void SetPlayerAndNumber(uint16 player, uint16 number); // 0x1279A8
	bool WriteChanges(cNetWriter *writer, cNetCameraState *state, cNetCameraState *old); // 0x127E30
	void WriteState(cNetWriter *writer, cNetCameraState *state, tNetCameraChanges changes); // 0x1281B8
	const CVector &GetPosition(); // 0x128780
	void RemoveEffects(); // 0x128800, does nothing
};
