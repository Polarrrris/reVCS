// Model ids that the game loads from the level data (gpModelIndices). Names after the Vice City list that is tested in
// the same order; the tree entries have no known names.
#pragma once
#include "modelinfo.h"
#include "modelids.h"
// The table comes with the resource image. Names after the models that the numbers in it stand for, or those of Vice
// City; 0xFFFF there: the three cranes at 0x1E, MI_LIGHTBEAM, MODELID_CRANE_4, MI_MALLFAN, MI_HOTROOMFAN
struct CModelIndices {
	uint16 MI_LAST_MULTIPLAYER_CAR; // 0x00 new: IsCarAllowedInMultiplayer, CCivilianPed::CCivilianPed
	uint16 MI_TRAFFICLIGHTS; // 0x02; the four pieces of a broken traffic light of LCS are gone
	uint16 MI_TRAFFICLIGHTS_VERTICAL; // 0x04
	uint16 MI_TRAFFICLIGHTS_MIAMI; // 0x06
	uint16 MI_TRAFFICLIGHTS_TWOVERTICAL; // 0x08
	uint16 MI_SINGLESTREETLIGHTS1; // 0x0A
	uint16 MI_SINGLESTREETLIGHTS2; // 0x0C
	uint16 MI_SINGLESTREETLIGHTS3; // 0x0E
	uint16 MI_DOUBLESTREETLIGHTS; // 0x10
	uint16 MI_STREETLAMP1, MI_STREETLAMP2; // 0x12
	uint16 MI_TREE[4];  // 0x16 ok
	uint16 MODELID_CRANE_1, MODELID_CRANE_2, MODELID_CRANE_3; // 0x1E ok: CCranes::InitCranes; five cranes, LCS has six
	uint16 MI_LIGHTBEAM; // 0x24
	uint16 MODELID_CRANE_4, MODELID_CRANE_5; // 0x26 ok
	uint16 MI_PARKINGMETER; // 0x2A
	uint16 MI_PARKINGMETER2; // 0x2C
	// 0x2E, no access seen
	uint16 MI_MALLFAN, MI_HOTELFAN_NIGHT, MI_HOTELFAN_DAY, MI_HOTROOMFAN;
	uint16 MI_PHONEBOOTH1; // 0x36
	uint16 MI_WASTEBIN, MI_BIN, MI_POSTBOX1, MI_NEWSSTAND, MI_TRAFFICCONE, MI_DUMP1; // 0x38
	uint16 MI_ROADWORKBARRIER1; // 0x44
	uint16 MI_BUSSIGN1, MI_NOPARKINGSIGN1, MI_PHONESIGN; // 0x46
	uint16 MI_FIRE_HYDRANT; // 0x4C
	uint16 MI_COLLECTABLE1; // 0x4E
	uint16 MI_MONEY; // 0x50
	uint16 MI_CARMINE; // 0x52
	uint16 MI_GARAGEDOOR[23]; // 0x54 ok, one more at 0x12A
	uint16 MI_NAUTICALMINE; // 0x82
	uint16 MI_BRIEFCASE; // 0x84
	uint16 MI_FREEAIMTARGET; // 0x86, target of the free aim (CPlayerPed::SetInitialState), 0xF6 of LCS
	uint16 MI_GLASSFX_COMPOSH; // 0x88
	uint16 MI_EXPLODINGBARREL; // 0x8A
	uint16 MI_ROPE[3]; // 0x8C, CRopes::CreateRopeWithSwatComingDown
	// 0x92, the good and the bad car change the handling (CPickups::GivePlayerGoodiesWithPickUpMI)
	uint16 MI_PICKUP_MEGADAMAGE, MI_PICKUP_REGENERATOR, MI_PICKUP_INVISIBLE, MI_PICKUP_GOOD_CAR, MI_PICKUP_BAD_CAR;
	uint16 MI_PICKUP_ADRENALINE; // 0x9C
	uint16 MI_PICKUP_BODYARMOUR; // 0x9E
	uint16 MI_PICKUP_INFO; // 0xA0
	uint16 MI_PICKUP_HEALTH; // 0xA2
	uint16 MI_PICKUP_BONUS; // 0xA4
	uint16 MI_PICKUP_BRIBE; // 0xA6
	uint16 MI_PICKUP_KILLFRENZY; // 0xA8
	uint16 MI_PICKUP_RAMPAGE_COMPLETED; // 0xAA
	uint16 MI_PICKUP_CAMERA; // 0xAC
	uint16 MI_PICKUP_REVENUE; // 0xAE
	uint16 MI_PICKUP_SAVEGAME; // 0xB0
	uint16 MI_PICKUP_PROPERTY; // 0xB2
	uint16 MI_PICKUP_PROPERTY_FORSALE; // 0xB4
	uint16 MI_PICKUP_CLOTHES; // 0xB6
	uint16 MI_BOLLARDLIGHT; // 0xB8
	uint16 MI_FENCE; // 0xBA
	uint16 MI_FENCE2; // 0xBC
	uint16 MI_PETROLPUMP; // 0xBE
	uint16 MI_PETROLPUMP2; // 0xC0
	uint16 MI_BUOY[6]; // 0xC2 ok (CObject::Init, CPopulation::ConvertToRealObject); LCS has one
	uint16 MI_PARKTABLE1; // 0xCE
	uint16 MI_LAMPPOST1; // 0xD0 (CPlayerPed::FindNewAttackPoints)
	uint16 MI_TREE2[8]; // 0xD2 ok
	uint16 MI_MLAMPPOST; // 0xE2
	uint16 MI_ROADWORKBARRIER1_2; // 0xE4, the same model as at 0x44
	uint16 MI_LITTLEHA_POLICE; // 0xE6
	uint16 MI_TELEGRAPH_POLE; // 0xE8
	uint16 MI_TRAFFICLIGHT01; // 0xEA
	uint16 MI_PARKBENCH; // 0xEC
	uint16 MI_PLC_STINGER; // 0xEE
	uint16 MI_AIRPORTRADAR; // 0xF0
	uint16 MI_RCBOMB; // 0xF2
	uint16 MI_BEACHBALL; // 0xF4
	uint16 MI_SANDCASTLE1, MI_SANDCASTLE2; // 0xF6
	uint16 MI_JELLYFISH, MI_JELLYFISH01; // 0xFA
	uint16 MI_FISH1SINGLE, MI_FISH1S, MI_FISH2SINGLE, MI_FISH2S, MI_FISH3SINGLE, MI_FISH3S; // 0xFE
	uint16 MI_TURTLE, MI_DOLPHIN, MI_SHARK, MI_SUBMARINE; // 0x10A
	uint16 MI_ESCALATORSTEP; // 0x112 ok, CEscalator::Update
	uint16 MI_LOUNGE_WOOD_UP, MI_LOUNGE_TOWEL_UP, MI_LOUNGE_WOOD_DN, MI_LOTION; // 0x114
	uint16 MI_BEACHTOWEL01, MI_BEACHTOWEL02, MI_BEACHTOWEL03, MI_BEACHTOWEL04; // 0x11C
	uint16 MI_FORKLIFT_CRATE; // 0x124, name ours (CAutomobile::ForkliftControl)
	uint16 MI_MPLAYCRATE, MI_MPLAYCRATE_DOORA, MI_MPLAYCRATE_DOORB; // 0x126, container of the network game (CGarages)
	uint16 MI_ISLANDLODMAINLAND, MI_ISLANDLODBEACH; // 0x12C
	uint16 MI_GOLFBALL; // 0x130, leaves a white streak (CEntity::PreRender)
	uint16 MI_FERRISWHEEL[2]; // 0x132, the wheel and its cabin (CFerrisWheel)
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
extern CModelIndices *gpModelIndices;

inline bool
IsExplosiveThingModel(int16 id)
{
	if (id == gpModelIndices->MI_EXPLODINGBARREL || id == gpModelIndices->MI_PETROLPUMP ||
		id == gpModelIndices->MI_PETROLPUMP2)
		return true;
	return false;
}
inline bool
IsLightObject(int16 id)
{
	return id == gpModelIndices->MI_TRAFFICLIGHTS_MIAMI || id == gpModelIndices->MI_MLAMPPOST ||
		id == gpModelIndices->MI_SINGLESTREETLIGHTS1 || id == gpModelIndices->MI_SINGLESTREETLIGHTS2 ||
		id == gpModelIndices->MI_SINGLESTREETLIGHTS3 || id == gpModelIndices->MI_DOUBLESTREETLIGHTS ||
		id == gpModelIndices->MI_TRAFFICLIGHTS_TWOVERTICAL || id == gpModelIndices->MI_TRAFFICLIGHTS ||
		id == gpModelIndices->MI_FENCE || id == gpModelIndices->MI_FENCE2;
}
inline bool
IsTreeModel(int16 id)
{
	if (id == gpModelIndices->MI_TREE[0] || id == gpModelIndices->MI_TREE[1] || id == gpModelIndices->MI_TREE[2] ||
		id == gpModelIndices->MI_TREE[3] || id == gpModelIndices->MI_TREE2[0] || id == gpModelIndices->MI_TREE2[1] ||
		id == gpModelIndices->MI_TREE2[2] || id == gpModelIndices->MI_TREE2[3] || id == gpModelIndices->MI_TREE2[4] ||
		id == gpModelIndices->MI_TREE2[5] || id == gpModelIndices->MI_TREE2[6] || id == gpModelIndices->MI_TREE2[7])
		return true;
	return false;
}
inline bool
IsTreeModel2(int16 id) // name ours: the eight new trees, they bend more in the wind
{
	if (id == gpModelIndices->MI_TREE2[0] || id == gpModelIndices->MI_TREE2[1] || id == gpModelIndices->MI_TREE2[2] ||
		id == gpModelIndices->MI_TREE2[3] || id == gpModelIndices->MI_TREE2[4] || id == gpModelIndices->MI_TREE2[5] ||
		id == gpModelIndices->MI_TREE2[6] || id == gpModelIndices->MI_TREE2[7])
		return true;
	return false;
}
inline bool
IsBuoyModel(int16 id) // name ours
{
	if (id == gpModelIndices->MI_BUOY[0] || id == gpModelIndices->MI_BUOY[1] || id == gpModelIndices->MI_BUOY[2] ||
		id == gpModelIndices->MI_BUOY[3] || id == gpModelIndices->MI_BUOY[4] || id == gpModelIndices->MI_BUOY[5])
		return true;
	return false;
}
inline bool
IsGlass(int id)
{
	CSimpleModelInfo *mi = (CSimpleModelInfo *)CModelInfo::GetModelInfo(id);
	if (!(mi->GetModelType() == MITYPE_SIMPLE || mi->GetModelType() == MITYPE_TIME))
		return false;
	return mi->IsCodeGlass() || mi->IsArtistGlass();
}
