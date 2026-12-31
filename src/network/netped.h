// Entities of the other players in a network game (new in VCS; PSP remainder). Entity type 7. All names are ours; only
// the members that the audio code and CWorld read The entity points to an object of another class tree with the
// received states; that object tells its class (ped or vehicle) by the address of a function that each class has (the
// function returns its own address)
#pragma once
#include "stlmap.h"
#include "rgba.h"
#include "physical.h"
#include "ped.h"
#include "heap.h"
#include "collision.h"
#include "stldeque.h"
#include "stlcopy.h"
namespace base {
template<class T> class cStringT;
}
class cNetMemory : public base::cMemoryManager {
public:
	int32 unk_12C;
	cNetMemory();
}; // size 0x130, name ours
extern cNetMemory gNetMemory; // 0x7094E8, for the states
struct tNetTime {
	int16 unk_0; // not used, perhaps an empty base class
	int16 time;
	tNetTime() : time(0) {}
	tNetTime(int32 t) { time = t; }
	bool operator<(tNetTime other) const { return int16(time - other.time) < 0; } // the times wrap around
	bool operator>(const tNetTime &other) const { return other < *this; }
	bool operator>=(const tNetTime &other) const { return !(*this < other); }
	bool operator==(tNetTime other) const { return time == other.time; }
	bool operator!=(tNetTime other) const { return time != other.time; }
	tNetTime operator+(int16 n) const { return tNetTime(time + n); }
	tNetTime operator-(int16 n) const { return tNetTime(time - n); }
};
// the difference has to be cut to 16 bits by the caller
inline int32
operator-(tNetTime a, tNetTime b)
{
	return a.time - b.time;
}
//! MAYBE: a function of ours
inline tNetTime
GetTimeBefore(tNetTime t)
{
	return tNetTime(t.time - 1);
}
struct tNetReceivers { // size 0x38, a set of players that messages can be sent to
	int32 m_id;
	uint8 unk_4[2];
	int16 m_nSame;  // 0x6, the first one with the same players or -1
	uint8 unk_8[0x20];
	_STL::vector<uint8> m_players; // 0x28, numbers
};
class cNetPlayer {
public: // a player of the network game
	uint8 unk_0[0xC];
	int32 unk_C;  // negative: not in a game
	uint8 unk_10[0x2C];
	uint16 m_number; // 0x3C
	uint8 unk_3E[0x2A];
	tNetTime m_time; // 0x68
	uint8 unk_6C[0xC];
	_STL::vector<class cNetPlayer *> m_others; // 0x78, name ours, only their number is asked
	_STL::vector<tNetReceivers> m_receivers; // 0x88
	tNetReceivers *FindReceivers(int32 id); // 0x366008
	bool HasReceivers(int32 id); // 0x366058
	void RemoveReceiver(int32 id, int32 player); // 0x3660B8
	void RemoveReceiver(int32 player); // 0x366178, from all
	void FindSameReceivers(); // 0x366240
	bool IsReceiver(int32 id, int32 player); // 0x366328
	uint16 GetNumber() { return m_number; }
	tNetTime GetTime() { return m_time; }
	bool IsActive() { return unk_C >= 0; }
	uint32 GetNumPlayers() const { return Max(uint32(m_number + 1), m_others.size()); } // name ours
};
template<class T> class cNetList {
public: // name ours
	_STL::map<int32, T *> m_items;
	cNetList();
};
template<class T> cNetList<T>::cNetList() {} // 0x47AE48 for the groups, a function
class cNetGroups : public cNetList<class cNetGroup> {
public: // name ours
	cNetGroup *Find(int32 id); // 0x21BF50, makes it if there is none
	void Remove(uint32 id); // 0x21C048
};
// Two lists that the Lua scripts of the network game fill (only the scripts call their functions). Names ours
class cNetWaypointMarker { // what the player drives through
public: // size 0x60
	uint16 m_player, m_id;
	CVector m_pos; // 0x10
	CVector m_next; // 0x20
	CVector m_scale; // 0x30
	float m_radius; // 0x40
	uint8 m_red, m_green, m_blue, m_alpha; // 0x44
	float unk_48;
	int32 unk_4C, unk_50;
	cNetWaypointMarker(int32 player, int32 id, const CVector &pos, const CVector &next, const CVector &scale,
		float radius, uint32 colour, float f, int32 b, int32 i); // 0x359A08
};
struct tNetSetWaypointMessage;
struct tNetWaypointMessage;
class cNetWaypoints {
public: // size 0x28
	uint16 m_nextId;
	_STL::map<int32, _STL::pair<int32, uint32> > m_waypoints; // 0x4, the player and whether it has been hit
	_STL::vector<cNetWaypointMarker *> m_markers; // 0x14, those of the local player
	int32 m_bArrowVisible; // 0x24
	cNetWaypoints(); // 0x3590A8
	// 0x359128
	int32 Set(int32 player, const CVector &pos, const CVector &next, const CVector &scale, float radius, uint32 colour,
		float f, bool b, int32 i);
	void SetHit(int32 id); // 0x359380
	void Remove(int32 id); // 0x359450
	void RemoveMarker(int32 player, int32 id); // 0x3596E0
	void ProcessHit(const tNetWaypointMessage &message, int32 player, const tNetTime &time, bool b); // 0x359788
	void ProcessClear(const tNetWaypointMessage &message, int32 player, const tNetTime &time, bool b); // 0x3597A8
	void ProcessSet(const tNetSetWaypointMessage &message, int32 player, const tNetTime &time, bool b); // 0x3597D0
	void SetArrowVisible(bool visible); // 0x359A00
	int32 IsHit(int32 id) { return m_waypoints.find(id)->second.second; }
};
class cNetHalo { // a coloured light at a place
public: // size 0x40
	uint16 m_id;
	CVector m_pos; // 0x10
	CVector m_scale; // 0x20
	float m_radius; // 0x30
	uint8 m_red, m_green, m_blue; // 0x34
	cNetHalo(int32 id, const CVector &pos, const CVector &scale, float radius, uint32 colour); // 0x228648
};
class cNetHalos {
public: // size 0x14
	uint16 m_nextId;
	_STL::vector<cNetHalo *> m_halos; // 0x4
	cNetHalos();  // 0x2283A8
	int32 Add(const CVector &pos, const CVector &scale, float radius, uint32 colour); // 0x2283C8
	void Remove(int32 id); // 0x2285A8
};
class cNetZones { // 0x38E168, name ours: the areas of the present mode
public:
	struct tZone {
		float m_minX, m_maxX, m_minY, m_maxY;
	} *m_zones;
	int32 m_count;
	bool IsInside(CVector pos);
};
class tNetEventStack { // name ours; a class of the PSP version for any type?
public:
	uint32 *m_items;
	uint32 m_count, m_max;
	~tNetEventStack() { delete[] m_items; }
	bool IsEmpty() const { return m_count == 0; }
	void Push(uint32 item)
	{
		if (m_count + 1 < m_max)
			m_items[m_count++] = item;
	}
	uint32 Pop()
	{
		uint32 item = m_items[m_count - 1];
		if (m_count > 0)
			m_count--;
		return item;
	}
};
extern struct cNetGame { // 0x6EDEC0, name ours
	uint8 unk_0[0x14];
	int32 m_bClearingWorld; // 0x14, 1 while CWorld::ClearForRestart removes everything
	uint8 unk_18[0x28];
	int32 m_flags;  // 0x40, bit 1: teams
	uint8 unk_44[0x20];
	int16 m_delay;  // 0x64, the others are shown this much later
	uint8 unk_66[2];
	tNetTime unk_68;
	uint8 unk_6C[8];
	cNetPlayer *m_pLocalPlayer; // 0x74
	// 0x78, name ours: the things of this player that the others see
	_STL::map<CEntity *, class cNetPedStates *> m_states;
	cNetGroups m_groups; // 0x88, name ours
	uint8 unk_98[0x18];
	CVector m_flagballPos; // 0xB0
	uint8 unk_C0[4];
	_STL::map<int32, void *> unk_C4;
	cNetWaypoints m_waypoints; // 0xD4
	cNetHalos m_halos; // 0xFC
	uint8 unk_110[0xC];
	int32 m_nIsOnline; // nothing is sent without it
	uint8 unk_120[0xC];
	int32 m_teamScores[2]; // 0x12C
	tNetEventStack *m_events; // 0x134, of the scripts
	int32 m_teamTimers[2]; // 0x138
	int32 m_teamTimersCounting[2]; // 0x140
	uint8 unk_148[0x10];
	cNetZones *m_activityZones; // 0x158
	uint8 unk_15C[0x14];
	int32 m_bPlayerCreationQueued; // 0x170
	cNetGame() {} // inline in the initialiser 0x324840
	cNetGroup *FindGroup(int32 id) { return m_groups.Find(id); }
	void RemoveGroup(int32 id) { m_groups.Remove(id); }
	class cNetPedStates *FindStates(CEntity *entity) const // name ours
	{
		_STL::map<CEntity *, cNetPedStates *>::const_iterator i = m_states.find(entity);
		return i == m_states.end() ? nil : i->second;
	}
	cNetPlayer *GetLocalPlayer() { return m_pLocalPlayer; }
	bool HasPowerups() const { return m_flags & 1; } // name ours
	bool IsLocalPlayer(int32 number) { return number == m_pLocalPlayer->m_number; }
	void SetTeamTimer(int32 team, int32 time) { m_teamTimers[team] = time; }
	int32 GetTeamTimer(int32 team) { return m_teamTimers[team]; }
	void SetTeamTimerCounting(int32 team, bool on) { m_teamTimersCounting[team] = on; }
	bool IsActive() { return m_pLocalPlayer && m_pLocalPlayer->IsActive(); }
} gNetGame;
class cNetVehicleStates *CreateNetVehicle(int32 model, CVector pos, float heading); // 0x324388, name ours
// One received (or recorded) state; Find of the queue interpolates between two of them
class cNetState {
public: // vtable 0x48F298, at 0x4
	uint8 m_bReceived; // 0x0, 1: the state of this time was received (cNetPedStates::Confirm)
	static void *operator new(size_t size) { return gNetMemory.Allocate(size); }
	static void operator delete(void *p) { gNetMemory.Free(p); }
	cNetState() { m_bReceived = 0; }
	virtual ~cNetState() {}
};
class cNetObjectState : public cNetState {
public: // vtable 0x48F288; constructor 0x367340
	CMatrix m_matrix __attribute__((aligned(16))); // 0x10
	CVector m_vecMoveSpeed, m_vecTurnSpeed; // 0x60, move speed, turn speed
	CVector unk_80, unk_90;
	uint8 unk_A0;
	cNetObjectState();
	const CVector &GetMoveSpeed() const { return m_vecMoveSpeed; }
	bool operator==(const cNetObjectState &other) const { return false; } // vehicles are not compared
};
class cNetPedState : public cNetObjectState {
public:
	uint16 m_nVehicle; // 0xFFFF: not in a vehicle
	uint16 m_nHealth; // 0xB2, name ours
	uint8 m_nPedState; // 0xB4, PedState
	uint8 unk_B5;
	uint8 m_nPedType; // 0xB6, ePedType
	uint8 unk_B7;
	float m_fRotationCur; // 0xB8
	float unk_BC;
	struct {
		uint16 unk_0[11];
	} unk_C0;
	uint8 unk_D6;
	struct {
		uint32 unk_0[6];
	} unk_D8[5];
	uint8 unk_150, unk_151;
	uint16 unk_152;
	uint8 GetCollidesWithVehicles() const { return m_bCollidesWithVehicles; }
	uint8 m_bCollidesWithVehicles; // 0x154, 0: no collision with vehicles (CPhysical::ProcessCollisionSectorList)
	uint8 unk_155;
	uint16 m_nSurfaceTouched; // 0x156
	uint8 m_nMoveState; // 0x158, eMoveState
	uint8 unk_159, unk_15A;
	bool InVehicle() { return m_nVehicle != 0xFFFF; } // name ours
};
struct tNetVehicleData {
	uint32 unk_0[14];
}; // 0x38 bytes, copied as a whole
class cNetVehicleState : public cNetObjectState {
public: // vtable 0x48F200, size 0x294
	bool8 m_bSirenOrAlarm; // 0xB0
	float m_fSteerAngle; // 0xB4, name ours
	float m_fGasPedal; // 0xB8
	float unk_BC;
	bool8 bIsHandbrakeOn; // 0xC0
	uint8 m_bCannotBeEntered;
	uint8 m_nStatus; // 0xC2, eEntityStatus
	uint8 m_nCarHornTimer; // 0xC3
	uint8 m_nCurrentGear; // 0xC4
	float unk_C8;
	// 0xCC, names ours; bit 1: a player outside may take the vehicle
	uint8 bHasDriver : 1, bDrivenByPlayer : 1, bEngineOn : 1, bIsDrowning : 1;
	// 0xCE m_nLastDriver negative: the vehicle can be taken without the tests of the doors
	int8 m_nDriver; // number of the player
	int8 m_nLastDriver;
	uint8 unk_CF, unk_D0;
	uint8 m_aWheelTimer[4]; // 0xD1; the names of the arrays: the members of CAutomobile they come from
	uint32 m_aWheelState[4]; // 0xD8
	float m_aWheelRotation[4]; // 0xE8
	float m_aWheelPosition[4]; // 0xF8
	float m_aWheelSpeed[4]; // 0x108
	float m_aSuspensionSpringRatio[4]; // 0x118
	CColPoint m_aWheelColPoints[4]; // 0x130
	uint32 m_aWheelSkidmarkType[4]; // 0x230
	uint8 m_wheelSkidmarkFlags; // 0x240: bits 0-3 bloody, 4-7 the other flag of the wheels
	int32 unk_244;
	float m_fHealth, m_fLastDamage; // 0x248
	int8 m_nLastDamagePlayer; // 0x250
	tNetVehicleData unk_254;
	uint8 m_nCreatedBy; // 0x28C, VehicleCreatedBy
	int32 m_nObjectType; // 0x290, 7 and 8 belong to the two teams
	cNetVehicleState() {}
	void SetSkidmarkFlag(int32 bit, bool on)
	{
		if (on)
			m_wheelSkidmarkFlags |= 1 << bit;
		else
			m_wheelSkidmarkFlags &= ~(1 << bit);
	}
	uint8 GetCreatedBy() { return m_nCreatedBy; }
	bool IsDrowning() { return bIsDrowning; }
	bool IsWrecked() { return m_nStatus == STATUS_WRECKED; }
	bool HasDriver() { return bHasDriver; }
	bool IsDrivenByPlayer() { return bDrivenByPlayer; }
	bool GetSkidmarkFlag(int32 bit) { return (m_wheelSkidmarkFlags >> bit) & 1; }
};
void *StatesType();
enum eNetKind { // cNetPedStates::GetKind; names ours, after the classes
	NETKIND_PLAYER,
	NETKIND_PED,
	NETKIND_CAR,
	NETKIND_BIKE,
	NETKIND_HELI,
	NETKIND_BLIP,
	NETKIND_TEXT_SPRITE,
	NETKIND_PICKUP,
	NETKIND_BOAT,
	NETKIND_AIRPLANE,
	NETKIND_BICYCLE,
	NETKIND_QUAD,
	NETKIND_METER
};
class cNetPedStates {
public: // queue of the received states
	typedef _STL::pair<tNetTime, cNetState *> tEntry;
	typedef _STL::deque<tEntry> tQueue;
	uint32 m_bCollisionSent : 1; // 0x0
	uint8 unk_1;
	int8 m_nLastPlayer; // 0x2, the owner before
	int8 m_nPlayer;  // 0x3, compared with the number of the own player
	bool8 m_bExact;  // 0x4, the last Find hit a received state
	uint16 m_nLastNumber; // 0x6
	uint16 m_nNumber; // 0x8, of the thing among those of its owner
	tNetTime m_time; // 0xA
	tNetTime m_startTime; // 0xE, when the owner got it; older states are not taken any more
	tNetTime m_sentTime;
	tQueue m_states; // 0x18, the received states
	tQueue m_shown;  // 0x48, states made from them for the times between
	cNetState *m_pCurrent; // 0x78, result of Find for m_time or nil
	class cNetGroup *m_pGroup; // 0x7C
	CEntity *m_pEntity; // 0x80, the real thing if this player has it
	cNetPedStates();  // 0x38E1F8
	virtual void *GetType() { return (void *)StatesType; } // vtable at 0x84 (0x491268); entry 0x08
	virtual bool IsA(void *(*type)()) { return type == StatesType; } // 0x0C (CWorld::FindBodiesInRangeSectorList)
	virtual ~cNetPedStates(); // 0x10, 0x38E368
	virtual cNetState *NewState() = 0; // 0x14
	virtual void DeleteState(cNetState *state) = 0; // 0x18
	virtual cNetState *CloneState(cNetState *state) = 0; // 0x1C
	virtual bool Equals(cNetState *a, cNetState *b) = 0; // 0x20
	int8 GetPlayerIndex() const { return m_nPlayer; }
	// small functions, names ours: that they exist shows in cNetGroup::Update
	int8 GetLastPlayer() const { return m_nLastPlayer; }
	uint16 GetLastNumber() const { return m_nLastNumber; }
	uint8 GetUnk1() const { return unk_1; }
	tNetTime GetFirstTime() { return m_states.front().first; }
	tNetTime GetSentTime() const { return m_sentTime; }
	void SetSentTime(tNetTime t) { m_sentTime = t; }
	bool IsOwnedFromStart() const { return m_nLastPlayer == -1; }
	void ForgetLastOwner() { m_nLastPlayer = -1; }
	void SetLastPlayer(int32 player) { m_nLastPlayer = player; }
	// vtable 0x24, name ours, 1: collides with vehicles (ProcessCollisionSectorList); 10 for a bicycle, 4 for a
	// helicopter
	virtual int32 GetKind() = 0;
	virtual void SetTime(tNetTime t); // 0x28, 0x38E668: drops the states before
	virtual void Record(tNetTime t); // vtable 0x2C, name ours, 0x3902A8
	// 0x30: the changes since the state `last`, or everything
	virtual bool Write(class cNetWriter *writer, tNetTime t, tNetTime last) = 0;
	virtual void Read(class cNetReader *reader, cNetState *state) {} // 0x34
	virtual void SetOwner(int32 player, int32 number, tNetTime t); // 0x38, 0x38F6D8
	// vtable 0x3C, name ours, 0x390270: moves a state on by the time dt
	virtual void Extrapolate(cNetState *state, int32 dt);
	// vtable 0x40, name ours, 0x390278, the same after the last received state
	virtual void ExtrapolateLast(cNetState *state, int32 dt);
	// vtable 0x44, name ours, 0x3902A0, between two received states
	virtual void Interpolate(cNetState *state, cNetState *next, float t);
	virtual int32 unk_vt48(); // 0x3905D8
	virtual void unk_vt4C(); // 0x3905E0
	virtual void unk_vt50(); // 0x38E350
	virtual void SetPlayerAndNumber(uint16 player, uint16 number); // vtable 0x54, name ours, 0x38E358
	tNetTime GetTime() { return m_time; }
	CEntity *GetEntity() { return m_pEntity; }
	uint16 GetNumber() { return m_nNumber; }
	cNetState *FindAt(tNetTime t) { return Find(t, nil); }
	cNetState *FindExactAt(tNetTime t) { return FindExact(t); }
	cNetState *Find(tNetTime time, bool *exact); // 38E9F8
	cNetState *FindExact(tNetTime time); // 0x38E928, the state of this time or the last one
	void AddState(tNetTime time, cNetState *state); // 0x38F5C0
	void Clear();   // 0x38E778
	void KeepLastState();  // 0x38F738
	void SetGroup(cNetGroup *group); // 0x38F808
	void DropStates(tNetTime last, tNetTime t); // 0x38F958
	void DropStatesBefore(tNetTime t); // 0x38F9B0
	cNetState *AddStateAfter(tNetTime time, tNetTime last); // 0x38FEA0
	void Confirm(tNetTime time); // 0x390328
	cNetState *Get()
	{
		if (!m_pCurrent) {
			bool exact;
			m_pCurrent = Find(GetTime(), &exact);
			m_bExact = exact;
		}
		return m_pCurrent;
	}
};
// The things that a set of players sees; the sets change with the places of the players
namespace _STL {
template<> struct __type_traits<pair<tNetTime, int32> > {
	typedef __false_type is_trivial;
};
}
struct tNetGroupAck { // a message to confirm
	uint8 m_player;
	tNetTime m_time;
	tNetGroupAck(uint8 player, tNetTime time) : m_player(player), m_time(time) {}
};
namespace _STL {
template<> struct __type_traits<tNetGroupAck> {
	typedef __false_type is_trivial;
};
}
struct tNetGroupPlayer {
	uint8 m_number;
	_STL::deque<tNetTime> m_times; // 0x4, of the messages that have arrived
	tNetTime m_time; // 0x34, of the message whose parts are arriving
	tNetTime m_lastTime; // 0x38, of the last complete one
	uint32 m_parts; // 0x3C, one bit for each part that has arrived
	uint32 m_allParts; // 0x40, known when the last part has arrived
}; // size 0x44
namespace _STL {
template<> struct __type_traits<tNetGroupPlayer> {
	typedef __false_type is_trivial;
};
}
class cNetGroup {
public: // vtable 0x48FEB8, size 0x54
	int16 m_id;
	int32 m_numBytes; // 0x4, sent lately; nothing new is sent until the line has caught up
	int32 unk_8;
	tNetTime m_time; // 0xC, of the last state that all have
	_STL::vector<tNetGroupPlayer> m_players; // 0x10
	_STL::vector<cNetPedStates *> m_things; // 0x20
	_STL::vector<_STL::pair<tNetTime, int32> > m_removed; // 0x30, when and which
	_STL::vector<tNetGroupAck> m_acks; // 0x40
	cNetGroup(int32 id); // 0x1AD900
	virtual ~cNetGroup(); // 0x1AD960
	virtual void Update(int32 active); // 0x1AE390
	virtual void Receive(int32 player, tNetTime time, class cNetReader *reader); // 0x1AF678
	virtual bool unk_vt14() = 0;
	virtual void AddPlayers() = 0;
	void RemoveThings(bool all); // 0x1ADBA8
	void Add(cNetPedStates *thing); // 0x1ADC18
	void Remove(cNetPedStates *thing); // 0x1ADDA8
	bool HasPlayer(int32 number);  // 0x1AE0B8
	void AddPlayer(int32 number); // 0x1AE128
};
class cNetGroupOfAll : public cNetGroup { // the group with every other player
public: // vtable 0x491650
	cNetGroupOfAll(int32 id); // 0x3AA3D8
	virtual ~cNetGroupOfAll(); // 0x3AA410
	virtual void Update(int32 active); // 0x3AA598
	virtual void Receive(int32 player, tNetTime time, class cNetReader *reader); // 0x3AA5B8
	virtual bool unk_vt14() { return false; } // 0x47E958
	virtual void AddPlayers(); // 0x3AA438
	void AddMissingPlayers(); // 0x3AA4C8
};
inline void *
ObjectType()
{
	return (void *)ObjectType;
}
class cNetObjectStates : public cNetPedStates {
public: // vtable 0x48F310
	class CNetEntity *m_pNetEntity; // 0x88, what stands in the world for it
	uint64 unk_90;
	cNetObjectStates() { unk_90 = 0; }
	virtual void *GetType() { return (void *)ObjectType; }
	virtual bool IsA(void *(*type)()) { return type == ObjectType || cNetPedStates::IsA(type); }
	virtual ~cNetObjectStates() {}
	virtual void SetTime(tNetTime t) {}
	virtual void SetOwner(int32 player, int32 number, tNetTime t) {}
	virtual void ExtrapolateLast(cNetState *state, int32 dt) {}  // vtable 0x40, name ours
	virtual void Interpolate(cNetState *state, cNetState *next, float t) {} // vtable 0x44, name ours
	virtual void unk_vt50() {}
	virtual void unk_vt58() {}
};
inline void *
VehicleType()
{
	return (void *)VehicleType;
}
class cNetVehicleStates : public cNetObjectStates {
public: // IsA(VehicleType); its vtable is not in the program
	CEntity *m_pHitPed; // 0x98, the ped it has hit? (ProcessCollisionSectorList)
	uint8 unk_9C[4];
	CRGBA m_currentColour1, m_currentColour2; // 0xA0
	float m_aSuspensionLineLength[4]; // 0xA8, set by the vehicles
	float m_aSuspensionSpringLength[4]; // 0xB8
	void SetCurrentColour1(CRGBA colour) { m_currentColour1 = colour; }
	void SetCurrentColour2(CRGBA colour) { m_currentColour2 = colour; }
	float m_fTraction;  // 0xC8
	virtual void *GetType() { return (void *)VehicleType; }
	virtual bool IsA(void *(*type)()) { return type == VehicleType || cNetObjectStates::IsA(type); }
	virtual void SetTime(tNetTime t) {}
	virtual void SetOwner(int32 player, int32 number, tNetTime t) {}
	virtual void Extrapolate(cNetState *state, int32 dt) {} // vtable 0x3C, name ours
	virtual int32 unk_vt48() { return 0; }
	virtual void unk_vt4C() {}
	virtual void InitModel() {} // vtable 0x5C
	virtual void FindNodes() = 0; // vtable 0x60
};
class CNetPed : public CPhysical {
public:
	cNetPedStates *m_pStates; // 0x160
	uint8 unk_164[0xC];
	int32 m_nWeaponType; // 0x170, eWeaponType
	uint8 unk_174[4];
	class CFire *m_pFire; // 0x178
	// name ours; the copy of the pointer is in the original (CPlayerPed::ProcessPlayerWeapon)
	cNetPedStates *GetStates() { return m_pStates; }
	cNetPedState *GetState() { return (cNetPedState *)m_pStates->Get(); }
};
// The vehicles of the other players: one class per kind; the number of the kind is the eVehicleType. Vtable of the base
// 0x48F210. The objects are drawn from the received states; nothing of the physics runs
class CNetEntity : public CPhysical {
public: // size 0x180
	cNetPedStates *m_pStates; // 0x160
	uint8 unk_164[0xC];
	class CFire *m_pVehicleFire; // 0x170, name ours
	float m_fVelocityChangeForAudio; // 0x174, speed of the last frame
	float m_fGasPedalAudio;  // 0x178
	int32 m_vehicleType; // 0x17C, eVehicleType
	virtual ~CNetEntity() {}
	virtual void ProcessControl() {}
	virtual void Render() {}
	virtual void ApplyMoveSpeed() {}
	virtual void ApplyTurnSpeed() {}
	virtual int32 ProcessEntityCollision(CEntity *ent, CColPoint *colpoints) { return 0; }
	cNetPedStates *GetStates() { return m_pStates; } // name ours
	cNetState *FindState() // the state that is shown now: some time behind the last one
	{
		return m_pStates->FindAt(m_pStates->GetTime() - gNetGame.m_delay);
	}
};
class CNetVehicle : public CNetEntity {
public: // its vtable is not in the program: no object of the class itself
	int32 GetVehicleType() { return m_vehicleType; }
	cNetVehicleState *GetState() { return (cNetVehicleState *)m_pStates->Get(); }
	virtual void SetModelIndex(uint32 id) {}
	virtual bool SetupLighting() { return false; }
	virtual void RemoveLighting(bool) {}
};
class CNetBicycle : public CNetVehicle {
public: // vtable 0x48F110
	CNetBicycle(cNetPedStates *states); // 0x103BD8
	virtual ~CNetBicycle();  // 0x103C18
	virtual void PreRender(); // 0x103C48
	virtual void Render();  // 0x103C40
};
class CNetBoat : public CNetVehicle {
public: // vtable 0x48FA18
	class CWaterWake *m_wakes[2]; // 0x180
	CNetBoat(cNetPedStates *states); // 0x176E50
	virtual ~CNetBoat();  // 0x176EB8
	virtual void PreRender(); // 0x176F48
	virtual void Render();  // 0x176F18
};
#define NET_EPSILON 0.000001f
inline bool
IsSame(float a, float b, float e = NET_EPSILON)
{
	float d = a - b;
	return d > -e && d <= e;
}
inline bool
IsDifferent(const CVector &a, const CVector &b, float e)
{
	return (a - b).MagnitudeSqr() > e * e;
}
class cNetFourWheelerState;
class CVehicleModelInfo;
class CNetFourWheeler : public CNetVehicle {
public: // vtable 0x4914D0
	CNetFourWheeler(cNetPedStates *states); // 0x3A4250
	virtual ~CNetFourWheeler(); // 0x3A4288
	virtual void PreRender(); // 0x3A42B0, opens the doors
	virtual void Render();  // 0x3A4398
	void UpdateWheels(cNetFourWheelerState *state, CVehicleModelInfo *mi); // 0x3A43A0
};
// The buffers of the messages; the numbers are stored byte by byte
class cNetWriter {
public:
	uint16 m_pos; // also counts itself
	// the small functions: names ours
	uint16 GetPos() const { return m_pos; }
	void SetPos(uint16 pos) { m_pos = pos; }
	uint16 NextPos() { return m_pos++; }
	void WriteUint8(uint8 v) { ((uint8 *)this)[NextPos()] = v; }
	void WriteInt8(int8 v) { WriteUint8(v); }
	static uint8 Low(uint16 v) { return v; }
	static uint8 High(uint16 v) { return Low(v >> 8); }
	void WriteUint16(uint16 v)
	{
		WriteUint8(Low(v));
		WriteUint8(High(v));
	}
	void WriteUint32(uint32 v)
	{
		WriteUint16(v);
		WriteUint16(v >> 16);
	}
	void WriteFloat(float v) { WriteUint32(*(uint32 *)&v); }
	void Write(const CVector &v); // 0x1B1B20
	void Write(const CVector2D &v); // 0x1B1C80
	void Write(const CRGBA &colour); // 0x1B1D70
	void Write(const base::cStringT<char> &s); // 0x1B1DE8
};
struct tNetPart { // which part of a message it is
	uint8 m_number : 7;
	uint8 m_bLast : 1;
};
class cNetReader {
public:
	tNetPart m_part;
	uint8 *m_ptr; // 0x4
	uint8 *m_end; // 0x8
	bool IsAtEnd() { return m_ptr == m_end; }
	uint8 ReadUint8() { return *m_ptr++; }
	uint16 ReadUint16()
	{
		uint16 v = ReadUint8();
		return v | ReadUint8() << 8;
	}
	uint32 ReadUint32()
	{
		uint32 v = ReadUint16();
		return v | ReadUint16() << 16;
	}
	float ReadFloat()
	{
		uint32 v = ReadUint32();
		return *(float *)&v;
	}
	void Read(CVector &v);  // 0x1B1E58
	void Read(CVector2D &v); // 0x1B1F60
	void Read(base::cStringT<char> &s); // 0x1B2010
	void Read(CRGBA &colour); // 0x1B20A0
};
void *FourWheelerType();
struct tNetDoorState { // size 0x20, the start of CDoor
	float m_fAngle, m_fPrevAngle, m_fAngVel;
	CVector m_vecSpeed; // 0x10
	tNetDoorState() : m_fAngle(0.0f), m_fPrevAngle(0.0f), m_fAngVel(0.0f), m_vecSpeed(0.0f, 0.0f, 0.0f) {}
};
namespace _STL {
template<> struct __trivial_assignment<CColPoint> {
	typedef __false_type type;
};
}
template<class T, int32 N> inline T *
End(T (&a)[N])
{
	return a + N;
}

class CAutomobile;
class cNetFourWheelerState : public cNetVehicleState {
public: // vtable 0x48F6D0, size 0x370
	uint16 m_hydraulicState;
	tNetDoorState m_doors[6]; // 0x2B0, eDoors
	cNetFourWheelerState();  // 0x3A30C0
	cNetFourWheelerState(CAutomobile *car); // 0x3A3330
};
class cNetFourWheelerStates : public cNetVehicleStates {
public: // vtable 0x491548
	struct tDoor { // size 0x10
		float m_fMaxAngle, m_fMinAngle;
		int32 m_nDirn;
		uint8 m_nAxis;
		tDoor()
		{
			m_fMaxAngle = 0.0f;
			m_fMinAngle = 0.0f;
			m_nDirn = 0;
			m_nAxis = 0;
		}
		void Init(float minAngle, float maxAngle, int32 dir, uint8 axis)
		{
			m_fMinAngle = minAngle;
			m_fMaxAngle = maxAngle;
			m_nDirn = dir;
			m_nAxis = axis;
		}
	};
	RslNode *m_aNodes[29]; // 0xD0
	tDoor m_doors[6]; // 0x144, eDoors
	cNetFourWheelerStates(); // 0x3A36B0
	virtual void *GetType() { return (void *)FourWheelerType; }
	virtual bool IsA(void *(*type)()) { return type == FourWheelerType || cNetVehicleStates::IsA(type); }
	virtual ~cNetFourWheelerStates(); // 0x3A3710
	virtual void SetTime(tNetTime t); // 0x3A3C68
	virtual void SetOwner(int32 player, int32 number, tNetTime t); // 0x3A3C88
	virtual int32 unk_vt48(); // 0x3A4200
	virtual void unk_vt4C(); // 0x3A41F8
	virtual void InitModel(); // vtable 0x5C, 0x3A3738
	virtual void FindNodes(); // vtable 0x60, 0x3A4208
	void InitDoors();  // 0x3A3758
	void SetDoorAngle(cNetFourWheelerState *state, int32 component, int32 door); // 0x3A3988
	void Compare(cNetFourWheelerState *state, cNetFourWheelerState *old, int32 dt, uint32 *changes); // 0x3A3D28
	void WriteState(cNetWriter *writer, cNetFourWheelerState *state, uint32 *changes); // 0x3A3E98
	void ReadState(cNetReader *reader, cNetFourWheelerState *state); // 0x3A4088
};
// What every kind of thing has in the same form: BASE is the queue above it, STATE its state, KIND the result of
// GetKind
template<class BASE, class STATE, int32 KIND, void *(*TYPE)()> class tNetStates : public BASE {
public:
	virtual void *GetType() { return (void *)TYPE; }
	virtual bool IsA(void *(*type)()) { return type == TYPE || BASE::IsA(type); }
	virtual ~tNetStates() { Clear(); }
	virtual cNetState *NewState() { return new STATE; }
	virtual void DeleteState(cNetState *state) { delete (STATE *)state; }
	virtual cNetState *CloneState(cNetState *state) { return new STATE(*(STATE *)state); }
	virtual bool Equals(cNetState *a, cNetState *b) { return *(STATE *)a == *(STATE *)b; }
	virtual int32 GetKind() { return KIND; } // vtable 0x24, name ours
};
void *AirplaneType();
class CAirplane;
class cNetAirplaneState : public cNetFourWheelerState {
public: // vtable 0x48F658, size 0x390
	// 0x370
	float m_fAttackLift, m_fGearDownL, m_fPropSpeed, m_fYawInput, m_fPitchInput, m_fRollInput, m_fThrottleInput,
		m_fLandingGearStatus;
	cNetAirplaneState();  // 0x11D5B0
	cNetAirplaneState(CAirplane *plane); // 0x11D608
};
template<int32 N> struct tNetChanges { // one bit for each member that is sent; [0] own members, then those of the bases
	uint32 flags[N];
	tNetChanges(uint32 value) { memset(this, value, sizeof(*this)); }
	operator uint32 *() { return flags; }
};
// vtable 0x48F5F0; its base 0x48F668
class cNetAirplaneStates : public tNetStates<cNetFourWheelerStates, cNetAirplaneState, NETKIND_AIRPLANE, AirplaneType> {
public:
	cNetAirplaneStates(); // 0x11D690
	cNetAirplaneStates(CAirplane *plane); // 0x11D6E0
	virtual void SetTime(tNetTime t); // 0x11D7A0
	virtual void Record(tNetTime t); // vtable 0x2C, name ours, 0x11D910
	virtual bool Write(cNetWriter *writer, tNetTime t, tNetTime last); // 0x11D998
	virtual void Read(cNetReader *reader, cNetState *state); // 0x11E3C8
	virtual void SetOwner(int32 player, int32 number, tNetTime t); // 0x11D7D0
	virtual void InitModel(); // 0x11D780
	virtual void FindNodes(); // 0x11E768
	bool WriteChanges(cNetWriter *writer, cNetAirplaneState *state, cNetAirplaneState *old, int32 dt); // 0x11DB20
	void Compare(cNetAirplaneState *state, cNetAirplaneState *old, int32 dt, uint32 *changes); // 0x11DBB0
	void WriteState(cNetWriter *writer, cNetAirplaneState *state, uint32 *changes); // 0x11DEF8
};
// boats, bicycles and bikes
struct tNetVehicleChanges {
	uint32 flags[7];
};
struct tNetBoatChanges {
	uint8 flags;
	tNetVehicleChanges vehicle;
	tNetBoatChanges(uint32 value) { memset(this, value, sizeof(*this)); }
};
struct tNetBikeChanges {
	tNetVehicleChanges vehicle;
	uint32 flags;
	tNetBikeChanges(uint32 value) { memset(this, value, sizeof(*this)); }
};
void *BoatType();
void *BicycleType();
void *BikeType();
void *AutomobileType();
class CBoat;
class CBicycle;
class CBike;
class cNetBoatState : public cNetVehicleState {
public: // vtable 0x48FAF8, size 0x2A0
	cNetBoatState(); // 0x176838
	cNetBoatState(CBoat *boat); // 0x1768A0
};
class cNetBicycleState : public cNetVehicleState {
public: // vtable 0x48F1F0, size 0x2B0
	float m_fRightPedalAngle, m_fLeftPedalAngle, m_fCrankAngle; // 0x2A0, as in CBicycle
	cNetBicycleState(); // 0x102EA0
	cNetBicycleState(CBicycle *bicycle); // 0x102F18
};
class cNetBikeState : public cNetVehicleState {
public: // vtable 0x4913E0, size 0x2B0
	float m_fWheelAngle, m_fLeanLRAngle; // 0x2A0, from CRideAnimData
	uint8 m_wheelStatus[2]; // 0x2A8
	cNetBikeState(); // 0x3994C8
	cNetBikeState(CBike *bike); // 0x399530
};
#define NET_VEHICLE_STATES(kind, vehicle, changes) \
	cNet##kind##States(); \
	cNet##kind##States(vehicle *p); \
	virtual void SetTime(tNetTime t); \
	virtual void Record(tNetTime t); \
	virtual bool Write(cNetWriter *writer, tNetTime t, tNetTime last); \
	virtual void Read(cNetReader *reader, cNetState *state); \
	virtual void SetOwner(int32 player, int32 number, tNetTime t); \
	bool WriteChanges(cNetWriter *writer, cNet##kind##State *state, cNet##kind##State *old, int32 dt); \
	void Compare(cNet##kind##State *state, cNet##kind##State *old, int32 dt, changes *c); \
	void WriteState(cNetWriter *writer, cNet##kind##State *state, changes *c)
// vtable 0x48FA90, 0x176908 to 0x176E4F
class cNetBoatStates : public tNetStates<cNetVehicleStates, cNetBoatState, NETKIND_BOAT, BoatType> {
public:
	NET_VEHICLE_STATES(Boat, CBoat, tNetBoatChanges);
	virtual void FindNodes() {} // 0x4739B8
};
// vtable 0x48F188, 0x103150 to 0x103BD7
class cNetBicycleStates : public tNetStates<cNetVehicleStates, cNetBicycleState, NETKIND_BICYCLE, BicycleType> {
public:
	RslNode *m_aNodes[10]; // 0xD0
	float m_aSuspensionSpringRatio[4]; // 0xF8, of the state shown last
	NET_VEHICLE_STATES(Bicycle, CBicycle, tNetChanges<8>);
	virtual void InitModel(); // 0x103290
	virtual void FindNodes(); // 0x103B90
};
// vtable 0x491378, 0x399830 to 0x39CC17, size 0x120
class cNetBikeStates : public tNetStates<cNetVehicleStates, cNetBikeState, NETKIND_BIKE, BikeType> {
public:
	float m_aSuspensionSpringRatio[4]; // 0xD0, of the state shown last
	RslNode *m_aNodes[10]; // 0xE0
	float m_aWheelZ[2]; // 0x108, FindNodes; the next five as well: members of CBike with these names
	float m_fRearForkLength; // 0x110
	float m_fFrontForkY; // 0x114
	float m_fFrontForkZ; // 0x118
	float m_fFrontForkSlope; // 0x11C
	void Fix(); // 0x39CC18, empty
	NET_VEHICLE_STATES(Bike, CBike, tNetBikeChanges);
	virtual void FindNodes(); // 0x399A98
};
class CNetBike : public CNetVehicle {
public: // vtable 0x491300
	CNetBike(cNetPedStates *states) { m_vehicleType = VEHICLE_TYPE_BIKE; }
	virtual void PreRender(); // 0x399FA0
	virtual void Render() {} // 0x47E2C0
};
void *QuadType();
class CQuad;
class cNetQuadState : public cNetFourWheelerState {
public: // vtable 0x4907C8, size 0x370
	cNetQuadState();
	cNetQuadState(CQuad *vehicle); // 0x2B5DC0
};
// vtable 0x490760; its base 0x4907D8
class cNetQuadStates : public tNetStates<cNetFourWheelerStates, cNetQuadState, NETKIND_QUAD, QuadType> {
public:
	cNetQuadStates(); // 0x2B5E40
	cNetQuadStates(CQuad *vehicle); // 0x2B5E90
	virtual void SetTime(tNetTime t); // 0x2B5F50
	virtual void Record(tNetTime t); // vtable 0x2C, name ours, 0x2B60C0
	virtual bool Write(cNetWriter *writer, tNetTime t, tNetTime last); // 0x2B6148
	virtual void Read(cNetReader *reader, cNetState *state); // 0x2B6450
	virtual void SetOwner(int32 player, int32 number, tNetTime t); // 0x2B5F80
	virtual void InitModel(); // 0x2B5F30
	virtual void FindNodes(); // 0x2B6490
	bool WriteChanges(cNetWriter *writer, cNetQuadState *state, cNetQuadState *old, int32 dt); // 0x2B62D0
	void Compare(cNetQuadState *state, cNetQuadState *old, int32 dt, uint32 *changes); // 0x2B6360
	void WriteState(cNetWriter *writer, cNetQuadState *state, uint32 *changes); // 0x2B6398
};
void *HeliType();
class CHeli;
class cNetHeliState : public cNetFourWheelerState {
public: // vtable 0x491CA0, size 0x370
	cNetHeliState();
	cNetHeliState(CHeli *vehicle); // 0x4038B0
};
// vtable 0x491C38; its base 0x491CB0
class cNetHeliStates : public tNetStates<cNetFourWheelerStates, cNetHeliState, NETKIND_HELI, HeliType> {
public:
	cNetHeliStates(); // 0x403930
	cNetHeliStates(CHeli *vehicle); // 0x403980
	virtual void SetTime(tNetTime t); // 0x403A40
	virtual void Record(tNetTime t); // vtable 0x2C, name ours, 0x403BB0
	virtual bool Write(cNetWriter *writer, tNetTime t, tNetTime last); // 0x403C38
	virtual void Read(cNetReader *reader, cNetState *state); // 0x403F58
	virtual void SetOwner(int32 player, int32 number, tNetTime t); // 0x403A70
	virtual void InitModel(); // 0x403A20
	virtual void FindNodes(); // 0x403F98
	bool WriteChanges(cNetWriter *writer, cNetHeliState *state, cNetHeliState *old, int32 dt); // 0x403DC0
	void Compare(cNetHeliState *state, cNetHeliState *old, int32 dt, uint32 *changes); // 0x403E50
	void WriteState(cNetWriter *writer, cNetHeliState *state, uint32 *changes); // 0x403EA0
};
class CDamageManager;
class tNetDamage {
public: // size 0x18, the part of CDamageManager that is sent
	float m_fWheelDamageEffect;
	uint8 m_wheelStatus[4]; // 0x4
	uint8 m_doorStatus[6]; // 0x8
	uint32 m_lightStatus; // 0x10
	uint32 m_panelStatus; // 0x14
	tNetDamage()
	{
		Reset();
		m_fWheelDamageEffect = 0.75f;
	}
	tNetDamage(CDamageManager &damage);
	void Reset(); // 0x47BAA0
	int32 GetDoorStatus(int32 door) { return m_doorStatus[door]; }
	void SetDoorStatus(int32 door, uint32 status) { m_doorStatus[door] = status; }
	int32 GetPanelStatus(int32 panel) { return (m_panelStatus >> panel * 4) & 0xF; }
	void SetPanelStatus(int32 panel, uint32 status)
	{
		m_panelStatus = m_panelStatus & ~(0xF << panel * 4) | status << panel * 4;
	}
};
class cNetCarState : public cNetFourWheelerState {
public: // vtable 0x491150, size 0x390
	tNetDamage m_damage; // 0x370
	float m_fCarGunLR; // 0x388
	cNetCarState(); // 0x361A50
	cNetCarState(CAutomobile *car); // 0x361A98
};
inline void
tNetDamage::Reset()
{
	memset(this, 0, sizeof(*this));
}
struct tNetCarChanges {
	uint32 flags, damage;
	uint32 fourWheeler[8];
	tNetCarChanges(uint32 value) { memset(this, value, sizeof(*this)); }
};
// vtable 0x4910E8; its base 0x491160; size 0x1D8
class cNetCarStates : public tNetStates<cNetFourWheelerStates, cNetCarState, NETKIND_CAR, AutomobileType> {
public:
	tNetDamage m_damage; // 0x1A8, what is shown now
	float m_aSuspensionSpringRatio[4]; // 0x1C0, of the state shown last
	uint32 m_handlingFlags; // 0x1D0
	cNetCarStates(); // 0x361B40
	cNetCarStates(CAutomobile *car); // 0x361BC0
	virtual void SetTime(tNetTime t); // 0x361D30
	virtual void Record(tNetTime t); // vtable 0x2C, name ours, 0x364450
	virtual bool Write(cNetWriter *writer, tNetTime t, tNetTime last); // 0x3644D8
	virtual void Read(cNetReader *reader, cNetState *state); // 0x364958
	virtual void SetOwner(int32 player, int32 number, tNetTime t); // 0x363F90
	virtual void FindNodes(); // 0x361E50
	void InitDamage(); // 0x361DE8
	void SetPanelDamage(cNetCarState *state, int32 component, int32 panel); // 0x364318
	void SetBumperDamage(cNetCarState *state, int32 component, int32 panel); // 0x364360
	void SetDoorDamage(cNetCarState *state, int32 component, int32 door); // 0x364380
	bool WriteChanges(cNetWriter *writer, cNetCarState *state, cNetCarState *old, int32 dt); // 0x364660
	void Compare(cNetCarState *state, cNetCarState *old, int32 dt, tNetCarChanges *c); // 0x364700
	void WriteState(cNetWriter *writer, cNetCarState *state, tNetCarChanges *c); // 0x3647E0
	uint32 CompareDamage(tNetDamage *damage, tNetDamage *old); // 0x364A78
	void WriteDamage(cNetWriter *writer, tNetDamage *damage, uint32 flags); // 0x364B30
	void ReadDamage(cNetReader *reader, tNetDamage *damage); // 0x364E28
	// 0x365068
	bool SpawnFlyingComponent(
		int32 component, uint32 type, int32 unused, const CVector &moveSpeed, const CVector &turnSpeed, bool scorched);
	void Fix(); // 0x365560
};
class CNetCar : public CNetFourWheeler {
public: // vtable 0x491070
	CNetCar(cNetPedStates *states) : CNetFourWheeler(states) { m_vehicleType = VEHICLE_TYPE_CAR; }
	// the destructor is the implicit one, 0x47BB08
	virtual void PreRender(); // 0x3621F8
	virtual void Render(); // 0x3621F0
	void AddDamagedVehicleParticles(); // 0x3638D8
};
class CNetAirplane : public CNetFourWheeler {
public: // vtable 0x48F578
	float m_fPropAngle; // 0x180
	CNetAirplane(cNetPedStates *states); // 0x11E7D0
	virtual ~CNetAirplane(); // 0x11E810
	virtual void PreRender(); // 0x11E858
	virtual void Render(); // 0x11E838
	void DoHoverSuspensionRatios(); // 0x120348
};
class CNetQuad : public CNetFourWheeler {
public: // vtable 0x4906E8
	CNetQuad(cNetPedStates *states); // 0x2B64B0
	virtual ~CNetQuad(); // 0x2B64F0
	virtual void PreRender(); // 0x2B6538
	virtual void Render(); // 0x2B6518
};
class CNetHeli : public CNetFourWheeler {
public: // vtable 0x491BC0
	float m_fRotorAngle, m_fRearRotorAngle; // 0x180
	CNetHeli(cNetPedStates *states); // 0x404008
	virtual ~CNetHeli(); // 0x404050
	virtual void PreRender(); // 0x404170
	virtual void Render(); // 0x404078
};
inline void *
PedType()
{
	return (void *)PedType;
}
inline cNetVehicleStates *
GetNetVehicle(CEntity *entity)
{
	cNetPedStates *states = ((CNetPed *)entity)->m_pStates;
	return states && states->IsA(VehicleType) ? (cNetVehicleStates *)states : nil;
}
inline void
HideNode(RslNode *node)
{
	RslObject *object = GetFirstObject(node);
	if (object)
		object->flags = 0;
}

inline void *
AirplaneType()
{
	return (void *)AirplaneType;
}

inline void *
BoatType()
{
	return (void *)BoatType;
}

inline void *
BicycleType()
{
	return (void *)BicycleType;
}

inline void *
AutomobileType()
{
	return (void *)AutomobileType;
}

inline void *
BikeType()
{
	return (void *)BikeType;
}

inline void *
HeliType()
{
	return (void *)HeliType;
}

inline void *
QuadType()
{
	return (void *)QuadType;
}
extern int32 unk_4891b0; // only ever written: 1 while things are removed that the other players know
