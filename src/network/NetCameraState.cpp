// The state of a player for the others: camera, keys and position, new in VCS (0x127810 to 0x127E00, only the first
// functions are written here); the network game never runs. Names ours
#include "netmessages.h"
#include "playerinfo.h"
#include "ped.h"

class cNetCameraState : public cNetState {
public: // vtable 0x48F810, size 0x70
	CVector m_pos;  // 0x10, of the player
	uint8 unk_20;
	CVector m_camPos, m_camFront, m_camUp; // 0x30
	float m_fov;  // 0x60
	uint16 m_keys;  // 0x64: 1 horn, 2 exit, 4 and 8 look left and right
	uint8 unk_66;
	cNetCameraState(); // 0x127878
	// 0x127898
	cNetCameraState(const CVector &pos, uint8 unk20, const CVector &camPos, const CVector &camFront,
		const CVector &camUp, float fov, uint8 unk66, uint16 keys);
};
struct tNetFreezeMessage {
	uint16 m_size;
	uint8 m_type;  // 0x2
	uint8 unk_3;
	uint8 m_player;  // 0x4
	uint8 m_free;  // 0x5
	void Process(); // 0x127810
};

void
tNetFreezeMessage::Process()
{
	if (gNetGame.GetLocalPlayer()->GetNumber() == m_player) {
		CPlayerPed *ped = FindPlayerPed();
		if (m_free == 0)
			ped->unk_154 |= 8;
		else
			ped->unk_154 &= ~8;
	}
}

void
ProcessNetCameraMessage()
{
} // 0x127870

cNetCameraState::cNetCameraState()
{
	m_keys = 0;
	unk_66 = 0;
}

cNetCameraState::cNetCameraState(const CVector &pos, uint8 unk20, const CVector &camPos, const CVector &camFront,
	const CVector &camUp, float fov, uint8 unk66, uint16 keys)
	: m_pos(pos), unk_20(unk20), m_camPos(camPos), m_camFront(camFront), m_camUp(camUp), m_fov(fov), m_keys(keys),
	  unk_66(unk66)
{
}
