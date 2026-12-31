// Messages of the network game (new in VCS, a remainder of the PSP version: the functions that would send them are
// empty). All names ours
#pragma once
#include "netped.h"
extern const char *gNetMessageNames[66]; // 0x72A590, by number; nothing reads it
class cNetMessageType {
public: // one object for each kind of message
	uint8 m_number;
	cNetMessageType(const char *name, uint8 number) : m_number(number) { gNetMessageNames[m_number] = name; }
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
};
struct tNetVehicleMessage : public tNetMessage {
	int32 m_vehicle; // 0x8, number of its states
	tNetVehicleMessage(const cNetMessageType &type) : tNetMessage(sizeof(tNetVehicleMessage), type) {}
};
// 0x3289C8, empty
void SendNetVehicleMessage(const tNetVehicleMessage &message, int32 player, const tNetTime &time, bool b);
