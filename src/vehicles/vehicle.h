// CVehicle and the classes derived from it. Layouts settled for VCS: CVehicle 0x3B0, CAutomobile 0x820, CBike 0x6C0,
// CBoat 0x4A0 at least (constructors 0x3E5FF8, 0x1337F0, 0x335298, 0x19C200, aligned comparison with LCS; pool element
// 0x8C0). "unk_" members: seen in the constructor or not at all
#pragma once
#include "physical.h"
#include "autopilot.h"
#include "handling.h"
#include "door.h"
#include "damagemanager.h"
#include "crime.h"
#include "modelinfo.h"
#include "weapon.h"
#include "animation.h"
#include "modelindices.h"
class CPed;
class CPlayerPed;
class CCopPed;
class CFire;
enum { RANDOM_VEHICLE = 1, MISSION_VEHICLE = 2, PARKED_VEHICLE = 3, PERMANENT_VEHICLE = 4 };
// tHandlingData::Flags. The two words have the order of San Andreas; names as in LCS where the use is the same
enum {
	HANDLING_1G_BOOST = 1,
	HANDLING_2G_BOOST = 2,
	HANDLING_NONPLAYER_STABILISER = 4,
	HANDLING_NEUTRALHANDLING = 8,
	HANDLING_NO_HANDBRAKE = 0x10,
	HANDLING_REARWHEEL_STEER = 0x20,
	HANDLING_NARROW_FRONTW = 0x200,
	HANDLING_FAT_REARW = 0x4000,
	HANDLING_UNK19 = 0x80000,
	HANDLING_BAD_INSAND = 0x100000,
	HANDLING_GOOD_INSAND = 0x200000,
	HANDLING_HALOGEN_LIGHTS = 0x400000,
	HANDLING_AMPHIBIOUS = 0x800000,
	HANDLING_UNK28 = 0x10000000,
	HANDLING_REARWHEEL_1ST = 0x20000000
};
// tHandlingData::ModelFlags
enum {
	HANDLING_IS_VAN = 1,
	HANDLING_IS_BUS = 2,
	HANDLING_IS_LOW = 4,
	HANDLING_IS_BIG = 8,
	HANDLING_REV_BONNET = 0x10,
	HANDLING_HANGING_BOOT = 0x20,
	HANDLING_TAILGATE_BOOT = 0x40,
	HANDLING_NOSWING_BOOT = 0x80,
	HANDLING_NO_DOORS = 0x100,
	HANDLING_TANDEM_SEATS = 0x200,
	HANDLING_SIT_IN_BOAT = 0x400,
	HANDLING_HAS_NO_ROOF = 0x800,
	HANDLING_NO_EXHAUST = 0x1000,
	HANDLING_DBL_EXHAUST = 0x2000,
	HANDLING_MODEL_UNK14 = 0x4000,
	HANDLING_IS_BIKE = 0x1000000,
	HANDLING_IS_HELI = 0x2000000,
	HANDLING_IS_PLANE = 0x4000000,
	HANDLING_IS_BOAT = 0x8000000,
	HANDLING_UNKNOWN = 0x40000000
};
// Component numbers from the tables of the game (cars 0x489258, planes 0x4895B8, helicopters 0x4897F8, quads 0x489C48)
enum eCarNodes {
	CAR_CHASSIS = 1,
	CAR_WHEEL_RF,
	CAR_WHEEL_RM,
	CAR_WHEEL_RB,
	CAR_WHEEL_LF,
	CAR_WHEEL_LM,
	CAR_WHEEL_LB,
	CAR_DOOR_RF,
	CAR_DOOR_RR,
	CAR_DOOR_LF,
	CAR_DOOR_LR,
	// 21: missing in the table
	CAR_BUMP_FRONT,
	CAR_BUMP_REAR,
	CAR_WING_RF,
	CAR_WING_LF,
	CAR_WING_RR,
	CAR_WING_LR,
	CAR_BONNET,
	CAR_BOOT,
	CAR_WINDSCREEN,
	CAR_FORKS = 22,
	NUM_CAR_NODES
};
enum ePlaneNodes {
	PLANE_STATIC_PROP = 12,
	PLANE_MOVING_PROP,
	PLANE_STATIC_PROP2,
	PLANE_MOVING_PROP2,
	PLANE_RUDDER,
	PLANE_ELEVATOR_L,
	PLANE_ELEVATOR_R,
	PLANE_AILERON_L,
	PLANE_AILERON_R,
	// 1 to 11 as in a car
	PLANE_GEAR_L,
	PLANE_GEAR_R,
	PLANE_MISC_A,
	PLANE_MISC_B,
	PLANE_F_ELEVATOR_L,
	PLANE_F_ELEVATOR_R,
	NUM_PLANE_NODES
};
// 1 to 11 as in a car
enum eHeliNodes {
	HELI_STATIC_ROTOR = 12,
	HELI_MOVING_ROTOR,
	HELI_STATIC_ROTOR2,
	HELI_MOVING_ROTOR2,
	HELI_RUDDER,
	HELI_ELEVATORS,
	HELI_MISC_A,
	HELI_MISC_B,
	HELI_MISC_C,
	HELI_MISC_D,
	NUM_HELI_NODES
};
// 2 to 11 as in a car
enum eQuadNodes {
	QUAD_CHASSIS = 12,
	QUAD_BODY_FRONT,
	QUAD_BODY_REAR,
	QUAD_SUSPENSION_RF,
	QUAD_SUSPENSION_LF,
	QUAD_REAR_AXLE,
	QUAD_HANDLEBARS,
	QUAD_MISC_A,
	QUAD_MISC_B,
	NUM_QUAD_NODES
};
enum { NUM_VEHICLE_NODES = 29 }; // ok (SetupModelNodes)
RslObject *SetVehicleElementVisibilityCB(RslObject *object, void *data); // 0x133780, in Automobile.cpp
RslObject *GetVisibleObjectCB(RslObject *object, void *data); // 0x394158, name ours
RslObject *GetCurrentElementObjectCB(RslObject *object, void *data); // 0x1337C8, Automobile.cpp
RslObject *GetFirstElementObjectCB(RslObject *object, void *data); // 0x1337E0, Automobile.cpp, name ours
enum {
	CAR_DOOR_FLAG_UNKNOWN = 0,
	CAR_DOOR_FLAG_LF = 1,
	CAR_DOOR_FLAG_LR = 2,
	CAR_DOOR_FLAG_RF = 4,
	CAR_DOOR_FLAG_RR = 8
};
// 9 ok
enum eCarLock {
	CARLOCK_NOT_USED,
	CARLOCK_UNLOCKED,
	CARLOCK_LOCKED,
	CARLOCK_LOCKOUT_PLAYER_ONLY,
	CARLOCK_LOCKED_PLAYER_INSIDE,
	CARLOCK_LOCKED_INITIALLY,
	CARLOCK_FORCE_SHUT_DOORS,
	CARLOCK_7,
	CARLOCK_8,
	CARLOCK_LOCKED_BUT_CAN_BE_DAMAGED = 9
};
enum eBombType {
	CARBOMB_NONE,
	CARBOMB_TIMED,
	CARBOMB_ONIGNITION,
	CARBOMB_REMOTE,
	CARBOMB_TIMEDACTIVE,
	CARBOMB_ONIGNITIONACTIVE
};
enum eDoors { DOOR_BONNET, DOOR_BOOT, DOOR_FRONT_LEFT, DOOR_FRONT_RIGHT, DOOR_REAR_LEFT, DOOR_REAR_RIGHT };
enum ePanels {
	VEHPANEL_FRONT_LEFT,
	VEHPANEL_FRONT_RIGHT,
	VEHPANEL_REAR_LEFT,
	VEHPANEL_REAR_RIGHT,
	VEHPANEL_WINDSCREEN,
	VEHBUMPER_FRONT,
	VEHBUMPER_REAR
};
enum {
	CAR_PIECE_BONNET = 1,
	CAR_PIECE_BOOT,
	CAR_PIECE_BUMP_FRONT,
	CAR_PIECE_BUMP_REAR,
	CAR_PIECE_DOOR_LF,
	CAR_PIECE_DOOR_RF,
	CAR_PIECE_DOOR_LR,
	CAR_PIECE_DOOR_RR,
	CAR_PIECE_WING_LF,
	CAR_PIECE_WING_RF,
	CAR_PIECE_WING_LR,
	// 13 to 16 ok: LF, RF, LR, RR
	CAR_PIECE_WING_RR,
	CAR_PIECE_WHEEL_LF,
	CAR_PIECE_WHEEL_RF,
	CAR_PIECE_WHEEL_LR,
	CAR_PIECE_WHEEL_RR,
	CAR_PIECE_WINDSCREEN
};
enum tWheelState { WHEEL_STATE_NORMAL, WHEEL_STATE_SPINNING, WHEEL_STATE_SKIDDING, WHEEL_STATE_FIXED };
enum eFlightModel {
	FLIGHT_MODEL_DODO,
	FLIGHT_MODEL_RCPLANE,
	FLIGHT_MODEL_RCHELI,
	FLIGHT_MODEL_SEAPLANE,
	FLIGHT_MODEL_PLANE_UNUSED,
	FLIGHT_MODEL_PLANE,
	FLIGHT_MODEL_HELI,
	FLIGHT_MODEL_7,
	FLIGHT_MODEL_AUTOGYRO
}; // 7 has no code of its own, 8 has a propeller and a free rotor; name of 8 ours
// ok
enum eVehicleAppearance {
	VEHICLE_APPEARANCE_NONE,
	VEHICLE_APPEARANCE_CAR,
	VEHICLE_APPEARANCE_BIKE,
	VEHICLE_APPEARANCE_HELI,
	VEHICLE_APPEARANCE_BOAT,
	VEHICLE_APPEARANCE_PLANE
};
enum {
	CARWHEEL_FRONT_LEFT,
	CARWHEEL_REAR_LEFT,
	CARWHEEL_FRONT_RIGHT,
	CARWHEEL_REAR_RIGHT,
	BIKEWHEEL_FRONT = 0,
	BIKEWHEEL_REAR
};
enum eBikeWheelSpecial { BIKE_WHEELSPEC_0, BIKE_WHEELSPEC_1, BIKE_WHEELSPEC_2, BIKE_WHEELSPEC_3 };
// jump tables 0x3C8430, 0x3C8450; the numbers differ from Vice City
enum { ROTOR_BOTTOM = -3, ROTOR_BACK, ROTOR_LEFT, ROTOR_RIGHT = 1, ROTOR_FRONT, ROTOR_TOP };
// Vehicle models. Names in the order of the game's default.ide; the values from 0xFFFFFC00 up are Vice City models that
// LCS does not have VCS numbers proven by the code that tests them (police: ChoosePoliceCarModel 0x432BE8, sirens
// 0x3E9768, taxis 0x3E8C40, cranes 0x260848). The vehicles of the game are 171..280, the negative ones are models that
// are not in it.
enum {
	MI_170 = 170, // the first vehicle; swims (CAutomobile::ProcessBuoyancy)
	MI_CADDY = -1000,
	MI_FORKLIFT = 251, // (name ours)
	MI_BORGNINE = -959,
	MI_DODO = -950,
	MI_KAUFMAN = -937,
	MI_SECURICA = -958,
	MI_BFINJECT = -967,
	MI_CABBIE = 183,
	MI_POLICEBIKE = 191,
	MI_FBICAR = 193,
	MI_FIRETRUCK = 194,
	MI_VICECHEE = 204,
	MI_STALLION = 206,
	MI_POLICE = 207,
	MI_PCJ600 = 212,
	MI_BARRACKS = 218,
	MI_PREDATOR = 219,
	MI_TAXI = 226,
	MI_AMBULAN = 227,
	MI_ENFORCER = 234,
	MI_COACH = 237,
	MI_MRWHOOP = 244,
	MI_RHINO = 246,
	MI_MARQUIS = 248,
	MI_TROPIC = 250,
	MI_CHOPPER = 261,
	// boats: RenderWaterOutPolys
	MI_HUNTER = 275,
	MI_SKIMMER = 278,
	MI_REEFER = 214,
	MI_SPEEDER = 215,
	MI_DINGHY = -997,
	MI_COASTG = 277,
	MI_RIO = 249,
	MI_SQUALO = 257,
	MI_JETSKI = 233,
	// new boats, names ours
	MI_BOAT_185 = 185,
	MI_BOAT_225 = 225,
	MI_BOAT_247 = 247,
	MI_JETMAX = 258,
	MI_BOAT_264 = 264,
	// CHeli: 173 with two machine guns, 978 with another rear rotor; names ours
	MI_HELI_173 = 173,
	MI_HELI_260 = 260,
	MI_HELI_964 = -964,
	MI_HELI_978 = -978,
	// CAirplane, names ours: 981 and 982 with coloured smoke, 975 and 977 the big ones
	MI_PLANE_982 = -982,
	MI_PLANE_981 = -981,
	MI_PLANE_980 = -980,
	MI_PLANE_979 = -979,
	MI_PLANE_977 = -977,
	MI_PLANE_976 = -976,
	MI_PLANE_975 = -975,
	MI_PLANE_974 = -974,
	// bikes that are harder to be thrown off (CBike::VehicleDamage), names ours
	MI_BIKE_205 = 205,
	MI_BIKE_231 = 231,
	MI_BIKE_232 = 232,
	MI_COPBIKE = 191,
	MI_BUS = -966,
	MI_LOVEFIST = -989,
	MI_STRETCH = 228,
	// not identified in VCS yet: LCS numbers
	MI_LANDSTAL = 131,
	MI_IDAHO = 132,
	MI_STINGER = 254,
	MI_LINERUN = 134,
	MI_PEREN = 135,
	MI_SENTINEL = 136,
	MI_PATRIOT = 137,
	MI_TRASH = 139,
	MI_MANANA = 141,
	MI_INFERNUS = 142,
	MI_BLISTA = 143,
	MI_PONY = 144,
	MI_MULE = 145,
	MI_CHEETAH = 146,
	MI_MOONBEAM = 149,
	MI_ESPERANT = 150,
	MI_KURUMA = 152,
	MI_BOBCAT = 153,
	MI_HEARSE = 156,
	MI_BANSHEE = 160,
	MI_RUMPO = 168,
	MI_BELLYUP = 170,
	MI_MRWONGS = 171,
	MI_MAFIA = 172,
	MI_YARDIE = 173,
	MI_YAKUZA = 174,
	MI_DIABLOS = 175,
	MI_COLUMB = 176,
	MI_HOODS = 177,
	MI_PANLANT = 178,
	MI_FLATBED = 179,
	MI_YANKEE = 180,
	MI_TOYZ = 182,
	MI_CAMPVAN = 183,
	MI_BALLOT = 184,
	MI_SHELBY = 185,
	MI_PONTIAC = 186,
	MI_ESPRIT = 187,
	MI_AMMOTRUCK = 188,
	MI_HOTROD = 189,
	MI_SINDACCO = 190,
	MI_FORELLI = 191,
	MI_FERRY = 192,
	MI_GHOST = 193,
	MI_ESCAPE = 198,
	MI_AIRTRAIN = 280,
	MI_DEADDODO = -962,
	MI_ANGEL = 202,
	MI_PIZZABOY = 203,
	MI_NOODLEBOY = 204,
	MI_FAGGIO = 206,
	MI_FREEWAY = 207,
	MI_AVENGER = 208,
	MI_MANCHEZ = 209,
	MI_SANCHEZ = 210,
	MI_RCGOBLIN = -971,
	MI_RCRAIDER = -972,
	MI_MAVERICK = 214,
	MI_POLMAV = 215,
	MI_VCNMAV = 216,
	MI_CAR_268 = 268, // has a siren light like the FBI car; name ours
	MI_HARRIER = -983, // thrust turned by a nozzle (FlyingControl); not in the game, name ours
	MI_FBIRANCH = -982,
	MI_SEASPAR = 263,
	MI_SPARROW = -995,
	MI_VOODOO = -994,
	MI_SANDKING = 245,
	MI_BAGGAGE = -963,
	MI_TOPFUN = -955,
	MI_RCBARON = -984,
	MI_PHEONIX = -991,
};
// size 0x184 ok, name ours
struct CWakeTrail {
	uint16 numPoints;
	CVector2D points[32];
	float lifeTime[32];
	CWakeTrail() : numPoints(0) {}
	void AddPoint(class CVehicle *vehicle);
};
class CWaterWake;
class CVehicle : public CPhysical {
public:
	static float rcHeliHeightLimit; // 0x48A150, only written in VCS
	// 3d88b8..3d88dc
	static bool bWheelsOnlyCheat, bAllDodosCheat, bCheat3, bCheat4, bCheat5, bAllTaxisHaveNitro, bHoverCheat, bCheat8,
		bCheat9, bCheat10;
	tHandlingData *pHandling; // 0x160 ok
	tFlyingHandlingData *pFlyingHandling; // 0x164 ok
	tBoatHandlingData *pBoatHandling; // 0x168 ok, in CBoat in LCS; an amphibious car has one, too
	// 0x16C ok, name ours: further handling data of an amphibious car (model info 0x4C)
	tAmphibiousHandlingData *pAmphibiousHandling;
	CWaterWake *m_pWaterWakeLeft, *m_pWaterWakeRight; // 0x170 ok, name ours: boats and amphibious cars
	CAutoPilot AutoPilot;  // 0x180 ok
	int32 unk_220;   // 0
	CRGBA m_currentColour1;  // 0x224 ok, a number in LCS
	CRGBA m_currentColour2;  // 0x228 ok
	int8 m_aExtras[2];  // 0x22C ok
	uint16 m_nAlarmState;  // 0x22E ok
	uint16 m_nRouteSeed;  // 0x230 ok
	uint8 m_nNumGettingIn;  // 0x232 ok
	uint8 m_nGettingInFlags; // 0x233 ok
	uint8 m_nGettingOutFlags; // 0x234 ok
	uint8 m_nNumMaxPassengers; // 0x235 ok; m_nNumPassengers, before them in LCS, no longer exists (GetNumPassengers)
	uint8 unk_236[0x1A];
	CEntity *m_pCurGroundEntity; // 0x250 ok
	CFire *m_pCarFire;  // 0x254 ok
	float m_fSteerAngle;  // 0x258 ok
	float m_fGasPedal;  // 0x25C ok
	float m_fBrakePedal;  // 0x260 ok
	uint8 VehicleCreatedBy;  // 0x264 ok
	// 0x265, bit 40 of the 64-bit word at 0x260 ok; order as in LCS, nearly all checked one by one
	uint32 bIsLawEnforcer : 1;
	uint32 bIsAmbulanceOnDuty : 1; // 41 ok
	uint32 bIsFireTruckOnDuty : 1; // 42 ok
	uint32 bIsLocked : 1;  // 43 ok
	uint32 bEngineOn : 1;  // 44 ok
	bool bIsHandbrakeOn : 1; // 45 ok, the only one read by shift in LCS
	uint32 bLightsOn : 1;  // 46 ok
	uint32 bFreebies : 1;  // 47 ok
	uint32 bIsVan : 1;  // 48 ok
	uint32 bIsBus : 1;  // 49 ok
	uint32 bIsBig : 1;  // 50 ok
	uint32 bLowVehicle : 1;  // 51 ok
	uint32 bComedyControls : 1; // 52
	uint32 bWarnedPeds : 1;  // 53 ok
	uint32 bCraneMessageDone : 1; // 54 ok
	uint32 bExtendedRange : 1; // 55 ok
	uint32 bTakeLessDamage : 1; // 56 ok
	uint32 bIsDamaged : 1;  // 57 ok
	uint32 bHasBeenOwnedByPlayer : 1; // 58 ok
	uint32 bFadeOut : 1;  // 59 ok
	uint32 bIsBeingCarJacked : 1; // 60 ok
	uint32 bCreateRoadBlockPeds : 1; // 61 ok
	uint32 bCanBeDamaged : 1; // 62 ok
	uint32 bUsingSpecialColModel : 1; // 63 ok
	uint32 bFixedColour : 1; // 0x268 bit 0 ok, in CAutomobile in LCS (m_bike_flag01 in CBike)
	uint32 bUnk268_1 : 1;  // bUnk258_0 of LCS, cleared by SetDriver
	uint32 bOccupantsHaveBeenGenerated : 1; // 2 ok
	uint32 bGunSwitchedOff : 1; // 3 ok
	uint32 bVehicleColProcessed : 1; // 4 ok
	uint32 bIsCarParkVehicle : 1; // 5 ok
	uint32 bHasAlreadyBeenRecorded : 1; // 6
	uint32 bPartOfConvoy : 1; // 7 ok
	uint32 bHeliMinimumTilt : 1; // 8 ok
	uint32 bAudioChangingGear : 1; // 9 ok
	uint32 bIsDrowning : 1;  // 10 ok
	uint32 bTyresDontBurst : 1; // 11 ok
	uint32 bCreatedAsPoliceVehicle : 1; // 12 ok
	uint32 bRestingOnPhysical : 1; // 13 ok
	uint32 bParking : 1;  // 14 ok
	uint32 bCanPark : 1;  // 15 ok
	uint32 bIsReward : 1;  // bUnk258_30 of LCS
	uint32 bWaterTight : 1;  // 17 ok, in CAutomobile and CBike in LCS: no damage for non-player peds
	uint32 bMoreResistantToDamage : 1; // 18 ok, in CAutomobile in LCS (m_bike_flag02 in CBike)
	uint32 bFliesAsRCHeli : 1; // 19 to 29: new, except the siren
	uint32 bUnk268_20 : 1;
	uint32 m_bSirenOrAlarm : 1; // 21 ok (CCarAI, MakeSirenList), a byte of its own in LCS
	uint32 bUnk268_22 : 1;
	uint32 bCanFireProjectiles : 1;
	uint32 bHasFixedMachineGuns : 1;
	uint32 bHasBeenPhotographed : 1;
	uint32 bControlSkipped : 1;
	uint32 bIsInWorld : 1;
	uint32 bUnk268_28 : 1;
	uint32 bTouchesWater : 1;
	int8 unk_26C;   // ok, -1 when there is no driver
	uint8 unk_26D;
	int16 unk_26E;   // set when a plane or helicopter is created: 150, 240, 360
	uint8 m_numPedsUseItAsCover; // 0x270 ok
	uint8 m_nAmmoInClip;  // 0x271 ok
	uint8 m_nRoadblockType;  // 0x272 ok
	uint8 m_bGarageTurnedLightsOff; // 0x273 ok, set while a respray or bomb shop closes
	float m_fWheelspinShake; // 0x274 ok, name ours: averaged over the wheels that spin
	float m_fMaxHealth;  // 0x278, 1000.0 like the health, new: the full health, probably (CGarage::Update)
	float m_fHealth;  // 0x27C ok
	float m_fSummedAcceleration; // 0x280, 0.0
	float m_fChangeGearTime; // 0x284 ok
	uint32 m_nSetPieceExtendedRangeTime; // 0x288 ok
	uint32 m_nGunFiringTime; // 0x28C ok
	uint32 m_nTimeOfDeath;  // 0x290 ok
	CEntity *m_pBlowUpEntity; // 0x294 ok
	float m_fMapObjectHeightAhead; // 0x298 ok
	float m_fMapObjectHeightBehind; // 0x29C ok
	eCarLock m_nDoorLock;  // 0x2A0 ok
	int32 m_nNextShotTime;  // 0x2A4, 0, new
	CEntity *m_pLastDamageEntity; // 0x2A8 ok
	uint16 unk_2AC;
	uint16 m_nTimeBlocked;  // 0x2AE ok
	uint16 m_nBombTimer;  // 0x2B0 ok
	uint32 m_nCarHornTimer;  // 0x2B4 ok
	int8 m_nLastDamagePlayer; // 0x2B8, name of the Lua functions
	uint8 m_nCurrentGear;  // 0x2B9 ok
	uint8 m_nRadioStation;  // 0x2BA ok
	uint8 m_bRainAudioCounter; // 0x2BB ok
	uint8 m_bRainSamplesCounter; // 0x2BC ok
	uint8 m_nBladeCollisionDelay; // 0x2BD, 0, new (DoBladeCollision)
	int8 m_nLastHitNetPlayer; // 0x2BE ok, name ours: number of the other player whose ped it hit last, -1
	int8 m_nLastHitNetPlayerTimer; // 0x2BF ok, name ours: a countdown from 20 (CPhysical::ProcessCollisionSectorList)
	uint8 m_nCarHornPattern; // 0x2C0 ok
	uint8 m_nCarHornDelay;  // 0x2C1 ok
	uint8 unk_2C2 : 2;  // 0x2C2: the constructor clears two bits, no other use found
	uint8 m_comedyControlState; // 0x2C3 ok
	int32 m_nEngineSoundFreq, m_nEngineSoundVolume; // 0x2C4, ok
	CWakeTrail *m_pWakeTrail; // 0x2CC, name ours: boats and amphibious cars; members of CBoat in LCS
	CStoredCollPoly m_aCollPolys[2]; // 0x2D0 ok, valid at 0x300 and 0x340
	float m_fSteerInput;  // 0x350 ok
	int32 m_vehType;  // 0x354 ok
	// 0x358, a second type, written with the first: the class the vehicle belongs to (a jetski is 2 above and 1 here)
	int32 m_vehClassType;
	int32 unk_35C;
	int32 m_nRopeType;  // 0x360, 0, new
	uint8 unk_364[0xC];
	CVector m_vecRopeOffset; // 0x370, 0, new (CAutomobile::ProcessControl)
	int8 m_nColourVariation; // 0x380 ok, name ours: result of ChooseVehicleColour, written by 0x3F3398
	int8 m_nScriptColourSet; // 0x381 ok, -1 there, probably the number of the alternate pair
	CPed *pDriver;   // 0x384 ok
	CPed *pPassengers[8];  // 0x388 ok

	static bool bDisableRemoteDetonation, bDisableRemoteDetonationOnContact;

	static void *operator new(size_t size);
	static void operator delete(void *p);
	CVehicle(uint8 CreatedBy);
	~CVehicle();
	void SetModelIndex(uint32 id);
	void PreRender();
	bool SetupLighting();
	void RemoveLighting(bool reset);
	void FlagToDestroyWhenNextProcessed() {}
	// vtable 0x70, new (0x3EFD28; the name CPed::PedAnimAlignCB of the table is wrong); the three names ours
	virtual void PedStartOpeningDoor(CPed *ped, eDoors door);
	virtual void PedStartGettingIn(CPed *ped);    // 0x74, new (0x3F04C8)
	virtual void PedStartGettingInAfterPullOut(CPed *ped);   // 0x78, new (0x3F07F8)
	virtual void ProcessControlInputs(uint8 pad) {}    // 0x7C
	virtual void GetComponentWorldPosition(int32 component, CVector &pos) {} // 0x80
	// 0x84; SetComponentRotation, after it in LCS, is gone
	virtual bool IsComponentPresent(int32 component) { return false; }
	virtual void OpenDoor(int32 component, eDoors door, float ratio) {} // 0x88
	virtual void ProcessOpenDoor(uint32 door, uint32 anim, float time) {} // 0x8C
	virtual bool IsDoorReady(eDoors door) { return false; }   // 0x90
	virtual bool IsDoorFullyOpen(eDoors door) { return false; }  // 0x94
	virtual bool IsDoorClosed(eDoors door) { return false; }  // 0x98
	virtual bool IsDoorMissing(eDoors door) { return false; }  // 0x9C
	virtual bool IsOpenTopCar() { return false; }    // 0xA0
	virtual void RemoveRefsToVehicle(CEntity *ent) {}   // 0xA4
	virtual void BlowUpCar(CEntity *culprit, bool unk = false) {}   // 0xA8, the second parameter is new
	virtual bool SetUpWheelColModel(CColModel *colModel) { return false; } // 0xAC
	virtual void BurstTyre(uint8 tyre, bool applyForces) {}   // 0xB0
	virtual bool IsRoomForPedToLeaveCar(uint32 component, CVector *forcedDoorPos) { return false; } // 0xB4
	virtual bool IsClearToDriveAway();     // 0xB8
	virtual bool ProcessStatus(int32 *, bool) { return false; }   // 0xBC, new
	// 0xC0, new, name ours: m_bikeAnimType of a bike, 0x460 of a boat
	virtual AssocGroupId GetAnimGroupId() { return (AssocGroupId)0; }
	virtual float GetHeightAboveRoad();     // 0xC4
	virtual void PlayCarHorn() {}      // 0xC8
	virtual tBikeHandlingData *GetBikeHandling() { return nil; }  // 0xCC, new, name ours
	virtual bool CanPedJumpOutCar();     // 0xD0, virtual now (CBike: 0x346908)
	// 0xD4, virtual now (0x3F2338); the last four are not read, all callers pass the defaults; names ours
	virtual void VehicleDamage(float impulse, uint16 damagedPiece, CEntity *culprit = nil, CVector *from = nil,
		CVector *to = nil, eWeaponType weapon = WEAPONTYPE_RAMMEDBYCAR);

	// uint32 by the constant in ProcessWheel; the switches with negative numbers read m_modelIndex
	uint32 GetModelIndex() const { return m_modelIndex; }
	CAutoPilot *GetAutoPilot() { return &AutoPilot; }
	CPed *GetDriver() { return pDriver; } // read before a call on the other side of a comparison (CHeli 0x2E7600)
	// name ours; must stay in front of GetVehicleType: the original calls the copy of that at 0x47EED8 here (not yet
	// compiled when this body is)
	bool IsBikeType()
	{
		return GetVehicleType() == VEHICLE_TYPE_BIKE || GetVehicleType() == VEHICLE_TYPE_BICYCLE ||
			GetVehicleType() == VEHICLE_TYPE_QUAD || GetVehicleType() == VEHICLE_TYPE_JETSKI;
	}
	int8 GetLastHitNetPlayer() const { return m_nLastHitNetPlayer; }
	// name ours; two compares joined with || stay two compares through it (CRenderer::RenderBoats)
	int32 GetVehicleType() { return m_vehType; }
	int32 GetVehicleAppearance();
	// two comparisons with neighbouring values joined by || are not folded in the original, so they went through a
	// function
	int32 GetVehicleType() const { return m_vehType; }
	bool IsCar() { return m_vehType == VEHICLE_TYPE_CAR; }
	bool IsTaxi()
	{
		return GetModelIndex() == MI_TAXI || GetModelIndex() == MI_CABBIE || GetModelIndex() == MI_BORGNINE ||
			GetModelIndex() == MI_KAUFMAN;
	}
	bool IsBoat() { return m_vehType == VEHICLE_TYPE_BOAT; }
	bool IsTrain() { return m_vehType == VEHICLE_TYPE_TRAIN; }
	bool IsHeli() { return m_vehType == VEHICLE_TYPE_HELI; }
	bool IsPlane() { return m_vehType == VEHICLE_TYPE_PLANE; }
	//! MAYBE: a helper of ours, whether the original had one is not known
	bool TestModelFlag(uint32 flag)
	{
		if (pHandling->ModelFlags & flag)
			return true;
		return false;
	}
	bool HasNoDoors() { return pHandling->aModelFlags[1] & HANDLING_NO_DOORS >> 8; } // names ours
	bool HasNoSwingBoot() { return (pHandling->ModelFlags >> 7) & 1; }
	// name ours; the condition is not folded with the next one in the original
	uint32 IsAmphibious() { return pHandling->Flags & HANDLING_AMPHIBIOUS; }
	uint32 HasFloats() { return pHandling->Flags & HANDLING_UNK19; } // name ours
	bool TestHandlingFlag(uint32 flag) { return !!(pHandling->Flags & flag); } // name ours
	uint32 IsRealHeli() { return pHandling->ModelFlags & HANDLING_IS_HELI; }
	void SetTurnSpeed(float x, float y, float z) { m_vecTurnSpeed = CVector(x, y, z); }
	void SetHandbrake(bool on); // 0x3F3718, name ours
	uint32 IsRealPlane() { return pHandling->ModelFlags & HANDLING_IS_PLANE; }
	bool IsBike() { return m_vehType == VEHICLE_TYPE_BIKE; }
	// 0x3EA6C8
	void FlyingControl(eFlightModel flightModel, float yawInput = -9999.99f, float pitchInput = -9999.99f,
		float rollInput = -9999.99f, float throttleInput = -9999.99f);
	float GetHeightAboveCeiling(float height, eFlightModel flightModel); // 0x3EA618, name as in San Andreas
	bool DoBladeCollision(CVector pos, CMatrix &matrix, int16 rotorType, float radius, float damageMult);
	bool BladeColSectorList(CPtrList &list, CColModel &rotorColModel, CMatrix &matrix, const CVector &center,
		const CVector &axis, const CVector &turnSpeed, int16 rotorType, float radius, float damageMult);
	void ProcessWheel(CVector &wheelFwd, CVector &wheelRight, CVector &wheelContactSpeed, CVector &wheelContactPoint,
		int32 wheelsOnGround, float thrust, float brake, float adhesion, int8 wheelId, float *wheelSpeed,
		tWheelState *wheelState, uint16 wheelStatus);
	void ProcessBikeWheel(CVector &wheelFwd, CVector &wheelRight, CVector &wheelContactSpeed,
		CVector &wheelContactPoint, int32 wheelsOnGround, float thrust, float brake, float adhesion,
		float destabTraction, int8 wheelId, float *wheelSpeed, tWheelState *wheelState, eBikeWheelSpecial special,
		uint16 wheelStatus);
	void ExtinguishCarFire();
	void SetCanBeDamaged(bool value) { bCanBeDamaged = value; } // name ours
	void ProcessDelayedExplosion();
	static float ProcessWheelRotation(tWheelState state, const CVector &fwd, const CVector &speed, float radius);
	int32 FindTyreNearestPoint(float x, float y);
	bool IsLawEnforcementVehicle();
	void ChangeLawEnforcerState(uint8 enable);
	bool UsesSiren();
	bool PedsShouldScreamOnDisembarking();
	bool IsVehicleNormal();
	// 0x3E6660, name ours: FlagToDestroyWhenNextProcessed for the driver and the passengers
	void FlagOccupantsToDestroy();
	// 0x3EFD00, name ours: handling flag 14 of ModelFlags without flag 9; the doors then use animation 78 and its
	// neighbours
	bool UsesGetInAnim78();
	// 0x3F1FA8, name ours
	static void SetAxleRotation(RslNode *node, CVector wheelPos, bool turned, float leftHeight, float rightHeight);
	void SetComponentVisibility(RslNode *node, uint32 flags); // 0x3F2340, in CAutomobile in LCS
	void RenderWakes(); // 0x3F2990, name ours
	void ProcessWheelOverPeds(const CVector &wheelPos); // 0x3F34F0, name ours
	// 0x3F3300, name ours: bikes, boats and the like; a line can hit the people in it (CWorld::bIncludeBikers)
	bool HasOpenSeats();
	bool TestAndClearControlSkipped(); // 0x3E6BE8, name ours
	bool CanBeHurtBy(CEntity *damagedBy, eWeaponType weaponType, int8 *result); // 0x3E7FC0, name ours
	float GetHeightAboveGroundOrWater(); // 0x3F3410, name ours
	bool CarHasRoof();
	// 0x3F29D8, name ours: part of CBoat::ProcessControl in LCS
	void AddBowSplashes(const RslRGBA &jetColor, const RslRGBA &splashColor, float deltaVolume);
	bool GetIsInWater() { return bIsInWater; } // name ours
	void SetEngineOn(bool on) { bEngineOn = on; } // name ours
	AnimationId GetWalkBackAnim(); // 0x3468D8, name ours
	AnimationId GetReadyAnim(); // 0x3468F0, name ours: sitting still on a bike, a quad or a jet ski
	// 0x33E238, name ours: from CPed::DriveVehicle of LCS, for bicycles and quads; the last argument is not used
	static void ProcessRiderAnims(
		CPed *rider, CVehicle *vehicle, class CRideAnimData *rideAnim, tBikeHandlingData *handling, int32 unk);
	AnimationId GetJumpOnAnim(bool left); // 0x346898, name ours: bikes, quads and jet skis
	void SetRemoveAnimFlags(CPed *ped);
	void GetCorrectedWorldDoorPosition(CVector &pos, CVector p1, CVector p2); // 0x3F1B80, of CBike in LCS
	// 0x3F0A58, of CBike in LCS; now also for the riders of quads and jet skis
	CPed *KnockOffRider(eWeaponType weapon, uint8 direction, CPed *ped, bool bGetBackOn);
	bool IsUpsideDown();
	bool IsOnItsSide();
	bool CanBeDeleted();
	bool CanPedOpenLocks(const CPed *ped);
	bool CanDoorsBeDamaged();
	bool CanPedEnterCar();
	bool CanPedExitCar(bool jumpExit);
	bool CanPedJumpOffBike();
	CPed *SetUpDriver();
	CPed *SetupPassenger(int32 n);
	void SetDriver(CPed *driver);
	bool AddPassenger(CPed *passenger);
	bool AddPassenger(CPed *passenger, uint8 n);
	void RemovePassenger(CPed *passenger);
	void RemoveDriver();
	bool IsDriver(CPed *ped);
	bool IsDriver(int32 model);
	bool IsPassenger(CPed *ped);
	bool IsPassenger(int32 model); // 0x32A160, not in the tables
	bool AreThereAnyPassengers();
	void ProcessCarAlarm();
	bool IsSphereTouchingVehicle(float sx, float sy, float sz, float radius);
	bool ShufflePassengersToMakeSpace();
	// Accessors, no longer inline; names ours
	int8 ChooseColours();   // 0x3F3398
	void ChooseRadioStation();  // 0x3F3790
	// name ours (CPed::SetRadioStation reads the value signed)
	void SetRadioStation(int8 station) { m_nRadioStation = station; }
	void SetDriverPointer(CPed *driver); // 0x3F3918, with the references
	CPed *GetPassenger(int32 n);  // 0x3F3968
	void SetPassenger(int32 n, CPed *passenger); // 0x3F3978, with the references
	int32 GetNumPassengers();  // 0x3F39F0
	void MakeNonDraggedPedsLeaveVehicle(CPed *ped1, CPed *ped2, CPlayerPed *&player, CCopPed *&cop);
	void InflictDamage(CEntity *damagedBy, eWeaponType weaponType, float damage, CVector pos);
	void OccupantsReactToDamage(CEntity *damagedBy);
	void DoFixedMachineGuns();
	void FireProjectileFromVehicle();  // 0x2CFDF8, name ours
	// these two: int8, CCarGenerator::DoInternalProcessing reads them with lb; names ours
	void SetColourVariation(int8 n) { m_nColourVariation = n; }
	void SetAlternateColour(int8 n) { m_nScriptColourSet = n; }
	CPlayerPed *GetPlayerInVehicle(); // 0x2CEB30, driver or passenger, name ours
	void FireFixedMachineGuns();
	void ActivateBomb();
	void KillPedsInVehicle(CEntity *culprit);
	// 0x3F2380, name ours; axis 0 x, 1 y, 2 z, as in CDoor
	static void SetNodeRotation(RslNode *node, int32 axis, bool set, float angle);
	void SetComponentElementAlpha(RslElement *element, int32 alpha);
	void UpdateElementGroupAlpha();
	static void HeliDustGenerate(CEntity *heli, float radius, float ground, int32 rnd);
	CVehicleModelInfo *GetModelInfo() { return (CVehicleModelInfo *)CModelInfo::GetModelInfo(m_modelIndex); }
	bool IsAlarmOn() { return m_nAlarmState != 0 && m_nAlarmState != 0xFFFF && GetStatus() != STATUS_WRECKED; }
	CEntity *GetEntityOnRope(); // 0x3F3348, names ours: what hangs at the end of the vehicle's rope
	class CObject *GetRopeHook(); // 0x3F3370
	bool IsDoorReadyOrFullyOpen(eDoors door) { return IsDoorReady(door) || IsDoorFullyOpen(door); } // name ours
	inline bool IsSeaplane(); // name ours
	inline CVehicleModelInfo *GetVehicleModelInfo(); // 0x47EEE8
}; // size 0x3B0

class CObject;
class CAutomobile : public CVehicle {
public:
	CDamageManager Damage;  // 0x3B0 ok
	CDoor Doors[6];   // 0x3D0 ok
	RslNode *m_aCarNodes[NUM_VEHICLE_NODES]; // 0x4F0 ok
	CColPoint m_aWheelColPoints[4]; // 0x570 ok
	float m_aSuspensionSpringRatio[4]; // 0x670 ok
	float m_aSuspensionSpringRatioPrev[4]; // 0x680 ok
	float m_aWheelTimer[4];  // 0x690 ok, set to 4.0 when the wheel is touching ground, then decremented
	float m_auto_unused1;  // 0x6A0 ok
	float unk_6A4, unk_6A8;  // 0x6A4 ok
	int32 m_aWheelSkidmarkType[4]; // 0x6AC ok
	bool m_aWheelSkidmarkBloody[4]; // 0x6BC ok
	bool m_aWheelSkidmarkUnk[4]; // 0x6CC ok
	float m_aWheelRotation[4]; // 0x6DC ok
	float m_aWheelPosition[4]; // 0x6EC ok
	float m_aWheelSpeed[4];  // 0x6FC ok
	uint8 m_auto_unused2;  // 0x70C ok
	uint8 m_bombType : 3;  // 0x70D, bits 40 to 42 of the 64-bit word at 0x708
	uint32 bTaxiLight : 1;  // 43 ok
	uint32 bHadDriver : 1;  // 44 ok
	uint32 bBigWheels : 1;  // 45 ok
	uint32 bNotDamagedUpsideDown : 1; // 46 ok
	uint32 bTankDetonateCars : 1; // 47 ok
	uint32 bStuckInSand : 1; // 48 ok
	uint32 bHeliDestroyed : 1; // 49 ok
	CEntity *m_pBombRigger;  // 0x710 ok
	uint16 m_doingBurnout;  // 0x714 ok
	uint16 m_hydraulicState; // 0x716 ok
	uint32 m_nBusDoorTimerEnd; // 0x718 ok
	uint32 m_nBusDoorTimerStart; // 0x71C ok
	float m_aSuspensionSpringLength[4]; // 0x720 ok
	float m_aSuspensionLineLength[4]; // 0x730 ok
	float m_fHeightAboveRoad; // 0x740 ok
	float m_fTraction;  // 0x744 ok
	float m_fTireTemperature; // 0x748 ok
	float m_fOrientation;  // 0x74C ok, for heli and plane go-to
	float m_fPlaneSteer;  // 0x750 ok, related to the above
	float m_fVelocityChangeForAudio; // 0x754 ok
	float m_randomValues[6]; // 0x758 ok
	float m_fFireBlowUpTimer; // 0x770 ok
	CPhysical *m_aGroundPhysical[4]; // 0x774 ok, physicals touching wheels
	CVector m_aGroundOffset[4]; // 0x790 ok, from ground object to colpoint
	CEntity *m_pSetOnFireEntity; // 0x7D0 ok
	float m_weaponDoorTimerLeft; // 0x7D4 ok
	float m_weaponDoorTimerRight; // 0x7D8 ok
	float m_fCarGunLR;  // 0x7DC ok
	float m_fCarGunUD;  // 0x7E0
	float m_fHeliOrientation; // 0x7E4 ok
	// 0x7E8 ok, new, name ours: pool index of the crate on the fork of the fork lift, or -1 (0x150078)
	int32 m_nForkObject;
	float m_fForkObjectHeight; // 0x7EC ok, new, name ours: over the fork
	uint8 m_bForkMoving;  // 0x7F0, ok, new: the fork is moving (for its sound)
	float m_fPropellerRotation; // 0x7F4 ok
	uint8 unk_7F8[4];
	uint8 m_nWheelsOnGround; // 0x7FC ok
	uint8 m_nDriveWheelsOnGround; // 0x7FD ok
	uint8 m_nDriveWheelsOnGroundPrev; // 0x7FE ok
	float m_fGasPedalAudio;  // 0x800 ok
	tWheelState m_aWheelState[4]; // 0x804 ok

	static uint8 m_sAllTaxiLights;

	CAutomobile(int32 id, uint8 CreatedBy, bool setupSuspension = true); // the third parameter is new, name ours
	virtual ~CAutomobile(); // 0x1344D0, not inline
	virtual void SetModelIndex(uint32 id);
	virtual void ProcessControl();
	virtual void Teleport(CVector pos);
	virtual void PreRender();
	virtual void Render();
	virtual int32 ProcessEntityCollision(CEntity *ent, CColPoint *colpoints);
	virtual void ProcessControlInputs(uint8 pad);
	virtual void GetComponentWorldPosition(int32 component, CVector &pos);
	virtual bool IsComponentPresent(int32 component);
	virtual void OpenDoor(int32 component, eDoors door, float openRatio);
	virtual void ProcessOpenDoor(uint32 door, uint32 anim, float time);
	virtual bool IsDoorReady(eDoors door);
	virtual bool IsDoorFullyOpen(eDoors door);
	virtual bool IsDoorClosed(eDoors door);
	virtual bool IsDoorMissing(eDoors door);
	virtual bool IsOpenTopCar();
	virtual void RemoveRefsToVehicle(CEntity *ent);
	virtual void BlowUpCar(CEntity *culprit, bool unk = false);
	virtual bool SetUpWheelColModel(CColModel *colModel);
	virtual void BurstTyre(uint8 wheel, bool applyForces);
	virtual bool IsRoomForPedToLeaveCar(uint32 component, CVector *doorOffset);
	virtual float GetHeightAboveRoad() { return m_fHeightAboveRoad; }
	virtual void PlayCarHorn();
	virtual void OnCollisionLoaded();  // vtable 0x5C, name ours, 0x1544E8
	virtual void VehicleDamage(float impulse, uint16 damagedPiece, CEntity *culprit = nil, CVector *from = nil,
		CVector *to = nil, eWeaponType weapon = WEAPONTYPE_RAMMEDBYCAR);
	virtual void SpawnFlyingComponentAndHide(int32 component); // vtable 0xD8, new, name ours (0x14D010)
	virtual void ProcessFlight() {}   // vtable 0xDC, new

	void FireTruckControl();
	void DamageOccupantsInWater(); // 0x139ED8, new, name ours
	void ProcessAmphibious(); // 0x153F30, new, name ours
	void SetDoorSwinging(int32 door); // 0x154468, new, name ours
	bool IsHeliWithFloats() { return m_vehType == VEHICLE_TYPE_HELI && pHandling->Flags & HANDLING_UNK19; } // name ours
	void TankControl();
	void HydraulicControl();
	void ForkliftControl(); // 0x150078, name ours: MI_FORKLIFT
	void ProcessBuoyancy();
	void DoDriveByShootings();
	void DoHoverSuspensionRatios();
	void ProcessCarWheelPair(int32 leftWheel, int32 rightWheel, float steerAngle, CVector *contactSpeeds,
		CVector *contactPoints, float traction, float acceleration, float brake, bool bFront);
	int32 RcbanditCheckHitWheels();
	int32 RcbanditCheck1CarWheels(CPtrList &list);
	void PlaceOnRoadProperly();
	void dmgDrawCarCollidingParticles(const CVector &pos, float amount);
	void AddDamagedVehicleParticles();
	int32 AddWheelDirtAndWater(CColPoint &colpoint, uint32 belowEffectSpeed);
	void PlayHornIfNecessary();
	void ResetSuspension();
	void SetupSuspensionLines();
	void ScanForCrimes();
	void BlowUpCarsInPath();
	bool HasCarStoppedBecauseOfLight();
	void SetBusDoorTimer(uint32 timer, uint8 type);
	void ProcessAutoBusDoors();
	void ProcessSwingingDoor(int32 component, eDoors door);
	void SetupDamageAfterLoad();
	CObject *SpawnFlyingComponent(int32 component, uint32 type);
	CObject *RemoveBonnetInPedCollision();
	void SetPanelDamage(int32 component, ePanels panel, bool noFlyingComponents = false);
	void SetBumperDamage(int32 component, ePanels panel, bool noFlyingComponents = false);
	void SetDoorDamage(int32 component, eDoors door, bool noFlyingComponents = false);
	void TellHeliToGoToCoors(float x, float y, float z, uint8 speed);
	void TellPlaneToGoToCoors(float x, float y, float z, uint8 speed);
	void SetHeliOrientation(float orient);
	void ClearHeliOrientation();
	void Fix();
	void SetupModelNodes();
	void SetTaxiLight(bool light);
	static void SetAllTaxiLights(bool set);
	void ShowAllComps();
	void ReduceHornCounter();
	void PopBoot();
	void PopBootUsingPhysics();
	void CloseAllDoors();
	CPed *KnockPedOutCar(eWeaponType weapon, uint16 door, CPed *ped);
	void CloseBoot(); // 0x152398, new, called after Fix in a respray garage
	void CloseBonnet(); // 0x152650, new
	void CloseDoors(); // 0x152908, new
}; // size 0x820
// table 0x489A00
enum eBikeNodes {
	BIKE_CHASSIS = 1,
	BIKE_FORKS_FRONT,
	BIKE_FORKS_REAR,
	BIKE_WHEEL_FRONT,
	BIKE_WHEEL_REAR,
	BIKE_MUDGUARD,
	BIKE_HANDLEBARS,
	NUM_BIKE_NODES
};
// table 0x489AE8, 1 to 5 as in a bike
enum eBicycleNodes {
	BICYCLE_HANDLEBARS = 6,
	BICYCLE_CRANK,
	BICYCLE_PEDAL_RIGHT,
	BICYCLE_PEDAL_LEFT,
	NUM_BICYCLE_NODES
};
#include "skidmarks.h"
enum { BIKESUSP_F1, BIKESUSP_F2, BIKESUSP_R1, BIKESUSP_R2 };
// What the animations of a driver on a saddle need. Members of CBike in LCS; in VCS also in some boats and in the
// quads. Name ours
class CRideAnimData {
public: // size 0x1C ok
	AssocGroupId m_animGroup; // 0x00 ok
	float m_fWheelAngle; // 0x04 ok
	float m_fLeanLRAngle; // 0x08 ok
	float m_fLeanLRAngle2; // 0x0C ok
	float m_fLeanInput; // 0x10 ok
	float m_fPedLeanAmountLR; // 0x14 ok
	float m_fPedLeanAmountUD; // 0x18 ok
	CRideAnimData(); // 0x3E5FA8
	~CRideAnimData(); // 0x3E5FD0
};
class CBike : public CVehicle {
public: // size 0x6C0
	bool bLeanMatrixClean; // 0x3B0 ok
	int32 unk_3B4[3]; // never used, perhaps only alignment
	CMatrix m_leanMatrix; // 0x3C0 ok
	CVector m_vecAvgSurfaceNormal; // 0x410 ok
	CVector m_vecAvgSurfaceRight; // 0x420 ok
	tBikeHandlingData *pBikeHandling; // 0x430 ok
	uint8 m_wheelStatus[2]; // 0x434 ok
	CColPoint m_aWheelColPoints[4]; // 0x440 ok
	float m_aSuspensionSpringRatio[4]; // 0x540 ok
	float m_aSuspensionSpringRatioPrev[4]; // 0x550 ok
	float m_aWheelTimer[4]; // 0x560 ok
	float m_bike_unused1; // 0x570 ok
	int32 m_aWheelSkidmarkType[2]; // 0x574 ok
	bool m_aWheelSkidmarkBloody[2]; // 0x57C ok
	bool m_aWheelSkidmarkUnk[2]; // 0x584 ok (constructor clears two words)
	uint32 bIsBeingPickedUp : 1; // 0x58C, bit 32 of the 64-bit word at 0x588 ok
	uint32 bIsStanding : 1; // 33 ok
	uint32 bExtraSpeed : 1; // 34 ok, leaning forward
	uint32 bIsOnFire : 1; // 35 ok
	uint32 bWheelieCam : 1; // 36 ok
	float m_aWheelRotation[2]; // 0x590 ok
	float m_aWheelSpeed[2]; // 0x598 ok
	float m_aWheelPosition[2]; // 0x5A0 ok
	float m_aWheelBasePosition[2]; // 0x5A8 ok
	float m_aSuspensionSpringLength[4]; // 0x5B0 ok
	float m_aSuspensionLineLength[4]; // 0x5C0 ok
	float m_fHeightAboveRoad; // 0x5D0 ok
	float m_fTraction; // 0x5D4 ok
	float m_fRearForkLength; // 0x5D8 ok
	float m_fFrontForkY; // 0x5DC ok
	float m_fFrontForkZ; // 0x5E0 ok
	float m_fFrontForkSlope; // 0x5E4 ok
	uint8 unk_5E8[2];
	uint8 m_bike_unused2; // 0x5EA ok
	uint8 unk_5EB[3];
	uint8 m_bombType : 3; // 0x5EE, bits 48 to 50 of the 64-bit word at 0x5E8 (constructor)
	uint32 bHadDriver : 1; // ok
	CEntity *m_pBombRigger; // 0x5F0 ok
	uint16 m_doingBurnout; // 0x5F4 ok
	float m_fTireTemperature; // 0x5F8 ok
	float m_fBrakeDestabilization; // 0x5FC ok
	float m_fVelocityChangeForAudio; // 0x600 ok
	float m_fFireBlowUpTimer; // 0x604 ok
	CPhysical *m_aGroundPhysical[4]; // 0x608 ok
	CVector m_aGroundOffset[4]; // 0x620 ok
	CEntity *m_pSetOnFireEntity; // 0x660 ok
	int32 m_bWaterFallSoundPlayed; // 0x664, ok
	uint8 m_nWheelsOnGround; // 0x668 ok
	uint8 m_nDriveWheelsOnGround; // 0x669 ok
	uint8 m_nDriveWheelsOnGroundPrev; // 0x66A ok
	float m_fGasPedalAudio; // 0x66C ok
	tWheelState m_aWheelState[2]; // 0x670 ok
	CRideAnimData m_rideAnim; // 0x678 ok
	RslNode *m_aBikeNodes[10]; // 0x694 ok; a bicycle uses 10

	CBike(int32 id, uint8 CreatedBy);
	virtual ~CBike();
	virtual void SetModelIndex(uint32 id);
	virtual void ProcessControl();
	virtual void Teleport(CVector pos);
	virtual void PreRender();
	virtual void Render();
	virtual int32 ProcessEntityCollision(CEntity *ent, CColPoint *colpoints);
	virtual void ProcessControlInputs(uint8 pad);
	virtual void GetComponentWorldPosition(int32 component, CVector &pos);
	virtual bool IsComponentPresent(int32 component);
	virtual bool IsDoorReady(eDoors door) { return true; }
	virtual bool IsDoorFullyOpen(eDoors door) { return false; }
	virtual bool IsDoorClosed(eDoors door) { return false; }
	virtual bool IsDoorMissing(eDoors door) { return true; }
	virtual void RemoveRefsToVehicle(CEntity *ent);
	virtual void BlowUpCar(CEntity *culprit, bool unk = false);
	virtual bool SetUpWheelColModel(CColModel *colModel);
	virtual void BurstTyre(uint8 wheel, bool applyForces);
	virtual bool IsRoomForPedToLeaveCar(uint32 component, CVector *doorOffset);
	virtual float GetHeightAboveRoad() { return m_fHeightAboveRoad; }
	virtual void PlayCarHorn();
	virtual void PedStartOpeningDoor(CPed *ped, eDoors door); // 0x345E08
	virtual void PedStartGettingIn(CPed *ped); // 0x346680
	virtual void PedStartGettingInAfterPullOut(CPed *ped); // 0x346780
	virtual AssocGroupId GetAnimGroupId() { return m_rideAnim.m_animGroup; }
	virtual tBikeHandlingData *GetBikeHandling() { return pBikeHandling; }
	virtual bool CanPedJumpOutCar(); // 0x346908
	virtual void VehicleDamage(float impulse, uint16 damagedPiece, CEntity *culprit = nil, CVector *from = nil,
		CVector *to = nil, eWeaponType weapon = WEAPONTYPE_RAMMEDBYCAR);
	// vtable 0xD8, new (0x336180), parameters not proved
	virtual void SetComponentRotation(int32 component, CVector rotation);
	virtual CRideAnimData *GetRideAnimData() { return &m_rideAnim; } // vtable 0xDC, new, name ours

	void ProcessBuoyancy();
	void DoDriveByShootings();
	void AddDamagedVehicleParticles();
	int32 AddWheelDirtAndWater(CColPoint &colpoint, uint32 belowEffectSpeed);
	void PlayHornIfNecessary();
	void ResetSuspension();
	void SetupSuspensionLines();
	void CalculateLeanMatrix();
	CMatrix &GetLeanMatrix() { return m_leanMatrix; }
	void Fix();
	void SetupModelNodes();
	void ReduceHornCounter();
	void unk_345078(int32 *flags); // 0x345078, empty, called by CBicycle
};
// table 0x4893E8
enum eBoatNodes {
	BOAT_NONE,
	BOAT_MOVING,
	BOAT_WINDSCREEN,
	BOAT_RUDDER,
	BOAT_FLAP_LEFT,
	BOAT_FLAP_RIGHT,
	BOAT_REARFLAP_LEFT,
	BOAT_REARFLAP_RIGHT,
	BOAT_WATEROUT,
	BOAT_STATIC_ROTOR,
	BOAT_MOVING_ROTOR,
	NUM_BOAT_NODES
};
class CBoat : public CVehicle {
public: // size 0x4A0 or more: 0x490 is the last member seen
	float m_fMovingRotation; // 0x3B0 ok
	float m_fMovingSpeed; // 0x3B4 ok
	int32 m_boat_unused1;
	RslNode *m_aBoatNodes[NUM_BOAT_NODES]; // 0x3BC ok
	CDoor m_boom; // 0x3F0 ok
	struct tJetskiHandlingData *pJetskiHandling; // 0x420 ok, from the model info (0x48), new, name ours
	uint32 bBoatInWater : 1; // 0x424, bit 32 of the 64-bit word at 0x420 ok
	uint32 bPropellerInWater : 1; // 33 ok
	uint32 m_bIsAnchored : 1; // 34 ok
	int8 m_boat_unused3; // 0x425
	float m_fJumpForce; // 0x428, name ours: a jet ski that takes off from a wave (ProcessControl)
	float m_fOrientation; // 0x42C ok
	uint32 m_nPoliceShoutTimer; // 0x430 ok
	int32 unk_434; // 0 in the constructor, the vector m_vecBuoyancePoint of LCS is gone
	float m_fDamage; // 0x438 ok, how long the boat burns (VehicleDamage)
	CEntity *m_pSetOnFireEntity; // 0x43C ok
	float m_skimmerThingTimer; // 0x440 ok
	int32 m_nEngineSoundFreq; // 0x444
	uint8 m_nEngineSoundVolume; // 0x448
	// 0x44C, new, name ours: a boat far from the player is drawn deeper in the water (cBuoyancy::ProcessBuoyancyBoat)
	float m_fSinkDepth;
	float m_fLeanUDInput, m_fLeanLRInput, m_fRiderLeanLR, m_fRiderLeanUD; // 0x450, (ProcessControl)
	CRideAnimData m_rideAnim; // 0x460 ok, for the boats that are ridden like a bike
	float m_fAccelerate; // 0x47C ok
	float m_fBrake; // 0x480 ok
	float m_fSteeringLeftRight; // 0x484 ok
	uint8 m_nPadID; // 0x488
	float m_fVolumeUnderWater; // 0x48C ok
	float m_fPrevVolumeUnderWater; // 0x490 ok

	static float MAX_WAKE_LENGTH, MIN_WAKE_INTERVAL, WAKE_LIFETIME;
	static CVehicle *apNodeWakeGeneratingBoats[4]; // boats and amphibious cars

	virtual void PedStartOpeningDoor(CPed *ped, eDoors door); // 0x1A4548
	virtual bool IsRoomForPedToLeaveCar(uint32 component, CVector *doorOffset); // 0x1A5068
	virtual bool IsDoorReady(eDoors door) { return true; }
	virtual bool IsDoorFullyOpen(eDoors door) { return false; }
	virtual bool IsDoorClosed(eDoors door) { return false; }
	virtual bool IsDoorMissing(eDoors door) { return true; }
	virtual AssocGroupId GetAnimGroupId() { return m_rideAnim.m_animGroup; }
	// 0x1A5648
	virtual void VehicleDamage(float impulse, uint16 damagedPiece, CEntity *culprit = nil, CVector *from = nil,
		CVector *to = nil, eWeaponType weapon = WEAPONTYPE_RAMMEDBYCAR);
	CBoat(int32 id, uint8 CreatedBy);
	virtual ~CBoat() {}
	virtual void SetModelIndex(uint32 id);
	virtual void ProcessControl();
	virtual void Teleport(CVector pos);
	virtual void PreRender();
	virtual void Render();
	virtual void ProcessControlInputs(uint8 pad);
	virtual void GetComponentWorldPosition(int32 component, CVector &pos);
	virtual bool IsComponentPresent(int32 component);
	virtual void BlowUpCar(CEntity *culprit, bool unk = false);
	void RenderWaterOutPolys();
	void ApplyWaterResistance();
	void SetupModelNodes();
	void DoDriveByShootings();
	static void FillBoatList();
	// for the riders of a jet ski, new, names ours
	void ProcessRiderLean(bool applyForce); // 0x1A3150
	void KnockOffRiders(); // 0x1A4B20
	void KnockOffRidersByDamage(); // 0x1A4C50
};
CVehicle *FindPlayerVehicle();
const CVector &FindPlayerCentreOfWorld(int32 player);
CVector &FindPlayerSpeed();
float FindPlayerHeading();
bool IsVehiclePointerValid(CVehicle *vehicle);
bool IsVehiclePointerValid_NotInWorld(CVehicle *vehicle);
void DestroyVehicleAndDriverAndPassengers(CVehicle *vehicle);
inline uint8
GetCarDoorFlag(int32 carnode) // ok
{
	switch (carnode) {
	case CAR_DOOR_LF: return CAR_DOOR_FLAG_LF;
	case CAR_DOOR_LR: return CAR_DOOR_FLAG_LR;
	case CAR_DOOR_RF: return CAR_DOOR_FLAG_RF;
	case CAR_DOOR_RR: return CAR_DOOR_FLAG_RR;
	default: return CAR_DOOR_FLAG_UNKNOWN;
	}
}

// in front of GetVehicleModelInfo, as in the original (calls its copy)
inline bool
CVehicle::IsSeaplane()
{
	if (GetVehicleModelInfo()->m_flags & 0x40)
		return true;
	return false;
}
inline CVehicleModelInfo *
CVehicle::GetVehicleModelInfo()
{
	return (CVehicleModelInfo *)CModelInfo::GetModelInfo(GetModelIndex());
}

// Door of a vehicle, the ped behind it and the flag for m_nGettingInFlags / m_nGettingOutFlags; new in VCS, names ours.
// Constructor in PedAI.cpp
class CVehicleDoorInfo {
public: // size 0x10
	eDoors m_door; // 0x00
	CPed *m_occupant; // 0x04
	uint32 m_flag; // 0x08
	CVehicle *m_vehicle; // 0x0C
	CVehicleDoorInfo(CVehicle *vehicle, uint32 component); // 0x2FCC80
	bool IsDoor(eDoors door) { return m_door == door; }
	bool IsLeft() { return m_door == DOOR_FRONT_LEFT || m_door == DOOR_REAR_LEFT; }
};
void SetRotationFromHeading(CMatrix &matrix, float heading); // 0x3F2918, Vehicle.cpp
// name ours: the matrix of a node, without that of end if it is met on the way up
inline void
GetRelativeMatrix(RslMatrix *mat, RslNode *node, RslNode *end)
{
	*mat = *RslNodeGetMatrix(node);
	node = RslNodeGetParent(node);
	while (node) {
		RslMatrixTransform(mat, RslNodeGetMatrix(node), rslCOMBINEPOSTCONCAT);
		node = RslNodeGetParent(node);
		if (node == end)
			node = nil;
	}
}

inline float
CVehicle::GetHeightAboveRoad()
{
	return -CModelInfo::ms_modelInfoPtrs[GetModelIndex()]->GetColModel()->boundingBox.min.z;
}
