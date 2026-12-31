// The states of a pickup of the network game (new in VCS, a remainder of the PSP version; see NetMsgPickups.cpp). All
// names are ours
#pragma once
#include "netped.h"
#include "pickups.h"
enum { // what a message holds
	NETPICKUP_KIND = 1,
	NETPICKUP_POSITION = 2,
	NETPICKUP_REMOVED = 4,
	NETPICKUP_COLLECTOR = 8,
	NETPICKUP_ALL = 0xFF,
};
class cNetPickupState : public cNetState {
public: // vtable 0x490B60, size 0x30
	CVector m_pos; // 0x10
	uint8 m_bRemoved; // 0x20
	int8 m_nLastPickedUpBy; // 0x21
	cNetPickupState(); // 0x30B418
	cNetPickupState(const CPickup &pickup); // 0x30B450
	bool operator==(const cNetPickupState &other) const; // 0x30B4A0
};
inline void *
PickupType() // 0x47AAB8
{
	return (void *)PickupType;
}
class cNetPickupStates : public tNetStates<cNetPedStates, cNetPickupState, NETKIND_PICKUP, PickupType> {
public: // vtable 0x490AA0, size 0xA0
	int32 m_id; // 0x88, of the pickup, or -1
	uint8 m_type; // 0x8C, ePickupType
	uint8 m_quantity; // 0x8D
	uint16 m_model; // 0x8E
	int32 m_bWanted; // 0x90, a player wants to pick it up
	tNetTime m_wantedTime; // 0x94
	tNetTime unk_98;
	int32 m_nWantedBy; // 0x9C
	cNetPickupStates(int32 id); // 0x30B518
	cNetPickupStates(); // 0x30B5E0
	virtual ~cNetPickupStates(); // 0x30B628
	virtual void SetTime(tNetTime t); // 0x30C090
	virtual void Record(tNetTime t); // 0x30B9D8
	virtual bool Write(cNetWriter *writer, tNetTime t, tNetTime last); // 0x30BC70
	virtual void Read(cNetReader *reader, cNetState *state); // 0x30BF90
	bool WriteChanges(cNetWriter *writer, cNetPickupState *state, cNetPickupState *old); // 0x30BD98
	void WriteState(cNetWriter *writer, cNetPickupState *state, int32 changes); // 0x30BE60
};
