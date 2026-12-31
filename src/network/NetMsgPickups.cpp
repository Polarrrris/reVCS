// Pickups of the network game (new in VCS, a remainder of the PSP version): their states and the messages about them.
// Names ours, except for those of the messages
#include "tostring.h"
#include "notext.h"
#include "formats.h"
#include "netpickup.h"
#include "netmessages.h"
#include "netlua.h"
#include "multiplayer.h"
#include "modelindices.h"
#include "darkel.h"
#include "object.h"
#include "text.h"
#include "messages.h"
#include "audiomanager.h"
#include "sampman.h"

static cNetMessageType gNetMsgPickupCollected("PICKUPCOLLECTED", 23);
static cNetMessageType gNetMsgPickupRequest("PICKUPREQUEST", 24);
static cNetMessageType gNetMsgPowerupCollected("POWERUPCOLLECTED", 25);

enum {
	POWERUP_MEGA_DAMAGE = 1,
	POWERUP_REGENERATION = 2,
	POWERUP_INVISIBILITY = 4,
	POWERUP_FRENZY = 8,
	POWERUP_BRIEFCASE = 0x20,
};
struct tNetPickupCollectedMessage : public tNetMessageStart {
	uint16 m_number; // 0x4
	uint8 m_player; // 0x6
	int16 m_model __attribute__((packed)); // 0x7
	tNetPickupCollectedMessage(uint16 number, int16 model)
		: tNetMessageStart(sizeof(tNetPickupCollectedMessage), gNetMsgPickupCollected), m_number(number), m_player(0),
		  m_model(model)
	{
	}
};
struct tNetPowerupCollectedMessage : public tNetMessageStart {
	uint8 m_powerup; // 0x4
	uint8 m_time; // 0x5, in seconds
	uint8 m_player; // 0x6
	tNetPowerupCollectedMessage(uint8 powerup, uint8 time, uint8 player)
		: tNetMessageStart(sizeof(tNetPowerupCollectedMessage), gNetMsgPowerupCollected), m_powerup(powerup),
		  m_time(time), m_player(player)
	{
	}
};

cNetPickupState::cNetPickupState() : m_pos(0.0f, 0.0f, 0.0f)
{
	m_bRemoved = true;
	m_nLastPickedUpBy = -1;
}

cNetPickupState::cNetPickupState(const CPickup &pickup) : m_pos(pickup.m_vecPos)
{
	m_bRemoved = pickup.m_bRemoved;
	m_nLastPickedUpBy = pickup.m_nLastPickedUpBy;
}

bool
cNetPickupState::operator==(const cNetPickupState &other) const
{
	return m_pos == other.m_pos && m_bRemoved == other.m_bRemoved;
}

cNetPickupStates::cNetPickupStates(int32 id) : m_id(id), m_bWanted(false)
{
	unk_vt50();
	CPickup *pickup = &CPickups::aPickUps[CPickups::GetActualPickupIndex(m_id)];
	pickup->m_pNetStates = this;
	m_type = pickup->m_eType;
	m_model = pickup->m_eModelIndex;
	m_quantity = pickup->m_nQuantity;
	AddState(m_time, new cNetPickupState(*pickup));
}

cNetPickupStates::cNetPickupStates() : m_id(-1), m_bWanted(false) {}

cNetPickupStates::~cNetPickupStates()
{
	if (m_id != -1)
		CPickups::RemovePickUp(m_id);
}

static void
ProcessPickupCollected(const tNetPickupCollectedMessage &message, int32 player, const tNetTime &time, bool b)
{
}

// the message and the sound of a powerup
#define ANNOUNCE_POWERUP(text) \
	CMessages::AddBigMessage(TheText.Get(text), 1000, 1); \
	remote.m_bank = 0; \
	remote.m_frequency = SampleManager.GetSampleBaseFrequency(181); \
	remote.m_sample = 181; \
	remote.m_counter = 0; \
	remote.m_framesToPlay = 20; \
	AudioManager.DirectlyEnqueueSample(181, 0, 0, 1, remote.m_frequency, 127, 20); \
	sound = true

static void
ProcessPowerupCollected(const tNetPowerupCollectedMessage &message, int32 player, const tNetTime &time, bool b)
{
	CPlayerPed *ped = FindPlayerPed();
	bool sound = false;
	tNetRemoteSoundMessage remote;
	if (gNetGame.IsLocalPlayer(message.m_player)) {
		if (ped && ped->m_nPedState != PED_DIE && ped->m_nPedState != PED_DEAD) {
			uint8 seconds = message.m_time;
			switch (message.m_powerup) {
			case POWERUP_MEGA_DAMAGE:
				if (!ped->HasBonus()) {
					ped->unk_2394a8(seconds * 1000);
					ANNOUNCE_POWERUP("PUPMEGA");
				}
				break;
			case POWERUP_REGENERATION:
				if (!ped->HasBonus()) {
					ped->unk_2394b0(seconds * 1000);
					ANNOUNCE_POWERUP("PUPREGN");
				}
				break;
			case POWERUP_INVISIBILITY:
				if (!ped->HasBonus()) {
					ped->unk_2394b8(seconds * 1000);
					ANNOUNCE_POWERUP("PUPINVS");
				}
				break;
			case POWERUP_FRENZY:
				if (!ped->HasBonus()) {
					CDarkel::StartFrenzy(WEAPONTYPE_ROCKETLAUNCHER, seconds * 1000);
					ANNOUNCE_POWERUP("PUPFREZ");
				}
				break;
			case POWERUP_BRIEFCASE: ped->unk_23adb0(); break;
			}
		}
		if (sound) {
			remote.m_priority = 1;
			remote.m_volume = 127;
		}
	} else if (message.m_powerup != POWERUP_BRIEFCASE) {
		char script[256];
		sprintf(script, "coreLib:Commentate('^S^%s ^T^PUPCOL')", nil);
		cLuaRunner::Instance()->Run(base::cStringT<char>(script));
	}
}

void
cNetPickupStates::Record(tNetTime t)
{
	if (m_bWanted) {
		if (t >= m_wantedTime) {
			m_bWanted = false;
			CPickup *pickup = &CPickups::aPickUps[CPickups::GetActualPickupIndex(m_id)];
			if (pickup->m_bRemoved != true) {
				if (pickup->m_eType == PICKUP_15 || pickup->m_eType == PICKUP_ONCE_TIMEOUT_SECONDS) {
					uint8 powerup;
					if (pickup->m_eModelIndex == gpModelIndices->MI_PICKUP_MEGADAMAGE)
						powerup = POWERUP_MEGA_DAMAGE;
					else if (pickup->m_eModelIndex == gpModelIndices->MI_PICKUP_REGENERATOR)
						powerup = POWERUP_REGENERATION;
					else if (pickup->m_eModelIndex == gpModelIndices->MI_PICKUP_INVISIBLE)
						powerup = POWERUP_INVISIBILITY;
					else if (pickup->m_eModelIndex == gpModelIndices->MI_PICKUP_KILLFRENZY)
						powerup = POWERUP_FRENZY;
					else if (pickup->m_eModelIndex == gpModelIndices->MI_BRIEFCASE)
						powerup = POWERUP_BRIEFCASE;
					else
						powerup = 0;
					tNetPowerupCollectedMessage message(powerup, pickup->m_nQuantity, m_nWantedBy);
					ProcessPowerupCollected(message, m_nWantedBy, gNetGame.GetLocalPlayer()->GetTime(), true);
					pickup->m_nLastPickedUpBy = m_nWantedBy;
					pickup->PickupTheDamnPickup(nil, nil, -1, 100, -1);
				} else {
					int16 model = -1;
					pickup->m_nLastPickedUpBy = m_nWantedBy;
					if (pickup->m_pObject)
						model = pickup->m_pObject->GetModelIndex();
					tNetPickupCollectedMessage message(GetNumber(), model);
					if (gNetGame.IsLocalPlayer(m_nWantedBy))
						ProcessPickupCollected(message, m_nWantedBy, gNetGame.GetLocalPlayer()->GetTime(), true);
					else
						pickup->PickupTheDamnPickup(nil, nil, -1, m_nWantedBy, -1);
				}
			}
		}
	}
	AddState(t, new cNetPickupState(CPickups::aPickUps[CPickups::GetActualPickupIndex(m_id)]));
}

bool
cNetPickupStates::Write(cNetWriter *writer, tNetTime t, tNetTime last)
{
	if (last < m_states.front().first) { // not there any more
		WriteState(writer, (cNetPickupState *)FindAt(t), NETPICKUP_ALL);
		return true;
	}
	cNetPickupState *state = (cNetPickupState *)FindAt(t);
	return WriteChanges(writer, state, (cNetPickupState *)FindExactAt(last));
}

bool
cNetPickupStates::WriteChanges(cNetWriter *writer, cNetPickupState *state, cNetPickupState *old)
{
	bool same = old->m_pos == state->m_pos;
	int32 changes = 0;
	if (!same)
		changes |= NETPICKUP_POSITION;
	if (old->m_bRemoved != state->m_bRemoved)
		changes |= NETPICKUP_REMOVED;
	if (old->m_nLastPickedUpBy != state->m_nLastPickedUpBy)
		changes |= NETPICKUP_COLLECTOR;
	if (changes) {
		WriteState(writer, state, changes);
		return true;
	}
	return false;
}

void
cNetPickupStates::WriteState(cNetWriter *writer, cNetPickupState *state, int32 changes)
{
	writer->WriteUint8(changes);
	if (changes & NETPICKUP_KIND) {
		writer->WriteUint16(m_model);
		writer->WriteUint8(m_quantity);
		writer->WriteUint8(m_type);
	}
	if (changes & NETPICKUP_POSITION)
		writer->Write(state->m_pos);
	if (changes & NETPICKUP_REMOVED)
		writer->WriteUint8(state->m_bRemoved);
	if (changes & NETPICKUP_COLLECTOR)
		writer->WriteUint8(state->m_nLastPickedUpBy);
}

void
cNetPickupStates::Read(cNetReader *reader, cNetState *s)
{
	cNetPickupState *state = (cNetPickupState *)s;
	uint8 changes = reader->ReadUint8();
	if (changes & NETPICKUP_KIND) {
		m_model = reader->ReadUint16();
		m_quantity = reader->ReadUint8();
		m_type = reader->ReadUint8();
	}
	if (changes & NETPICKUP_POSITION)
		reader->Read(state->m_pos);
	if (changes & NETPICKUP_REMOVED)
		state->m_bRemoved = reader->ReadUint8();
	if (changes & NETPICKUP_COLLECTOR)
		state->m_nLastPickedUpBy = reader->ReadUint8();
}

void
cNetPickupStates::SetTime(tNetTime t)
{
	cNetPedStates::SetTime(t);
	cNetPickupState *state = (cNetPickupState *)FindAt(t);
	if (m_id == -1)
		m_id = CPickups::GenerateNewOne(state->m_pos, m_model, m_type, m_quantity, 0, false, nil);
	if (CPickups::GetActualPickupIndex(m_id) >= 0) {
		CPickup *pickup = &CPickups::aPickUps[CPickups::GetActualPickupIndex(m_id)];
		pickup->m_pNetStates = this;
		pickup->m_vecPos = state->m_pos;
		if (pickup->m_bRemoved != state->m_bRemoved && !state->m_bRemoved) {
			if (!gNetGame.IsLocalPlayer(m_nPlayer))
				m_bWanted = false;
		}
		if (state->m_bRemoved == true && pickup->m_pObject) {
			if (!cUnk48F520::Instance()->unk_31BC60())
				pickup->GetRidOfObjects();
		}
		pickup->m_bRemoved = state->m_bRemoved;
	}
}
