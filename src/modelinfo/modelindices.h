// Model ids that the game loads from the level data (gpModelIndices). Names after the Vice City list that is tested in the same
// order; the tree entries have no known names.
#pragma once
#include "modelinfo.h"
// Fixed ids of pedestrians and weapons (vehicles: vehicle.h); weapons in the order of eWeaponType, MI_NIGHTSTICK etc. by the callers
enum { MI_MALE01 = 7, MI_TAXI_D = 9, MI_SPECIAL01 = 109, MI_NIGHTSTICK = 262, MI_WEAPON_292 = 292 };
enum { NUM_DEFAULT_MODELS = 300 };
enum { MI_PLAYER = 0, MI_COP = 8, MI_SWAT = 9, MI_FBI = 10, MI_ARMY = 11, MI_MEDIC = 12, MI_FIREMAN = 13, MI_LAW_117 = 117, MI_LAW_118, MI_LAW_119 };	// fixed ids; ok, tested by CWanted::WorkOutPolicePresence
struct CModelIndices {		// VCS places, read from the functions that test them (IsTreeModel 3C28A0, CGarages::IsModelIndexADoor 25E6A0, CCranes::InitCranes 25EBB0 ...)
	uint16 unk_0;			// 0x00 new: IsCarAllowedInMultiplayer, CCivilianPed::CCivilianPed
	uint16 MI_TRAFFICLIGHTS;	// 0x02; the four pieces of a broken traffic light of LCS are gone
	uint16 MI_TRAFFICLIGHTS_VERTICAL;	// 0x04
	uint16 MI_TRAFFICLIGHTS_MIAMI;	// 0x06
	uint16 MI_TRAFFICLIGHTS_TWOVERTICAL;	// 0x08
	uint16 MI_SINGLESTREETLIGHTS1;	// 0x0A
	uint16 MI_SINGLESTREETLIGHTS2;	// 0x0C
	uint16 MI_SINGLESTREETLIGHTS3;	// 0x0E
	uint16 MI_DOUBLESTREETLIGHTS;	// 0x10
	uint16 unk_12[2];		// 0x12, two street lights (CCam)
	uint16 MI_TREE[4];		// 0x16 ok
	uint16 MODELID_CRANE_1, MODELID_CRANE_2, MODELID_CRANE_3;	// 0x1E ok: CCranes::InitCranes; five cranes, LCS has six
	uint16 MI_LIGHTBEAM;		// 0x24
	uint16 MODELID_CRANE_4, MODELID_CRANE_5;	// 0x26 ok
	uint16 MI_PARKINGMETER;		// 0x2A
	uint16 MI_PARKINGMETER2;	// 0x2C
	uint16 MI_MALLFAN, MI_HOTELFAN_NIGHT, MI_HOTELFAN_DAY, MI_HOTROOMFAN;	// 0x2E, not proved: by the distance to the neighbours, no access seen
	uint16 MI_PHONEBOOTH1;		// 0x36
	uint16 unk_38[6];
	uint16 MI_ROADWORKBARRIER1;	// 0x44
	uint16 unk_46[3];
	uint16 MI_FIRE_HYDRANT;		// 0x4C
	uint16 MI_COLLECTABLE1;		// 0x4E
	uint16 MI_MONEY;		// 0x50
	uint16 MI_CARMINE;		// 0x52
	uint16 MI_GARAGEDOOR[23];	// 0x54 ok, one more at 0x12A
	uint16 MI_NAUTICALMINE;		// 0x82
	uint16 MI_BRIEFCASE;		// 0x84
	uint16 unk_86;			// target of the free aim (CPlayerPed::SetInitialState), 0xF6 of LCS
	uint16 unk_88;
	uint16 MI_EXPLODINGBARREL;	// 0x8A
	uint16 unk_8C[3];		// 0x8C, CRopes::CreateRopeWithSwatComingDown
	uint16 MI_PICKUP_RACE[5];	// 0x92, name ours; [4] gives the car handling (CPickups::GivePlayerGoodiesWithPickUpMI)
	uint16 MI_PICKUP_ADRENALINE;	// 0x9C
	uint16 MI_PICKUP_BODYARMOUR;	// 0x9E
	uint16 MI_PICKUP_INFO;		// 0xA0
	uint16 MI_PICKUP_HEALTH;	// 0xA2
	uint16 MI_PICKUP_BONUS;		// 0xA4
	uint16 MI_PICKUP_BRIBE;		// 0xA6
	uint16 MI_PICKUP_KILLFRENZY;	// 0xA8, this one or the next is new
	uint16 unk_AA;			// CPickup::Update, CPickups::DoPickUpEffects
	uint16 MI_PICKUP_CAMERA;	// 0xAC
	uint16 MI_PICKUP_REVENUE;	// 0xAE
	uint16 MI_PICKUP_SAVEGAME;	// 0xB0
	uint16 MI_PICKUP_PROPERTY;	// 0xB2
	uint16 MI_PICKUP_PROPERTY_FORSALE;	// 0xB4
	uint16 MI_PICKUP_CLOTHES;	// 0xB6
	uint16 unk_B8;			// a street light (CCam)
	uint16 MI_FENCE;		// 0xBA
	uint16 MI_FENCE2;		// 0xBC
	uint16 MI_PETROLPUMP;		// 0xBE
	uint16 MI_PETROLPUMP2;		// 0xC0
	uint16 MI_BUOY[6];		// 0xC2 ok (CObject::Init, CPopulation::ConvertToRealObject); LCS has one
	uint16 unk_CE;
	uint16 MI_LAMPPOST1;		// 0xD0 (CPlayerPed::FindNewAttackPoints)
	uint16 MI_TREE2[8];		// 0xD2 ok
	uint16 MI_MLAMPPOST;		// 0xE2
	uint16 unk_E4;
	uint16 MI_LITTLEHA_POLICE;	// 0xE6
	uint16 unk_E8;			// a street light (CCam)
	uint16 MI_TRAFFICLIGHT01;	// 0xEA
	uint16 MI_PARKBENCH;		// 0xEC
	uint16 MI_PLC_STINGER;		// 0xEE
	uint16 MI_AIRPORTRADAR;		// 0xF0
	uint16 MI_RCBOMB;		// 0xF2
	uint16 MI_BEACHBALL;		// 0xF4
	uint16 unk_F6[14];
	uint16 MI_ESCALATORSTEP;	// 0x112 ok, CEscalator::Update
	uint16 unk_114[8];
	uint16 MI_FORKLIFT_CRATE;	// 0x124, name ours (CAutomobile::ForkliftControl)
	uint16 unk_126[2];		// CGarages::Update
	uint16 MI_GARAGEDOOR24;		// 0x12A ok, name ours
	uint16 unk_12C[2];
	uint16 unk_130;		// something thrown that leaves a white streak (CEntity::PreRender)
	uint16 unk_132[2];		// 0x132, CBridge::FindBridgeEntities: probably the lift (written to 0x486020) and one more part
	// Not a part of the table. No use of these LCS entries was found in VCS; they stay here only until the
	// functions that name them are rewritten. The places are wrong.
	uint16 MODELID_CRANE_6;
	uint16 MI_TRAFFICLIGHTS_PART[4];
	uint16 MI_CRUSHERBODY, MI_CRUSHERLID;
	uint16 MI_BRIDGELIFT, MI_BRIDGEWEIGHT, MI_BRIDGEROADSEGMENT;
	uint16 MI_MAGNET;
	uint16 MI_BLIMP_NIGHT, MI_BLIMP_DAY;
	uint16 MI_YT_MAIN_BODY, MI_YT_MAIN_BODY2;
};
extern CModelIndices* gpModelIndices;
enum { MI_TRAIN = -939 };	// models that VCS does not have carry numbers from -1000 up
enum { MI_RCBANDIT = -943 };	// some places build it as an unsigned constant: (uint32)MI_RCBANDIT
enum { MI_CAR_DOOR = 310, MI_CAR_BUMPER = 311, MI_CAR_PANEL = 312, MI_CAR_BONNET = 313, MI_CAR_BOOT = 314, MI_CAR_WHEEL = 315, MI_BODYPART1 = 316, MI_BODYPART2 = 317, MI_GOLFCLUB = 333, MI_GRENADE = 342, MI_TEARGAS = 343, MI_MOLOTOV = 344, MI_MISSILE = 345, MI_SHOTGUN = 349 };

inline bool IsExplosiveThingModel(int16 id)
{
	if(id == gpModelIndices->MI_EXPLODINGBARREL || id == gpModelIndices->MI_PETROLPUMP || id == gpModelIndices->MI_PETROLPUMP2)
		return true;
	return false;
}
inline bool IsLightObject(int16 id)
{
	return id == gpModelIndices->MI_TRAFFICLIGHTS_MIAMI || id == gpModelIndices->MI_MLAMPPOST ||
		id == gpModelIndices->MI_SINGLESTREETLIGHTS1 || id == gpModelIndices->MI_SINGLESTREETLIGHTS2 || id == gpModelIndices->MI_SINGLESTREETLIGHTS3 ||
		id == gpModelIndices->MI_DOUBLESTREETLIGHTS || id == gpModelIndices->MI_TRAFFICLIGHTS_TWOVERTICAL ||
		id == gpModelIndices->MI_TRAFFICLIGHTS || id == gpModelIndices->MI_FENCE || id == gpModelIndices->MI_FENCE2;
}
inline bool IsTreeModel(int16 id)
{
	if(id == gpModelIndices->MI_TREE[0] ||
		id == gpModelIndices->MI_TREE[1] ||
		id == gpModelIndices->MI_TREE[2] ||
		id == gpModelIndices->MI_TREE[3] ||
		id == gpModelIndices->MI_TREE2[0] ||
		id == gpModelIndices->MI_TREE2[1] ||
		id == gpModelIndices->MI_TREE2[2] ||
		id == gpModelIndices->MI_TREE2[3] ||
		id == gpModelIndices->MI_TREE2[4] ||
		id == gpModelIndices->MI_TREE2[5] ||
		id == gpModelIndices->MI_TREE2[6] ||
		id == gpModelIndices->MI_TREE2[7])
		return true;
	return false;
}
inline bool IsTreeModel2(int16 id)	// name ours: the eight new trees, they bend more in the wind
{
	if(id == gpModelIndices->MI_TREE2[0] ||
		id == gpModelIndices->MI_TREE2[1] ||
		id == gpModelIndices->MI_TREE2[2] ||
		id == gpModelIndices->MI_TREE2[3] ||
		id == gpModelIndices->MI_TREE2[4] ||
		id == gpModelIndices->MI_TREE2[5] ||
		id == gpModelIndices->MI_TREE2[6] ||
		id == gpModelIndices->MI_TREE2[7])
		return true;
	return false;
}
inline bool IsBuoyModel(int16 id)	// name ours
{
	if(id == gpModelIndices->MI_BUOY[0] ||
id == gpModelIndices->MI_BUOY[1] ||
id == gpModelIndices->MI_BUOY[2] ||
id == gpModelIndices->MI_BUOY[3] ||
id == gpModelIndices->MI_BUOY[4] ||
id == gpModelIndices->MI_BUOY[5]) return true;
	return false;
}
inline bool IsGlass(int id)
{
	CSimpleModelInfo *mi = (CSimpleModelInfo*)CModelInfo::GetModelInfo(id);
	if(!(mi->GetModelType() == MITYPE_SIMPLE || mi->GetModelType() == MITYPE_TIME))
		return false;
	return mi->IsCodeGlass() || mi->IsArtistGlass();
}
