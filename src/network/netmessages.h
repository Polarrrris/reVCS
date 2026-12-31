// Messages of the network game (new in VCS, a remainder of the PSP version: the functions that would send them are
// empty). All names ours
#pragma once
#include "netped.h"
class cNetMessageType {
public: // one object for each kind of message
	uint8 m_number;
	static const char *ms_names[66]; // 0x72A590, by number; nothing reads it
	cNetMessageType(const char *name, uint8 number) : m_number(number) { ms_names[m_number] = name; }
};
extern cNetMessageType gNetMsgRepairCar; // 0x6EE250
extern cNetMessageType gNetMsgVehicleImpact; // 0x6EE290
extern cNetMessageType gNetMsgShotPedFromCar; // 0x51E230 (NetShots.cpp)
// 0x51E1F0, 0x51E1F8, 0x51E248, 0x51E250 (NetShots.cpp)
extern cNetMessageType gNetMsgFightHitPed, gNetMsgShotPed, gNetMsgShotVehicle, gNetMsgMelee;
struct tNetMessage { // 8 bytes
	uint16 m_size;
	uint8 m_type;  // 0x2
	int32 m_player;  // 0x4, the sender
	tNetMessage(uint16 size, const cNetMessageType &type)
		: m_size(size), m_type(type.m_number), m_player(gNetGame.GetLocalPlayer()->GetNumber())
	{
	}
	tNetMessage(uint16 size, const cNetMessageType &type, cNetPedStates *states)
		: m_size(size), m_type(type.m_number), m_player(states->GetPlayerIndex())
	{
	}
};
extern cNetMessageType gNetMsgSetTeamScore, gNetMsgSendMpGameEvent; // 0x6EE228, 0x6EE230
template<class T> struct tNetUnaligned {
	T value;
} __attribute__((packed));
struct tNetMessageStart { // 4 bytes, the messages without a sender
	uint16 m_size;
	uint8 m_type; // 0x2
	tNetMessageStart(uint16 size, const cNetMessageType &type) : m_size(size), m_type(type.m_number) {}
};
struct tNetVector { // a position in a message: without the alignment of CVector, name ours
	float x, y, z;
	tNetVector(const CVector &v) : x(v.x), y(v.y), z(v.z) {}
	operator CVector() const { return CVector(x, y, z); }
};
struct tNetTeamScoreMessage : public tNetMessageStart {
	uint8 m_team; // 0x4
	int32 m_score __attribute__((packed)); // 0x5
	tNetTeamScoreMessage(int32 team, int32 score) : tNetMessageStart(sizeof(tNetTeamScoreMessage), gNetMsgSetTeamScore)
	{
		m_score = score;
		m_team = team;
	}
	void Process() { gNetGame.m_teamScores[m_team] = m_score; }
};
struct tNetMpGameEventMessage : public tNetMessageStart {
	uint32 m_event; // 0x4
	tNetMpGameEventMessage(uint32 event)
		: tNetMessageStart(sizeof(tNetMpGameEventMessage), gNetMsgSendMpGameEvent), m_event(event)
	{
	}
	// a received message can stand at any address
	uint32 GetEvent() const { return ((const tNetUnaligned<uint32> *)&m_event)->value; }
};
extern cNetMessageType gNetMsgPlayRemoteSound; // 0x6EE220
struct tNetRemoteSoundMessage : public tNetMessageStart { // size 0x18
	uint32 m_sample; // 0x4
	uint8 m_bank; // 0x8
	uint32 m_counter __attribute__((packed)); // 0x9
	uint32 m_priority __attribute__((packed)); // 0xD
	uint32 m_frequency __attribute__((packed)); // 0x11
	uint8 m_volume; // 0x15
	uint8 m_framesToPlay; // 0x16
	tNetRemoteSoundMessage() : tNetMessageStart(sizeof(tNetRemoteSoundMessage), gNetMsgPlayRemoteSound) {}
};
extern cNetMessageType gNetMsgSetPlayerBlipVisibleState, gNetMsgPlayerRespawn; // 0x4DC898, 0x4DC8A0
struct tNetBlipVisibleMessage : public tNetMessageStart { // size 6
	uint8 m_player; // 0x4
	uint8 m_bVisible; // 0x5
	tNetBlipVisibleMessage(int32 player, bool visible)
		: tNetMessageStart(sizeof(tNetBlipVisibleMessage), gNetMsgSetPlayerBlipVisibleState), m_player(player),
		  m_bVisible(visible)
	{
	}
};
struct tNetPlayerRespawnMessage : public tNetMessageStart {
	tNetPlayerRespawnMessage() : tNetMessageStart(sizeof(tNetPlayerRespawnMessage), gNetMsgPlayerRespawn) {}
};
// 0x127810
void ProcessSetPlayerBlipVisibleState(
	const tNetBlipVisibleMessage &message, int32 player, const tNetTime &time, bool b);
// 0x127870
void ProcessPlayerRespawn(const tNetPlayerRespawnMessage &message, int32 player, const tNetTime &time, bool b);
// 0x328978
void SendNetMessage(const tNetMpGameEventMessage &message, int32 player, const tNetTime &time, bool b);
struct tNetVehicleMessage : public tNetMessage {
	int32 m_vehicle; // 0x8, number of its states
	tNetVehicleMessage(const cNetMessageType &type) : tNetMessage(sizeof(tNetVehicleMessage), type) {}
	tNetVehicleMessage(const cNetMessageType &type, cNetPedStates *states, uint16 size = sizeof(tNetVehicleMessage))
		: tNetMessage(size, type, states)
	{
		m_vehicle = states->GetNumber();
	}
};
// 0x3289C8, empty
void SendNetVehicleMessage(const tNetVehicleMessage &message, int32 player, const tNetTime &time, bool b);
extern cNetMessageType gNetMsgForcePedFromVehicle, gNetMsgSetVehicleEmergencyBrakeState; // 0x6EE238, 0x6EE240
extern cNetMessageType gNetMsgSetCarLockedState, gNetMsgDeleteVehicle, gNetMsgSetTyresNoBurst; // 0x6EE248 .. 0x6EE260
extern cNetMessageType gNetMsgSetVehiclePosition, gNetMsgBlowUpVehicle, gNetMsgSetVehicleHealth; // 0x6EE298 .. 0x6EE2A8
struct tNetVehicleValueMessage : public tNetVehicleMessage {
	int32 m_value; // 0xC
	tNetVehicleValueMessage(const cNetMessageType &type, cNetPedStates *states)
		: tNetVehicleMessage(type, states, sizeof(tNetVehicleValueMessage))
	{
	}
	tNetVehicleValueMessage(const cNetMessageType &type, cNetPedStates *states, int32 value)
		: tNetVehicleMessage(type, states, sizeof(tNetVehicleValueMessage)), m_value(value)
	{
	}
};
struct tNetVehicleHealthMessage : public tNetVehicleMessage {
	float m_health; // 0xC
	tNetVehicleHealthMessage(cNetPedStates *states, float health)
		: tNetVehicleMessage(gNetMsgSetVehicleHealth, states, sizeof(tNetVehicleHealthMessage)), m_health(health)
	{
	}
};
struct tNetVehiclePositionMessage : public tNetVehicleMessage {
	tNetVector m_pos; // 0xC
	tNetVehiclePositionMessage(cNetPedStates *states, const CVector &pos)
		: tNetVehicleMessage(gNetMsgSetVehiclePosition, states, sizeof(tNetVehiclePositionMessage)), m_pos(pos)
	{
	}
};
// Of the messages to vehicles only the empty functions are left
// 0x3289B8
void ProcessSetVehicleEmergencyBrakeState(
	const tNetVehicleValueMessage &message, int32 player, const tNetTime &time, bool b);
void ProcessSetCarLockedState(
	const tNetVehicleValueMessage &message, int32 player, const tNetTime &time, bool b); // 0x3289C0
void ProcessDeleteVehicle(const tNetVehicleMessage &message, int32 player, const tNetTime &time, bool b); // 0x3289D0
void ProcessSetTyresNoBurst(
	const tNetVehicleValueMessage &message, int32 player, const tNetTime &time, bool b); // 0x3289D8
void ProcessSetVehicleHealth(
	const tNetVehicleHealthMessage &message, int32 player, const tNetTime &time, bool b); // 0x3289F0
void ProcessSetVehiclePosition(
	const tNetVehiclePositionMessage &message, int32 player, const tNetTime &time, bool b); // 0x3289F8
void ProcessBlowUpVehicle(
	const tNetVehicleValueMessage &message, int32 player, const tNetTime &time, bool b); // 0x328A20
extern cNetMessageType gNetMsgSet3dMarker, gNetMsgRemove3dMarker; // 0x6F2760, 0x6F2768
// NetMsgMarkers.cpp
void ProcessSet3dMarker(const tNetVehicleMessage &message, int32 player, const tNetTime &time, bool b); // 0x331590
void ProcessRemove3dMarker(const tNetVehicleMessage &message, int32 player, const tNetTime &time, bool b); // 0x3315F8
extern cNetMessageType gNetMsgGameState;
extern cNetMessageType gNetMsgAckEntityCreate;
