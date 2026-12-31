// CGarage: one garage
#include "tostring.h"
#include "notext.h"
#include "formats.h"
#include "garages.h"
#include "camera.h"
#include "streaming.h"
#include "hud.h"
#include "stats.h"
#include "messages.h"
#include "particle.h"
#include "general.h"
#include "entityext.h"
#include "script.h"
#include "newvehicles.h"
#include "plane.h"
#include "netped.h"

#define ROTATED_DOOR_OPEN_SPEED 0.015f
#define ROTATED_DOOR_CLOSE_SPEED 0.02f
#define DEFAULT_DOOR_OPEN_SPEED 0.035f
#define DEFAULT_DOOR_CLOSE_SPEED 0.04f
#define CRUSHER_CRANE_SPEED 0.005f
#define HIDEOUT_DOOR_SPEED_COEFFICIENT 1.7f
#define DISTANCE_TO_CALL_OFF_CHASE 50.0f
#define DISTANCE_FOR_MRWHOOP_HACK 0.5f
#define DISTANCE_TO_ACTIVATE_GARAGE 8.0f
#define DISTANCE_TO_ACTIVATE_KEEPCAR_GARAGE 17.0f
#define DISTANCE_TO_CLOSE_MISSION_GARAGE 30.0f
#define DISTANCE_TO_CLOSE_COLLECTCARS_GARAGE 40.0f
#define DISTANCE_TO_CLOSE_HIDEOUT_GARAGE_ON_FOOT 3.2f
#define DISTANCE_TO_CLOSE_HIDEOUT_GARAGE_IN_CAR 15.0f
#define DISTANCE_TO_FORCE_CLOSE_HIDEOUT_GARAGE 70.0f
#define DISTANCE_TO_OPEN_HIDEOUT_GARAGE_ON_FOOT 2.8f
#define DISTANCE_TO_OPEN_HIDEOUT_GARAGE_IN_CAR 10.0f
#define DISTANCE_TO_SHOW_HIDEOUT_MESSAGE 5.0f
#define RESPRAY_PRICE 100
#define BOMB_PRICE 500
#define FREE_RESPRAY_HEALTH_RATIO 0.97f
#define NUM_PARTICLES_IN_RESPRAY 200
#define RESPRAY_CENTERING_COEFFICIENT 0.4f
#define KGS_OF_EXPLOSIVES_IN_BOMB 10
#define ENGINE_STATUS_ON_FIRE 225
#define AEHANDLE_NONE_GARAGE (-5)
#define GARAGE_CENTER_X ((m_fInfX + m_fSupX) / 2)
#define GARAGE_CENTER_Y ((m_fInfY + m_fSupY) / 2)
#define SQR(x) ((x) * (x))

extern int32 gaCarsToCollectInCraigsGarages[TOTAL_COLLECTCARS_GARAGES][TOTAL_COLLECTCARS_CARS]; // 0x48A688
extern int32 hGarages;

// Data that is declared elsewhere; values from the original executable (pc/data.py)
// negative: models that VCS does not have
int32 gaCarsToCollectInCraigsGarages[TOTAL_COLLECTCARS_GARAGES][TOTAL_COLLECTCARS_CARS] = {
	{ MI_HEARSE, MI_FAGGIO, MI_FREEWAY, MI_SPIDER, MI_MANANA, MI_SHELBY, MI_PONTIAC, MI_ESPRIT, MI_HOTROD, MI_PCJ600,
		MI_SENTINEL, MI_INFERNUS, MI_BANSHEE, MI_PATRIOT, MI_BFINJECT_VC, MI_LANDSTAL },
	{ MI_HEARSE, MI_FAGGIO, MI_FREEWAY, MI_SPIDER, MI_MANANA, MI_SHELBY, MI_PONTIAC, MI_ESPRIT, MI_HOTROD, MI_PCJ600,
		MI_SENTINEL, MI_INFERNUS, MI_BANSHEE, MI_PATRIOT, MI_BFINJECT_VC, MI_LANDSTAL },
	{ MI_HEARSE, MI_FAGGIO, MI_FREEWAY, MI_SPIDER, MI_MANANA, MI_SHELBY, MI_PONTIAC, MI_ESPRIT, MI_HOTROD, MI_PCJ600,
		MI_SENTINEL, MI_INFERNUS, MI_BANSHEE, MI_PATRIOT, MI_BFINJECT_VC, MI_LANDSTAL },
	{ MI_HEARSE, MI_FAGGIO, MI_FREEWAY, MI_SPIDER, MI_MANANA, MI_SHELBY, MI_PONTIAC, MI_ESPRIT, MI_HOTROD, MI_PCJ600,
		MI_SENTINEL, MI_INFERNUS, MI_BANSHEE, MI_PATRIOT, MI_BFINJECT_VC, MI_LANDSTAL },
}; // 0x48A688

static inline void
Clear(RslV4 &v)
{
	v.x = 0.0f;
	v.y = 0.0f;
	v.z = 0.0f;
}

CGarage::CGarage()
{
	m_pDoor1 = nil;
	m_pDoor2 = nil;
	m_pDelivered = nil;
	m_pCarrier = nil;
	m_fInfX = 0.0f;
	m_fSupX = 0.0f;
	m_fInfY = 0.0f;
	m_fSupY = 0.0f;
	m_fDoor1X = 0.0f;
	m_fDoor1Y = 0.0f;
	m_fDoor2X = 0.0f;
	m_fDoor2Y = 0.0f;
	m_vecCorner1.x = 0.0f;
	m_vecCorner1.y = 0.0f;
	m_vecCorner1.z = 0.0f;
	m_nMaxStoredCars = 4;
	m_eGarageType = 0;
	m_eGarageState = 0;
	m_bClosingWithoutTargetCar = false;
	m_bDeactivated = false;
	m_bResprayHappened = false;
	m_nTargetModelIndex = 0;
	m_bDoor1PoolIndex = 0;
	m_bDoor2PoolIndex = 0;
	m_bDoor1IsDummy = false;
	m_bDoor2IsDummy = false;
	m_bRecreateDoorOnNextRefresh = false;
	m_bRotatedDoor = false;
	m_bCameraFollowsPlayer = false;
	m_vDir1.x = 0.0f;
	m_vDir1.y = 0.0f;
	m_vDir2.x = 0.0f;
	m_vDir2.y = 0.0f;
	m_fSupZ = 0.0f;
	Clear(m_vecPos);
	m_fDir1Len = 0.0f;
	m_fDir2Len = 0.0f;
	m_nTimeCarEntered = 0;
	m_fDoorPos = 0.0f;
	m_fDoorHeight = 0.0f;
	m_fDoor1Z = 0.0f;
	m_fDoor2Z = 0.0f;
	m_nTimeToStartAction = 0;
	m_bCollectedCarsState = 0;
	m_pTarget = nil;
	m_bDoorsInitialised = false;
	m_bDeliveryDone = false;
	m_bLocked = false;
	m_nCarrierPlayer = 0;
	m_bStateChanging = false;
}

void
CGarage::Update()
{
	if (m_eGarageType != GARAGE_CRUSHER && m_eGarageState != GS_AFTERDROPOFF && m_eGarageState != GS_ABOUTTOCRUSH &&
		FindPlayerPed() && !m_bCameraFollowsPlayer) {
		if (IsEntityEntirelyInside3D(FindPlayerPed(), 0.25f)) {
			CGarages::bCamShouldBeOutside = true;
			TheCamera.pToGarageWeAreIn = this;
		}
		CVehicle *pVehicle = FindPlayerVehicle();
		if (pVehicle) {
			if (!IsEntityEntirelyOutside(pVehicle, 0.0f))
				TheCamera.pToGarageWeAreInForHackAvoidFirstPerson = this;
			if (pVehicle->GetModelIndex() == MI_MRWHOOP) {
				CVector pos = pVehicle->GetPosition();
				bool bInside = false;
				if (pos.x > m_fInfX - DISTANCE_FOR_MRWHOOP_HACK && pos.x < m_fSupX + DISTANCE_FOR_MRWHOOP_HACK &&
					pos.y > m_fInfY - DISTANCE_FOR_MRWHOOP_HACK && pos.y < m_fSupY + DISTANCE_FOR_MRWHOOP_HACK)
					bInside = true;
				if (bInside) {
					CGarages::bCamShouldBeOutside = true;
					TheCamera.pToGarageWeAreIn = this;
				}
			}
		}
	}
	if (m_bDeactivated && m_eGarageState == GS_FULLYCLOSED)
		return;
	if (m_bRotatedDoor) {
		if (m_eGarageState == GS_OPENING) {
			if (m_pDoor1) {
				if (FindPlayerPed()->m_pCurrentPhysSurface == m_pDoor1)
					m_pDoor1->SetUsesCollision(false);
			}
			if (m_pDoor2) {
				if (FindPlayerPed()->m_pCurrentPhysSurface == m_pDoor2)
					m_pDoor2->SetUsesCollision(false);
			}
		} else if (m_eGarageState == GS_OPENED) {
			if (m_pDoor1)
				m_pDoor1->SetUsesCollision(true);
			if (m_pDoor2)
				m_pDoor2->SetUsesCollision(true);
		}
	}
	switch (m_eGarageType) {
	case GARAGE_RESPRAY: UpdateRespray(); break;
	case GARAGE_BOMBSHOP1:
	case GARAGE_BOMBSHOP2:
	case GARAGE_BOMBSHOP3: UpdateBombShop(); break;
	case GARAGE_MISSION: UpdateMission(); break;
	case GARAGE_COLLECTCARS_1:
	case GARAGE_COLLECTCARS_2:
	case GARAGE_COLLECTCARS_3:
	case GARAGE_COLLECTCARS_4: UpdateCollectCars(); break;
	case GARAGE_FORCARTOCOMEOUTOF: UpdateForCarToComeOutOf(); break;
	case GARAGE_60SECONDS: Update60Seconds(); break;
	case GARAGE_CRUSHER: UpdateCrusher(); break;
	case GARAGE_MISSION_KEEPCAR:
	case GARAGE_MISSION_KEEPCAR_REMAINCLOSED: UpdateMissionKeepCar(); break;
	case GARAGE_FOR_SCRIPT_TO_OPEN: UpdateForScriptToOpen(); break;
	case GARAGE_FOR_SCRIPT_TO_OPEN_AND_CLOSE: UpdateForScriptToOpenAndClose(); break;
	case GARAGE_HIDEOUT_ONE:
	case GARAGE_HIDEOUT_TWO:
	case GARAGE_HIDEOUT_THREE:
	case GARAGE_HIDEOUT_FOUR:
	case GARAGE_HIDEOUT_FIVE:
	case GARAGE_HIDEOUT_SIX:
	case GARAGE_HIDEOUT_SEVEN:
	case GARAGE_HIDEOUT_EIGHT:
	case GARAGE_HIDEOUT_NINE:
	case GARAGE_HIDEOUT_TEN:
	case GARAGE_HIDEOUT_ELEVEN:
	case GARAGE_HIDEOUT_TWELVE: UpdateHideOut(); break;
	case GARAGE_KEEPS_OPENING_FOR_SPECIFIC_CAR: UpdateKeepsOpeningForSpecificCar(); break;
	case GARAGE_FOR_SCRIPT_TO_OPEN_FOR_CAR: UpdateForScriptToOpenForCar(); break;
	default: break;
	}
}

void
CGarage::UpdateRespray()
{
	switch (m_eGarageState) {
	case GS_OPENED:
		m_fDoorPos = m_fDoorHeight;
		if (IsStaticPlayerCarEntirelyInside()) {
			if (CGarages::IsCarSprayable((CAutomobile *)FindPlayerVehicle())) {
				if (CWorld::Players[CWorld::PlayerInFocus].m_nMoney >= RESPRAY_PRICE || CGarages::RespraysAreFree ||
					FindPlayerVehicle()->m_fHealth / FindPlayerVehicle()->m_fMaxHealth >= FREE_RESPRAY_HEALTH_RATIO &&
						FindPlayerPed()->m_Wanted.m_nWantedLevel == 0) {
					m_eGarageState = GS_CLOSING;
					CPad::GetPad(0)->SetDisablePlayerControls(PLAYERCONTROL_GARAGE);
					FindPlayerPed()->m_Wanted.m_bIgnoredByCops = true;
				} else {
					CGarages::TriggerMessage("GA_3", -1, 4000, -1);
					m_eGarageState = GS_OPENEDCONTAINSCAR;
					DMAudio.PlayFrontEndSound(SOUND_GARAGE_NO_MONEY, 1);
				}
			} else {
				CGarages::TriggerMessage("GA_1", -1, 4000, -1);
				m_eGarageState = GS_OPENEDCONTAINSCAR;
				DMAudio.PlayFrontEndSound(SOUND_GARAGE_BAD_VEHICLE, 1);
			}
		}
		if (FindPlayerVehicle()) {
			if (CalcDistToGarageRectangleSquared(FindPlayerVehicle()->GetPosition().x,
					FindPlayerVehicle()->GetPosition().y) < SQR(DISTANCE_TO_ACTIVATE_GARAGE))
				CWorld::CallOffChaseForArea(m_fInfX - DISTANCE_TO_CALL_OFF_CHASE, m_fInfY - DISTANCE_TO_CALL_OFF_CHASE,
					m_fSupX + DISTANCE_TO_CALL_OFF_CHASE, m_fSupY + DISTANCE_TO_CALL_OFF_CHASE);
		}
		break;
	case GS_CLOSING:
		if (FindPlayerVehicle())
			ThrowCarsNearDoorOutOfGarage(FindPlayerVehicle());
		m_fDoorPos = MaxF(
			m_fDoorPos - (m_bRotatedDoor ? ROTATED_DOOR_CLOSE_SPEED : DEFAULT_DOOR_CLOSE_SPEED) * CTimer::GetTimeStep(),
			0.0f);
		if (m_fDoorPos == 0.0f) {
			m_eGarageState = GS_FULLYCLOSED;
			m_nTimeToStartAction = CTimer::GetTimeInMilliseconds() + 2000;
			DMAudio.PlayOneShot(hGarages, SOUND_GARAGE_DOOR_CLOSED, 1.0f);
			CStats::CheckPointReachedSuccessfully();
		}
		UpdateDoorsHeight();
		if (FindPlayerVehicle()) {
			switch (FindPlayerVehicle()->m_vehType) {
			case VEHICLE_TYPE_CAR: ((CAutomobile *)FindPlayerVehicle())->m_fFireBlowUpTimer = 0.0f; break;
			case VEHICLE_TYPE_BIKE: ((CBike *)FindPlayerVehicle())->m_fFireBlowUpTimer = 0.0f; break;
			case VEHICLE_TYPE_QUAD: ((CQuad *)FindPlayerVehicle())->m_fFireBlowUpTimer = 0.0f; break;
			case VEHICLE_TYPE_BICYCLE: ((CBicycle *)FindPlayerVehicle())->m_fFireBlowUpTimer = 0.0f; break;
			}
			FindPlayerVehicle()->m_bGarageTurnedLightsOff = true;
		}
		CWorld::CallOffChaseForArea(m_fInfX - DISTANCE_TO_CALL_OFF_CHASE, m_fInfY - DISTANCE_TO_CALL_OFF_CHASE,
			m_fSupX + DISTANCE_TO_CALL_OFF_CHASE, m_fSupY + DISTANCE_TO_CALL_OFF_CHASE);
		break;
	case GS_FULLYCLOSED:
		m_fDoorPos = 0.0f;
		if (CTimer::GetTimeInMilliseconds() > m_nTimeToStartAction) {
			bool bTakeMoney, bChangedColour;
			m_eGarageState = GS_OPENING;
			bTakeMoney = false;
			DMAudio.PlayFrontEndSound(SOUND_GARAGE_OPENING, 1);
			if (FindPlayerPed()->m_Wanted.m_nWantedLevel != 0) {
				bTakeMoney = true;
				CStats::WantedStarsEvaded += FindPlayerPed()->m_Wanted.m_nWantedLevel;
				FindPlayerPed()->m_Wanted.m_nMinChaos = FindPlayerPed()->m_Wanted.m_nChaos;
				FindPlayerPed()->m_Wanted.m_nMinWantedLevel = FindPlayerPed()->m_Wanted.m_nWantedLevel;
				FindPlayerPed()->m_Wanted.m_nMinLevelSetTime = CTimer::GetTimeInMilliseconds();
				FindPlayerPed()->m_Wanted.m_nChaos = 0;
				FindPlayerPed()->m_Wanted.m_nWantedLevel = 0;
				FindPlayerPed()->m_Wanted.ResetPolicePursuit();
			}
			CPad::GetPad(0)->SetEnablePlayerControls(PLAYERCONTROL_GARAGE);
			FindPlayerPed()->m_Wanted.m_bIgnoredByCops = false;
			if (FindPlayerVehicle() &&
				(FindPlayerVehicle()->m_vehType == VEHICLE_TYPE_CAR ||
					FindPlayerVehicle()->m_vehType == VEHICLE_TYPE_BIKE ||
					FindPlayerVehicle()->m_vehType == VEHICLE_TYPE_BICYCLE ||
					FindPlayerVehicle()->m_vehType == VEHICLE_TYPE_QUAD)) {
				if (FindPlayerVehicle()->m_fHealth / FindPlayerVehicle()->m_fMaxHealth < FREE_RESPRAY_HEALTH_RATIO)
					bTakeMoney = true;
				FindPlayerVehicle()->m_fHealth = FindPlayerVehicle()->m_fMaxHealth;
				switch (FindPlayerVehicle()->m_vehType) {
				case VEHICLE_TYPE_CAR:
					((CAutomobile *)FindPlayerVehicle())->m_fFireBlowUpTimer = 0.0f;
					((CAutomobile *)FindPlayerVehicle())->Fix();
					((CAutomobile *)FindPlayerVehicle())->CloseDoors();
					((CAutomobile *)FindPlayerVehicle())->CloseBoot();
					((CAutomobile *)FindPlayerVehicle())->CloseBonnet();
					break;
				case VEHICLE_TYPE_BIKE:
					((CBike *)FindPlayerVehicle())->m_fFireBlowUpTimer = 0.0f;
					((CBike *)FindPlayerVehicle())->Fix();
					break;
				case VEHICLE_TYPE_QUAD:
					((CQuad *)FindPlayerVehicle())->m_fFireBlowUpTimer = 0.0f;
					((CQuad *)FindPlayerVehicle())->Fix();
					break;
				case VEHICLE_TYPE_BICYCLE:
					((CBicycle *)FindPlayerVehicle())->m_fFireBlowUpTimer = 0.0f;
					((CBike *)FindPlayerVehicle())->Fix();
					break;
				}
				FindPlayerVehicle()->m_nDoorLock = CARLOCK_UNLOCKED;
				++CStats::Sprayings;
				if (FindPlayerVehicle()->GetUp().z < 0.0f) {
					FindPlayerVehicle()->ux = -FindPlayerVehicle()->ux;
					FindPlayerVehicle()->uy = -FindPlayerVehicle()->uy;
					FindPlayerVehicle()->uz = -FindPlayerVehicle()->uz;
					FindPlayerVehicle()->rx = -FindPlayerVehicle()->rx;
					FindPlayerVehicle()->ry = -FindPlayerVehicle()->ry;
					FindPlayerVehicle()->rz = -FindPlayerVehicle()->rz;
				}
				bChangedColour = false;
				bool bCanChangeColour = true;
				if (FindPlayerVehicle()->m_vehType == VEHICLE_TYPE_CAR ||
					FindPlayerVehicle()->m_vehType == VEHICLE_TYPE_BIKE ||
					FindPlayerVehicle()->m_vehType == VEHICLE_TYPE_BICYCLE ||
					FindPlayerVehicle()->m_vehType == VEHICLE_TYPE_QUAD) {
					if (FindPlayerVehicle()->bFixedColour)
						bCanChangeColour = false;
				}
				if (bCanChangeColour) {
					uint16 attempt = 0;
					int8 oldVariation = FindPlayerVehicle()->m_nColourVariation;
					FindPlayerVehicle()->ChooseColours();
					while (attempt < 10) {
						if (FindPlayerVehicle()->m_nColourVariation != oldVariation)
							break;
						FindPlayerVehicle()->ChooseColours();
						attempt++;
					}
					bChangedColour = attempt < 10;
					CRGBA colour1 = FindPlayerVehicle()->m_currentColour1;
					CRGBA colour2 = FindPlayerVehicle()->m_currentColour2;
					if (bChangedColour) {
						// the paint is sprayed from the middle of the side that is nearest to the camera
						CVector aCorners[4];
						aCorners[0] = CVector(m_fInfX, m_fInfY, 0.0f);
						aCorners[1] = CVector(m_fInfX, m_fSupY, 0.0f);
						aCorners[2] = CVector(m_fSupX, m_fInfY, 0.0f);
						aCorners[3] = CVector(m_fSupX, m_fSupY, 0.0f);
						CVector aSides[4];
						aSides[0] = aCorners[0] + CVector((m_fSupX - m_fInfX) * 0.5f, 0.0f, 0.0f);
						aSides[1] = aCorners[0] + CVector(0.0f, (m_fSupY - m_fInfY) * 0.5f, 0.0f);
						aSides[2] = aCorners[0] + CVector((m_fSupX - m_fInfX) * 0.5f, m_fSupY - m_fInfY, 0.0f);
						aSides[3] = aCorners[0] + CVector(m_fSupX - m_fInfX, (m_fSupY - m_fInfY) * 0.5f, 0.0f);
						CVector centre((m_fInfX + m_fSupX) * 0.5f, (m_fInfY + m_fSupY) * 0.5f, 0.0f);
						CVector camPos = TheCamera.GetPosition();
						int nearestCorner = 0;
						int nearestSide = 0;
						for (int i = 1; i < 4; i++) {
							if ((aCorners[nearestCorner] - camPos).MagnitudeSqr() >
								(aCorners[i] - camPos).MagnitudeSqr())
								nearestCorner = i;
							if ((aSides[nearestSide] - camPos).MagnitudeSqr() > (aSides[i] - camPos).MagnitudeSqr())
								nearestSide = i;
						}
						CVector dir = aSides[nearestSide] - centre;
						dir.Normalise();
						CVector start = aSides[nearestSide] - dir * 0.5f;
						RslRGBA colour;
						colour.b = colour1.b;
						colour.r = colour1.r;
						colour.g = colour1.g;
						colour.a = 150;
						for (int16 i = 0; i < NUM_PARTICLES_IN_RESPRAY; i++) {
							CVector pos = start;
							pos += CrossProduct(dir, CVector(0.0f, 0.0f, 1.0f)) *
								CGeneral::GetRandomNumberInRange(
									-(aCorners[nearestCorner] - aSides[nearestSide]).Magnitude(),
									(aCorners[nearestCorner] - aSides[nearestSide]).Magnitude());
							pos += dir * CGeneral::GetRandomNumberInRange(0.4f, -6.0f);
							pos.z = m_vecCorner1.z + CGeneral::GetRandomNumberInRange(-0.4f, 0.0f);
							CParticle::AddParticle(
								PARTICLE_GARAGEPAINT_SPRAY, pos, dir * 0.04f, nil, 0.0f, colour, 0, 0, 0, 0);
						}
					}
				}
				CenterCarInGarage(FindPlayerVehicle());
			}
			if (bTakeMoney) {
				if (!CGarages::RespraysAreFree) {
					CWorld::Players[CWorld::PlayerInFocus].m_nMoney =
						Max(0, CWorld::Players[CWorld::PlayerInFocus].m_nMoney - RESPRAY_PRICE);
					CStats::AutoPaintingBudget += RESPRAY_PRICE;
					if (FindPlayerVehicle() && FindPlayerVehicle()->m_vehType == VEHICLE_TYPE_BICYCLE)
						CGarages::TriggerMessage("GA_2B", -1, 4000, -1);
					else
						CGarages::TriggerMessage("GA_2", -1, 4000, -1);
				} else if (FindPlayerVehicle() && FindPlayerVehicle()->m_vehType == VEHICLE_TYPE_BICYCLE)
					CGarages::TriggerMessage("GA_17B", -1, 4000, -1);
				else
					CGarages::TriggerMessage("GA_17", -1, 4000, -1);
			} else if (bChangedColour) {
				if (CGeneral::GetRandomNumber() & 1)
					CGarages::TriggerMessage("GA_15", -1, 4000, -1);
				else
					CGarages::TriggerMessage("GA_16", -1, 4000, -1);
			}
			m_bResprayHappened = true;
		}
		CWorld::CallOffChaseForArea(m_fInfX - DISTANCE_TO_CALL_OFF_CHASE, m_fInfY - DISTANCE_TO_CALL_OFF_CHASE,
			m_fSupX + DISTANCE_TO_CALL_OFF_CHASE, m_fSupY + DISTANCE_TO_CALL_OFF_CHASE);
		break;
	case GS_OPENING:
		m_fDoorPos = MinF(
			m_fDoorPos + (m_bRotatedDoor ? ROTATED_DOOR_OPEN_SPEED : DEFAULT_DOOR_OPEN_SPEED) * CTimer::GetTimeStep(),
			m_fDoorHeight);
		if (m_fDoorPos == m_fDoorHeight) {
			m_eGarageState = GS_OPENEDCONTAINSCAR;
			DMAudio.PlayOneShot(hGarages, SOUND_GARAGE_DOOR_OPENED, 1.0f);
		}
		UpdateDoorsHeight();
		break;
	case GS_OPENEDCONTAINSCAR:
		if (FindPlayerVehicle())
			FindPlayerVehicle()->m_bGarageTurnedLightsOff = false;
		if (IsPlayerOutsideGarage())
			m_eGarageState = GS_OPENED;
		break;
	default: break;
	}
}

void
CGarage::UpdateBombShop()
{
	if (m_bLocked) {
		UpdateDoorsHeight();
		return;
	}
	switch (m_eGarageState) {
	case GS_OPENED:
		UpdateDoorsHeight();
		if (IsStaticPlayerCarEntirelyInside()) {
			CVehicle *pVehicle = FindPlayerVehicle();
			if (!FindPlayerVehicle()->IsCar()) {
				CGarages::TriggerMessage("GA_22", -1, 4000, -1);
				m_eGarageState = GS_OPENEDCONTAINSCAR;
				DMAudio.PlayFrontEndSound(SOUND_GARAGE_BOMB_ALREADY_SET, 1);
			} else {
				if (pVehicle && !((CAutomobile *)FindPlayerVehicle())->m_bombType) {
					if (CGarages::BombsAreFree || CWorld::Players[CWorld::PlayerInFocus].m_nMoney >= BOMB_PRICE) {
						m_eGarageState = GS_CLOSING;
						CPad::GetPad(0)->SetDisablePlayerControls(PLAYERCONTROL_GARAGE);
						FindPlayerPed()->m_Wanted.m_bIgnoredByCops = true;
					} else {
						CGarages::TriggerMessage("GA_4", -1, 4000, -1);
						m_eGarageState = GS_OPENEDCONTAINSCAR;
						DMAudio.PlayFrontEndSound(SOUND_GARAGE_NO_MONEY, 1);
					}
				} else {
					CGarages::TriggerMessage("GA_5", -1, 4000, -1);
					m_eGarageState = GS_OPENEDCONTAINSCAR;
					DMAudio.PlayFrontEndSound(SOUND_GARAGE_BOMB_ALREADY_SET, 1);
				}
			}
		}
		break;
	case GS_CLOSING:
		if (FindPlayerVehicle())
			ThrowCarsNearDoorOutOfGarage(FindPlayerVehicle());
		m_fDoorPos = MaxF(
			m_fDoorPos - (m_bRotatedDoor ? ROTATED_DOOR_CLOSE_SPEED : DEFAULT_DOOR_CLOSE_SPEED) * CTimer::GetTimeStep(),
			0.0f);
		if (m_fDoorPos == 0.0f) {
			m_eGarageState = GS_FULLYCLOSED;
			m_nTimeToStartAction = CTimer::GetTimeInMilliseconds() + 2000;
			DMAudio.PlayOneShot(hGarages, SOUND_GARAGE_DOOR_CLOSED, 1.0f);
		}
		if (FindPlayerVehicle())
			FindPlayerVehicle()->m_bGarageTurnedLightsOff = true;
		UpdateDoorsHeight();
		if (m_eGarageType == GARAGE_BOMBSHOP3)
			CStreaming::RequestModel(MI_BOMB, STREAMFLAGS_DONT_REMOVE, "Garage Bomb");
		break;
	case GS_FULLYCLOSED:
		if (CTimer::GetTimeInMilliseconds() > m_nTimeToStartAction) {
			if (m_eGarageType == GARAGE_BOMBSHOP3 && !CStreaming::HasModelLoaded(MI_BOMB)) {
				CStreaming::RequestModel(MI_BOMB, STREAMFLAGS_DONT_REMOVE, "Garage Bomb");
				break;
			}
			switch (m_eGarageType) {
			case GARAGE_BOMBSHOP1: DMAudio.PlayFrontEndSound(SOUND_GARAGE_BOMB1_SET, 1); break;
			case GARAGE_BOMBSHOP2: DMAudio.PlayFrontEndSound(SOUND_GARAGE_BOMB2_SET, 1); break;
			case GARAGE_BOMBSHOP3: DMAudio.PlayFrontEndSound(SOUND_GARAGE_BOMB3_SET, 1); break;
			}
			m_eGarageState = GS_OPENING;
			if (!CGarages::BombsAreFree)
				CWorld::Players[CWorld::PlayerInFocus].m_nMoney =
					Max(0, CWorld::Players[CWorld::PlayerInFocus].m_nMoney - BOMB_PRICE);
			if (FindPlayerVehicle() && FindPlayerVehicle()->IsCar()) {
				if (FindPlayerVehicle()->IsCar()) {
					((CAutomobile *)FindPlayerVehicle())->m_bombType = m_eGarageType - GARAGE_BOMBSHOP1 + 1;
					((CAutomobile *)FindPlayerVehicle())->m_pBombRigger = FindPlayerPed();
				}
				// new in LCS: only one car has a bomb, the wrecks forget theirs
				CVehiclePool *pool = CPools::GetVehiclePool();
				int i = pool->GetSize();
				while (i--) {
					CVehicle *pVehicle = pool->GetSlot(i);
					if (pVehicle && pVehicle->IsCar() && pVehicle->GetStatus() == STATUS_WRECKED) {
						pVehicle->m_pBlowUpEntity = nil;
						((CAutomobile *)pVehicle)->m_pBombRigger = nil;
					}
				}
				if (m_eGarageType == GARAGE_BOMBSHOP3)
					CGarages::GivePlayerDetonator();
				CStats::KgsOfExplosivesUsed += KGS_OF_EXPLOSIVES_IN_BOMB;
			}
			switch (m_eGarageType) {
			case GARAGE_BOMBSHOP1:
				switch (CPad::GetPad(0)->Mode) {
				case 0:
				case 1: CHud::Instance()->SetHelpMessage(TheText.Get("GA_6"), false, false, true); break;
				case 2:
				case 3: CHud::Instance()->SetHelpMessage(TheText.Get("GA_6B"), false, false, true); break;
				}
				break;
			case GARAGE_BOMBSHOP2:
				switch (CPad::GetPad(0)->Mode) {
				case 0:
				case 1: CHud::Instance()->SetHelpMessage(TheText.Get("GA_7"), false, false, true); break;
				case 2:
				case 3: CHud::Instance()->SetHelpMessage(TheText.Get("GA_7B"), false, false, true); break;
				}
				break;
			case GARAGE_BOMBSHOP3: CHud::Instance()->SetHelpMessage(TheText.Get("GA_8"), false, false, true); break;
			}
			if (!CGarages::BombsAreFree)
				CGarages::TriggerMessage("GA_23", -1, 4000, -1);
			else
				CGarages::TriggerMessage("GA_24", -1, 4000, -1);
			CPad::GetPad(0)->SetEnablePlayerControls(PLAYERCONTROL_GARAGE);
			FindPlayerPed()->m_Wanted.m_bIgnoredByCops = false;
		}
		break;
	case GS_OPENING:
		m_fDoorPos = MinF(
			m_fDoorPos + (m_bRotatedDoor ? ROTATED_DOOR_OPEN_SPEED : DEFAULT_DOOR_OPEN_SPEED) * CTimer::GetTimeStep(),
			m_fDoorHeight);
		if (m_fDoorPos == m_fDoorHeight) {
			m_eGarageState = GS_OPENEDCONTAINSCAR;
			DMAudio.PlayOneShot(hGarages, SOUND_GARAGE_DOOR_OPENED, 1.0f);
		}
		UpdateDoorsHeight();
		break;
	case GS_OPENEDCONTAINSCAR:
		if (FindPlayerVehicle())
			FindPlayerVehicle()->m_bGarageTurnedLightsOff = false;
		if (IsPlayerOutsideGarage())
			m_eGarageState = GS_OPENED;
		break;
	default: break;
	}
}

void
CGarage::UpdateMission()
{
	switch (m_eGarageState) {
	case GS_OPENED:
		if (SQR(FindPlayerCoors().x - GARAGE_CENTER_X) + SQR(FindPlayerCoors().y - GARAGE_CENTER_Y) >
			SQR(DISTANCE_TO_CLOSE_MISSION_GARAGE)) {
			if ((CTimer::m_FrameCounter & 0x1F) == 0 && !IsAnyOtherCarTouchingGarage(nil)) {
				m_eGarageState = GS_CLOSING;
				m_bClosingWithoutTargetCar = true;
			}
		} else if (m_pTarget && IsEntityEntirelyInside3D(m_pTarget, 0.0f) &&
			IsEntityEntirelyOutside(FindPlayerPed(), 2.0f)) {
			CPad::GetPad(0)->SetDisablePlayerControls(PLAYERCONTROL_GARAGE);
			FindPlayerPed()->m_Wanted.m_bIgnoredByCops = true;
			m_eGarageState = GS_CLOSING;
			m_bClosingWithoutTargetCar = false;
		}
		break;
	case GS_CLOSING:
		if (m_pTarget)
			ThrowCarsNearDoorOutOfGarage(m_pTarget);
		m_fDoorPos = MaxF(
			m_fDoorPos - (m_bRotatedDoor ? ROTATED_DOOR_CLOSE_SPEED : DEFAULT_DOOR_CLOSE_SPEED) * CTimer::GetTimeStep(),
			0.0f);
		if (!IsEntityEntirelyOutside(FindPlayerPed(), 1.0f)) {
			m_eGarageState = GS_OPENING;
		} else if (m_fDoorPos == 0.0f) {
			DMAudio.PlayOneShot(hGarages, SOUND_GARAGE_DOOR_CLOSED, 1.0f);
			if (!m_bClosingWithoutTargetCar) {
				if (m_pTarget) {
					m_eGarageState = GS_CLOSEDCONTAINSCAR;
					DestroyVehicleAndDriverAndPassengers(m_pTarget);
					m_pTarget = nil;
				} else
					m_eGarageState = GS_FULLYCLOSED;
				CPad::GetPad(0)->SetEnablePlayerControls(PLAYERCONTROL_GARAGE);
				FindPlayerPed()->m_Wanted.m_bIgnoredByCops = false;
			} else
				m_eGarageState = GS_FULLYCLOSED;
		}
		UpdateDoorsHeight();
		break;
	case GS_FULLYCLOSED:
		if (FindPlayerVehicle() == m_pTarget && m_pTarget) {
			if (CalcDistToGarageRectangleSquared(FindPlayerVehicle()->GetPosition().x,
					FindPlayerVehicle()->GetPosition().y) < SQR(DISTANCE_TO_ACTIVATE_GARAGE))
				m_eGarageState = GS_OPENING;
		}
		break;
	case GS_OPENING:
		m_fDoorPos = MinF(
			m_fDoorPos + (m_bRotatedDoor ? ROTATED_DOOR_OPEN_SPEED : DEFAULT_DOOR_OPEN_SPEED) * CTimer::GetTimeStep(),
			m_fDoorHeight);
		if (m_fDoorPos == m_fDoorHeight) {
			m_eGarageState = GS_OPENED;
			DMAudio.PlayOneShot(hGarages, SOUND_GARAGE_DOOR_OPENED, 1.0f);
		}
		UpdateDoorsHeight();
		break;
	default: break;
	}
}

void
CGarage::UpdateCollectCars()
{
	switch (m_eGarageState) {
	case GS_OPENED:
		if (FindPlayerVehicle() && HasCraigCollectedThisCar(FindPlayerVehicle()->GetModelIndex())) {
			m_pTarget = FindPlayerVehicle();
			if (m_pTarget)
				m_pTarget->RegisterReference((CEntity **)&m_pTarget);
		}
		if (__builtin_fabsf(FindPlayerCoors().x - GARAGE_CENTER_X) > DISTANCE_TO_CLOSE_COLLECTCARS_GARAGE ||
			__builtin_fabsf(FindPlayerCoors().y - GARAGE_CENTER_Y) > DISTANCE_TO_CLOSE_COLLECTCARS_GARAGE ||
			FindPlayerCoors().z > m_fSupZ) {
			m_eGarageState = GS_CLOSING;
			m_pTarget = nil;
			break;
		}
		if (m_pTarget && !FindPlayerVehicle() && IsEntityEntirelyInside3D(m_pTarget, 0.0f) &&
			IsEntityEntirelyOutside(FindPlayerPed(), 2.0f)) {
			CVehicle *pVehicle = m_pTarget;
			bool bNotBurning = false;
			if (pVehicle->m_vehType == VEHICLE_TYPE_BIKE) {
				if (!((CBike *)pVehicle)->bIsOnFire && ((CBike *)pVehicle)->m_fFireBlowUpTimer == 0.0f)
					bNotBurning = true;
			} else if (pVehicle->m_vehType == VEHICLE_TYPE_BICYCLE) {
				if (!((CBike *)pVehicle)->bIsOnFire && ((CBike *)pVehicle)->m_fFireBlowUpTimer == 0.0f)
					bNotBurning = true;
			} else if (pVehicle->m_vehType == VEHICLE_TYPE_QUAD || pVehicle->IsCar()) {
				if (((CAutomobile *)pVehicle)->Damage.GetEngineStatus() <= ENGINE_STATUS_ON_FIRE &&
					((CAutomobile *)pVehicle)->m_fFireBlowUpTimer == 0.0f)
					bNotBurning = true;
			}
			if (bNotBurning && m_pTarget->GetStatus() != STATUS_WRECKED) {
				CPad::GetPad(0)->SetDisablePlayerControls(PLAYERCONTROL_GARAGE);
				FindPlayerPed()->m_Wanted.m_bIgnoredByCops = true;
				m_eGarageState = GS_CLOSING;
				TheCamera.SetCameraDirectlyBehindForFollowPed_CamOnAString();
			}
		}
		break;
	case GS_CLOSING:
		if (m_pTarget)
			ThrowCarsNearDoorOutOfGarage(m_pTarget);
		m_fDoorPos = MaxF(
			m_fDoorPos - (m_bRotatedDoor ? ROTATED_DOOR_CLOSE_SPEED : DEFAULT_DOOR_CLOSE_SPEED) * CTimer::GetTimeStep(),
			0.0f);
		if (m_fDoorPos == 0.0f) {
			m_eGarageState = GS_FULLYCLOSED;
			DMAudio.PlayOneShot(hGarages, SOUND_GARAGE_DOOR_CLOSED, 1.0f);
			if (m_pTarget) {
				MarkThisCarAsCollectedForCraig(m_pTarget->GetModelIndex());
				DestroyVehicleAndDriverAndPassengers(m_pTarget);
				m_pTarget = nil;
				CPad::GetPad(0)->SetEnablePlayerControls(PLAYERCONTROL_GARAGE);
				FindPlayerPed()->m_Wanted.m_bIgnoredByCops = false;
			}
		}
		UpdateDoorsHeight();
		break;
	case GS_FULLYCLOSED:
		if (!CTheScripts::IsPlayerOnAMission()) {
			if (!IsEntityEntirelyOutside(FindPlayerPed(), 0.0f)) {
				m_eGarageState = GS_OPENING;
			}
			if (FindPlayerVehicle() &&
				CalcSmallestDistToGarageDoorSquared(FindPlayerVehicle()->GetPosition().x,
					FindPlayerVehicle()->GetPosition().y) < SQR(DISTANCE_TO_ACTIVATE_GARAGE) &&
				FindPlayerVehicle()->GetPosition().z < m_fSupZ &&
				HasCraigCollectedThisCar(FindPlayerVehicle()->GetModelIndex()) &&
				FindPlayerVehicle()->VehicleCreatedBy != MISSION_VEHICLE)
				m_eGarageState = GS_OPENING;
		}
		m_pTarget = nil;
		break;
	case GS_OPENING:
		if (FindPlayerVehicle() && HasCraigCollectedThisCar(FindPlayerVehicle()->GetModelIndex())) {
			m_pTarget = FindPlayerVehicle();
			if (m_pTarget)
				m_pTarget->RegisterReference((CEntity **)&m_pTarget);
		}
		m_fDoorPos = MinF(
			m_fDoorPos + (m_bRotatedDoor ? ROTATED_DOOR_OPEN_SPEED : DEFAULT_DOOR_OPEN_SPEED) * CTimer::GetTimeStep(),
			m_fDoorHeight);
		if (m_fDoorPos == m_fDoorHeight) {
			m_eGarageState = GS_OPENED;
			DMAudio.PlayOneShot(hGarages, SOUND_GARAGE_DOOR_OPENED, 1.0f);
		}
		UpdateDoorsHeight();
		break;
	default: break;
	}
}

void
CGarage::UpdateForCarToComeOutOf()
{
	switch (m_eGarageState) {
	case GS_OPENED:
		if (IsGarageEmpty())
			m_eGarageState = GS_CLOSING;
		break;
	case GS_CLOSING:
		m_fDoorPos = MaxF(
			m_fDoorPos - (m_bRotatedDoor ? ROTATED_DOOR_CLOSE_SPEED : DEFAULT_DOOR_CLOSE_SPEED) * CTimer::GetTimeStep(),
			0.0f);
		if (m_fDoorPos == 0.0f) {
			m_eGarageState = GS_FULLYCLOSED;
			DMAudio.PlayOneShot(hGarages, SOUND_GARAGE_DOOR_CLOSED, 1.0f);
		}
		UpdateDoorsHeight();
		if (!IsGarageEmpty())
			m_eGarageState = GS_OPENING;
		break;
	case GS_FULLYCLOSED: break;
	case GS_OPENING:
		m_fDoorPos = MinF(
			m_fDoorPos + (m_bRotatedDoor ? ROTATED_DOOR_OPEN_SPEED : DEFAULT_DOOR_OPEN_SPEED) * CTimer::GetTimeStep(),
			m_fDoorHeight);
		if (m_fDoorPos == m_fDoorHeight) {
			m_eGarageState = GS_OPENED;
			DMAudio.PlayOneShot(hGarages, SOUND_GARAGE_DOOR_OPENED, 1.0f);
		}
		UpdateDoorsHeight();
		break;
	default: break;
	}
}

// In VCS this type of garage takes something that is brought to it by a carrier (m_pCarrier), and removes it
void
CGarage::Update60Seconds()
{
	switch (m_eGarageState) {
	case GS_OPENED:
		if (m_pCarrier) {
			if (m_pCarrier->m_pEntity && IsEntityEntirelyInside3D(m_pCarrier->m_pEntity, 0.0f)) {
				if (m_pDelivered)
					m_pDelivered->CleanUpOldReference(&m_pDelivered);
				m_pDelivered = m_pCarrier->m_pEntity;
				if (m_pDelivered)
					m_pDelivered->RegisterReference(&m_pDelivered);
			} else {
				if (m_pDelivered)
					m_pDelivered->CleanUpOldReference(&m_pDelivered);
				m_pDelivered = nil;
			}
			if (m_pDelivered && !FindPlayerVehicle() && m_pDelivered == m_pCarrier->m_pEntity &&
				IsEntityEntirelyOutside(FindPlayerPed(), 6.0f) && FindPlayerPed()->m_fHealth > 0.0f) {
				if (m_pDelivered)
					m_pDelivered->CleanUpOldReference(&m_pDelivered);
				CWorld::Remove(m_pDelivered, false);
				delete m_pDelivered;
				m_pDelivered = nil;
				m_pCarrier = nil;
				m_bDeliveryDone = true;
				m_bStateChanging = true;
			}
		}
		break;
	case GS_CLOSING:
		m_fDoorPos = MaxF(
			m_fDoorPos - (m_bRotatedDoor ? ROTATED_DOOR_CLOSE_SPEED : DEFAULT_DOOR_CLOSE_SPEED) * CTimer::GetTimeStep(),
			0.0f);
		if (m_fDoorPos == 0.0f) {
			if (gNetGame.GetLocalPlayer()->GetNumber() == m_nCarrierPlayer && m_pDelivered && m_pCarrier->m_pEntity &&
				IsEntityEntirelyInside3D(m_pCarrier->m_pEntity, 0.0f)) {
				if (m_pDelivered)
					m_pDelivered->CleanUpOldReference(&m_pDelivered);
				CWorld::Remove(m_pDelivered, true);
				delete m_pDelivered;
				m_pDelivered = nil;
				m_bDeliveryDone = true;
				m_pCarrier = nil;
			}
			m_eGarageState = GS_FULLYCLOSED;
			DMAudio.PlayOneShot(hGarages, SOUND_GARAGE_DOOR_CLOSED, 1.0f);
		}
		UpdateDoorsHeight();
		break;
	case GS_FULLYCLOSED:
		if (gNetGame.GetLocalPlayer()->GetNumber() == m_nCarrierPlayer) {
			if (CalcDistToGarageRectangleSquared(FindPlayerPed()->GetPosition().x, FindPlayerPed()->GetPosition().y) >
				SQR(10.0f))
				m_eGarageState = GS_OPENING;
		}
		break;
	case GS_OPENING:
		m_fDoorPos = MinF(
			m_fDoorPos + (m_bRotatedDoor ? ROTATED_DOOR_OPEN_SPEED : DEFAULT_DOOR_OPEN_SPEED) * CTimer::GetTimeStep(),
			m_fDoorHeight);
		if (m_fDoorPos == m_fDoorHeight) {
			m_eGarageState = GS_OPENED;
			m_bStateChanging = false;
			DMAudio.PlayOneShot(hGarages, SOUND_GARAGE_DOOR_OPENED, 1.0f);
		}
		UpdateDoorsHeight();
		break;
	default: break;
	}
}

void
CGarage::UpdateCrusher()
{
	switch (m_eGarageState) {
	case GS_OPENED: {
		CVehiclePool *pool = CPools::GetVehiclePool();
		int32 frame = CTimer::m_FrameCounter & 7;
		int32 size = pool->GetSize();
		for (int32 i = frame * size / 8; i < (frame + 1) * size / 8; i++) {
			CVehicle *pVehicle = pool->GetSlot(i);
			if (pVehicle &&
				(pVehicle->IsCar() || pVehicle->m_vehType == VEHICLE_TYPE_BIKE ||
					pVehicle->m_vehType == VEHICLE_TYPE_QUAD)) {
				if (IsEntityEntirelyInside3D(pVehicle, 0.0f)) {
					m_nTimeCarEntered = CTimer::GetTimeInMilliseconds();
					m_eGarageState = GS_ABOUTTOCRUSH;
					m_pTarget = pVehicle;
					if (m_pTarget)
						m_pTarget->RegisterReference((CEntity **)&m_pTarget);
				}
			}
		}
		break;
	}
	case GS_ABOUTTOCRUSH:
		if (m_pTarget) {
			if (CTimer::GetTimeInMilliseconds() - m_nTimeCarEntered > 3000.0f)
				m_eGarageState = GS_CLOSING;
		} else
			m_eGarageState = GS_OPENING;
		break;
	case GS_CLOSING:
		if (m_pTarget) {
			m_fDoorPos = MaxF(m_fDoorPos - CTimer::GetTimeStep() * CRUSHER_CRANE_SPEED, 0.0f);
			if (m_fDoorPos < TWOPI / 5.0f) {
				m_pTarget->SetUsesCollision(false);
				m_pTarget->bAffectedByGravity = false;
				m_pTarget->SetMoveSpeed(0.0f, 0.0f, 0.0f);
			} else
				m_pTarget->SetMoveSpeed(m_pTarget->GetMoveSpeed() * powf(0.8f, CTimer::GetTimeStep()));
			if (m_fDoorPos == 0.0f) {
				CGarages::CrushedCarId = CPools::GetVehiclePool()->GetIndex(m_pTarget);
				int32 reward =
					(int32)MinF(
						m_pTarget->pHandling->nMonetaryValue * m_pTarget->m_fHealth * 0.000002f + 25.0f, 125.0f) *
					CGarages::CrushedCarReward;
				CWorld::Players[CWorld::PlayerInFocus].m_nMoney += reward;
				CMessages::AddMessageWithNumber(TheText.Get("CRUSHED"), 5000, 1, reward, -1, -1, -1, -1, -1);
				DestroyVehicleAndDriverAndPassengers(m_pTarget);
				m_pTarget = nil;
				m_eGarageState = GS_AFTERDROPOFF;
				m_nTimeToStartAction = CTimer::GetTimeInMilliseconds() + 3000;
				DMAudio.PlayOneShot(hGarages, SOUND_GARAGE_DOOR_CLOSED, 1.0f);
			}
		} else
			m_eGarageState = GS_OPENING;
		UpdateCrusherAngle();
		break;
	case GS_AFTERDROPOFF:
		if (CTimer::GetTimeInMilliseconds() > m_nTimeToStartAction)
			m_eGarageState = GS_OPENING;
		break;
	case GS_OPENING:
		m_fDoorPos = MinF(m_fDoorPos + CTimer::GetTimeStep() * CRUSHER_CRANE_SPEED, HALFPI);
		if (m_fDoorPos == HALFPI) {
			m_eGarageState = GS_OPENED;
			DMAudio.PlayOneShot(hGarages, SOUND_GARAGE_DOOR_OPENED, 1.0f);
		}
		UpdateCrusherAngle();
		break;
	default: break;
	}
	if ((CTimer::m_FrameCounter & 0x1F) == 0x17) {
		if (FindPlayerCoors().x > m_fInfX && FindPlayerCoors().x < m_fSupX && FindPlayerCoors().y > m_fInfY &&
			FindPlayerCoors().y < m_fSupY && FindPlayerCoors().z > m_vecCorner1.z - 1.0f &&
			FindPlayerCoors().z < m_fSupZ)
			FindPlayerPed()->InflictDamage(nil, WEAPONTYPE_RAMMEDBYCAR, 300.0f, PEDPIECE_TORSO, 0);
	}
}

void
CGarage::UpdateMissionKeepCar()
{
	switch (m_eGarageState) {
	case GS_OPENED: {
		UpdateDoorsHeight();
		float distance = SQR(FindPlayerCoors().x - GARAGE_CENTER_X) + SQR(FindPlayerCoors().y - GARAGE_CENTER_Y);
		if (distance > SQR(DISTANCE_TO_CLOSE_MISSION_GARAGE) || m_pTarget == nil) {
			if ((CTimer::m_FrameCounter & 0x1F) == 0 && !IsAnyOtherCarTouchingGarage(nil)) {
				m_eGarageState = GS_CLOSING;
				m_bClosingWithoutTargetCar = true;
			}
		} else if (m_pTarget == FindPlayerVehicle() && IsStaticPlayerCarEntirelyInside() && !IsAnyCarBlockingDoor()) {
			CPad::GetPad(0)->SetDisablePlayerControls(PLAYERCONTROL_GARAGE);
			FindPlayerPed()->m_Wanted.m_bIgnoredByCops = true;
			m_eGarageState = GS_CLOSING;
			m_bClosingWithoutTargetCar = false;
		}
		break;
	}
	case GS_CLOSING:
		if (m_pTarget)
			ThrowCarsNearDoorOutOfGarage(m_pTarget);
		m_fDoorPos = MaxF(
			m_fDoorPos - (m_bRotatedDoor ? ROTATED_DOOR_CLOSE_SPEED : DEFAULT_DOOR_CLOSE_SPEED) * CTimer::GetTimeStep(),
			0.0f);
		if (m_fDoorPos == 0.0f) {
			DMAudio.PlayOneShot(hGarages, SOUND_GARAGE_DOOR_CLOSED, 1.0f);
			if (!m_bClosingWithoutTargetCar) {
				if (m_pTarget) {
					m_eGarageState = GS_CLOSEDCONTAINSCAR;
					m_nTimeToStartAction = CTimer::GetTimeInMilliseconds() + 2000;
					m_pTarget = nil;
				} else
					m_eGarageState = GS_FULLYCLOSED;
				CPad::GetPad(0)->SetEnablePlayerControls(PLAYERCONTROL_GARAGE);
				FindPlayerPed()->m_Wanted.m_bIgnoredByCops = false;
			} else
				m_eGarageState = GS_FULLYCLOSED;
		}
		UpdateDoorsHeight();
		break;
	case GS_FULLYCLOSED:
		if (FindPlayerVehicle() == m_pTarget && m_pTarget) {
			if (CalcDistToGarageRectangleSquared(FindPlayerVehicle()->GetPosition().x,
					FindPlayerVehicle()->GetPosition().y) < SQR(DISTANCE_TO_ACTIVATE_KEEPCAR_GARAGE))
				m_eGarageState = GS_OPENING;
		}
		break;

	case GS_OPENING:
		m_fDoorPos = MinF(
			m_fDoorPos + (m_bRotatedDoor ? ROTATED_DOOR_OPEN_SPEED : DEFAULT_DOOR_OPEN_SPEED) * CTimer::GetTimeStep(),
			m_fDoorHeight);
		if (m_fDoorPos == m_fDoorHeight) {
			m_eGarageState = GS_OPENED;
			DMAudio.PlayOneShot(hGarages, SOUND_GARAGE_DOOR_OPENED, 1.0f);
		}
		UpdateDoorsHeight();
		break;
	case GS_CLOSEDCONTAINSCAR:
		if (m_eGarageType == GARAGE_MISSION_KEEPCAR && CTimer::GetTimeInMilliseconds() > m_nTimeToStartAction)
			m_eGarageState = GS_OPENING;
		break;
	default: break;
	}
}

void
CGarage::UpdateForScriptToOpen()
{
	switch (m_eGarageState) {
	case GS_FULLYCLOSED:
	case GS_OPENED:
	case GS_CLOSING: break;
	case GS_OPENING:
		m_fDoorPos = MinF(
			m_fDoorPos + (m_bRotatedDoor ? ROTATED_DOOR_OPEN_SPEED : DEFAULT_DOOR_OPEN_SPEED) * CTimer::GetTimeStep(),
			m_fDoorHeight);
		if (m_fDoorPos == m_fDoorHeight) {
			m_eGarageState = GS_OPENED;
			DMAudio.PlayOneShot(hGarages, SOUND_GARAGE_DOOR_OPENED, 1.0f);
		}
		UpdateDoorsHeight();
		break;
	default: break;
	}
}

void
CGarage::UpdateForScriptToOpenAndClose()
{
	switch (m_eGarageState) {
	case GS_CLOSING:
		m_fDoorPos = MaxF(
			m_fDoorPos - (m_bRotatedDoor ? ROTATED_DOOR_CLOSE_SPEED : DEFAULT_DOOR_CLOSE_SPEED) * CTimer::GetTimeStep(),
			0.0f);
		if (m_fDoorPos == 0.0f) {
			m_eGarageState = GS_FULLYCLOSED;
			DMAudio.PlayOneShot(hGarages, SOUND_GARAGE_DOOR_CLOSED, 1.0f);
		}
		UpdateDoorsHeight();
		break;
	case GS_FULLYCLOSED:
	case GS_OPENED: break;
	case GS_OPENING:
		m_fDoorPos = MinF(
			m_fDoorPos + (m_bRotatedDoor ? ROTATED_DOOR_OPEN_SPEED : DEFAULT_DOOR_OPEN_SPEED) * CTimer::GetTimeStep(),
			m_fDoorHeight);
		if (m_fDoorPos == m_fDoorHeight) {
			m_eGarageState = GS_OPENED;
			DMAudio.PlayOneShot(hGarages, SOUND_GARAGE_DOOR_OPENED, 1.0f);
		}
		UpdateDoorsHeight();
		break;
	default: break;
	}
}

void
CGarage::UpdateHideOut()
{
	float distance;
	switch (m_eGarageState) {
	case GS_OPENED: {
		distance = CalcDistToGarageRectangleSquared(FindPlayerCoors().x, FindPlayerCoors().y);
		if ((distance > SQR(DISTANCE_TO_CLOSE_HIDEOUT_GARAGE_IN_CAR) ||
				distance > SQR(DISTANCE_TO_CLOSE_HIDEOUT_GARAGE_ON_FOOT) && !FindPlayerVehicle()) &&
			!IsAnyCarBlockingDoor())
			m_eGarageState = GS_CLOSING;
		else if (FindPlayerVehicle() &&
			CountCarsWithCenterPointWithinGarage(FindPlayerVehicle()) >= FindMaxNumStoredCarsForGarage())
			m_eGarageState = GS_CLOSING;
		else if (distance > SQR(DISTANCE_TO_FORCE_CLOSE_HIDEOUT_GARAGE)) {
			m_eGarageState = GS_CLOSING;
			RemoveCarsBlockingDoorNotInside();
		}
		break;
	}
	case GS_CLOSING:
		m_fDoorPos = MaxF(m_fDoorPos -
				HIDEOUT_DOOR_SPEED_COEFFICIENT *
					(m_bRotatedDoor ? ROTATED_DOOR_CLOSE_SPEED : DEFAULT_DOOR_CLOSE_SPEED) * CTimer::GetTimeStep(),
			0.0f);
		if (!IsPlayerOutsideGarage())
			m_eGarageState = GS_OPENING;
		else if (m_fDoorPos == 0.0f) {
			DMAudio.PlayOneShot(hGarages, SOUND_GARAGE_DOOR_CLOSED, 1.0f);
			m_eGarageState = GS_FULLYCLOSED;
			StoreAndRemoveCarsForThisHideOut(
				CGarages::aCarsInSafeHouse[CGarages::FindSafeHouseIndexForGarageType(m_eGarageType)],
				NUM_GARAGE_STORED_CARS);
		}
		UpdateDoorsHeight();
		break;
	case GS_FULLYCLOSED: {
		if (CWorld::Players[CWorld::PlayerInFocus].m_pPed)
			distance = CalcDistToGarageRectangleSquared(FindPlayerCoors().x, FindPlayerCoors().y);
		else
			distance = 3.40282347e+38f;
		if (distance < SQR(DISTANCE_TO_OPEN_HIDEOUT_GARAGE_ON_FOOT) ||
			distance < SQR(DISTANCE_TO_OPEN_HIDEOUT_GARAGE_IN_CAR) && FindPlayerVehicle()) {
			if (FindPlayerVehicle() &&
				CGarages::CountCarsInHideoutGarage(m_eGarageType) >= FindMaxNumStoredCarsForGarage()) {
				if (m_pDoor1) {
					float distX = m_pDoor1->GetPosition().x - FindPlayerVehicle()->GetPosition().x;
					float distY = m_pDoor1->GetPosition().y - FindPlayerVehicle()->GetPosition().y;
					if (m_pDoor1 && SQR(distX) + SQR(distY) < SQR(DISTANCE_TO_SHOW_HIDEOUT_MESSAGE) &&
						CTimer::GetTimeInMilliseconds() - CGarages::LastTimeHelpMessage > 18000) {
						CHud::Instance()->SetHelpMessage(TheText.Get("GA_21"), false, false, true);
						CGarages::LastTimeHelpMessage = CTimer::GetTimeInMilliseconds();
					}
				}
			} else if (RestoreCarsForThisHideOut(
						   CGarages::aCarsInSafeHouse[CGarages::FindSafeHouseIndexForGarageType(m_eGarageType)]))
				m_eGarageState = GS_OPENING;
		}
		break;
	}
	case GS_OPENING:
		m_fDoorPos = MinF(m_fDoorPos +
				HIDEOUT_DOOR_SPEED_COEFFICIENT * (m_bRotatedDoor ? ROTATED_DOOR_OPEN_SPEED : DEFAULT_DOOR_OPEN_SPEED) *
					CTimer::GetTimeStep(),
			m_fDoorHeight);
		if (m_fDoorPos == m_fDoorHeight) {
			m_eGarageState = GS_OPENED;
			DMAudio.PlayOneShot(hGarages, SOUND_GARAGE_DOOR_OPENED, 1.0f);
		}
		UpdateDoorsHeight();
		break;
	default: break;
	}
}

void
CGarage::UpdateKeepsOpeningForSpecificCar()
{
	switch (m_eGarageState) {
	case GS_OPENED:
		if (SQR(FindPlayerCoors().x - GARAGE_CENTER_X) + SQR(FindPlayerCoors().y - GARAGE_CENTER_Y) >
			SQR(DISTANCE_TO_CLOSE_MISSION_GARAGE)) {
			if (m_pTarget && IsEntityEntirelyOutside(m_pTarget, 0.0f)) {
				m_eGarageState = GS_CLOSING;
				m_bClosingWithoutTargetCar = true;
			}
		}
		break;
	case GS_CLOSING:
		if (m_pTarget)
			ThrowCarsNearDoorOutOfGarage(m_pTarget);
		m_fDoorPos = MaxF(
			m_fDoorPos - (m_bRotatedDoor ? ROTATED_DOOR_CLOSE_SPEED : DEFAULT_DOOR_CLOSE_SPEED) * CTimer::GetTimeStep(),
			0.0f);
		if (m_fDoorPos == 0.0f) {
			DMAudio.PlayOneShot(hGarages, SOUND_GARAGE_DOOR_CLOSED, 1.0f);
			m_eGarageState = GS_FULLYCLOSED;
		}
		UpdateDoorsHeight();
		break;
	case GS_FULLYCLOSED:
		if (FindPlayerVehicle() == m_pTarget && m_pTarget) {
			if (CalcDistToGarageRectangleSquared(FindPlayerVehicle()->GetPosition().x,
					FindPlayerVehicle()->GetPosition().y) < SQR(DISTANCE_TO_ACTIVATE_GARAGE))
				m_eGarageState = GS_OPENING;
		}
		break;
	case GS_OPENING:
		m_fDoorPos = MinF(
			m_fDoorPos + (m_bRotatedDoor ? ROTATED_DOOR_OPEN_SPEED : DEFAULT_DOOR_OPEN_SPEED) * CTimer::GetTimeStep(),
			m_fDoorHeight);
		if (m_fDoorPos == m_fDoorHeight) {
			m_eGarageState = GS_OPENED;
			DMAudio.PlayOneShot(hGarages, SOUND_GARAGE_DOOR_OPENED, 1.0f);
		}
		UpdateDoorsHeight();
		break;
	default: break;
	}
}

void
CGarage::UpdateForScriptToOpenForCar()
{
	switch (m_eGarageState) {
	case GS_OPENED:
		if (m_pTarget && IsEntityEntirelyInside3D(m_pTarget, 0.0f) && !IsAnyCarBlockingDoor() &&
			IsPlayerOutsideGarage()) {
			CPad::GetPad(0)->SetDisablePlayerControls(PLAYERCONTROL_GARAGE);
			m_eGarageState = GS_CLOSING;
			m_bClosingWithoutTargetCar = false;
		}
		break;
	case GS_CLOSING:
		m_fDoorPos = MaxF(
			m_fDoorPos - (m_bRotatedDoor ? ROTATED_DOOR_CLOSE_SPEED : DEFAULT_DOOR_CLOSE_SPEED) * CTimer::GetTimeStep(),
			0.0f);
		if (m_fDoorPos == 0.0f) {
			DMAudio.PlayOneShot(hGarages, SOUND_GARAGE_DOOR_CLOSED, 1.0f);
			m_eGarageState = GS_FULLYCLOSED;
			CPad::GetPad(0)->SetEnablePlayerControls(PLAYERCONTROL_GARAGE);
		}
		UpdateDoorsHeight();
		break;
	case GS_FULLYCLOSED: break;
	case GS_OPENING:
		m_fDoorPos = MinF(
			m_fDoorPos + (m_bRotatedDoor ? ROTATED_DOOR_OPEN_SPEED : DEFAULT_DOOR_OPEN_SPEED) * CTimer::GetTimeStep(),
			m_fDoorHeight);
		if (m_fDoorPos == m_fDoorHeight) {
			m_eGarageState = GS_OPENED;
			DMAudio.PlayOneShot(hGarages, SOUND_GARAGE_DOOR_OPENED, 1.0f);
		}
		UpdateDoorsHeight();
		break;
	default: break;
	}
}

bool
CGarage::IsStaticPlayerCarEntirelyInside()
{
	if (!FindPlayerVehicle())
		return false;
	if (!FindPlayerVehicle()->IsCar() && FindPlayerVehicle()->m_vehType != VEHICLE_TYPE_BIKE &&
		FindPlayerVehicle()->m_vehType != VEHICLE_TYPE_QUAD && FindPlayerVehicle()->m_vehType != VEHICLE_TYPE_BICYCLE &&
		FindPlayerVehicle()->m_vehType != VEHICLE_TYPE_HELI && FindPlayerVehicle()->m_vehType != VEHICLE_TYPE_PLANE)
		return false;
	if (FindPlayerPed()->m_nPedState != PED_DRIVING)
		return false;
	if (FindPlayerPed()->m_objective == OBJECTIVE_LEAVE_CAR)
		return false;
	CVehicle *pVehicle = FindPlayerVehicle();
	if (pVehicle->GetPosition().x < m_fInfX || pVehicle->GetPosition().x > m_fSupX ||
		pVehicle->GetPosition().y < m_fInfY || pVehicle->GetPosition().y > m_fSupY)
		return false;
	float speedX = Abs(pVehicle->m_vecMoveSpeed.x);
	if (speedX > 0.01f)
		return false;
	float speedY = Abs(pVehicle->m_vecMoveSpeed.y);
	if (speedY > 0.01f)
		return false;
	float speedZ = Abs(pVehicle->m_vecMoveSpeed.z);
	if (speedZ > 0.01f)
		return false;
	if (SQR(speedX) + SQR(speedY) + SQR(speedZ) > SQR(0.01f))
		return false;
	return IsEntityEntirelyInside3D(pVehicle, 0.0f);
}

bool
CGarage::IsEntityEntirelyInside3D(CEntity *pEntity, float fMargin)
{
	CColModel *pColModel = pEntity->GetColModel();
	if (pEntity->GetPosition().x < m_fInfX - fMargin || pEntity->GetPosition().x > m_fSupX + fMargin ||
		pEntity->GetPosition().y < m_fInfY - fMargin || pEntity->GetPosition().y > m_fSupY + fMargin ||
		pEntity->GetPosition().z < m_vecCorner1.z - fMargin || pEntity->GetPosition().z > m_fSupZ + fMargin)
		return false;
	for (int16 i = 0; i < pColModel->numSpheres; i++) {
		CVector pos;
		pos = *pEntity * CVector(pColModel->GetSphere(i).center);
		if (!IsPointInsideGarage(pos, fMargin - pColModel->GetSphere(i).radius))
			return false;
	}
	return true;
}

bool
CGarage::IsEntityEntirelyOutside(CEntity *pEntity, float fMargin)
{
	if (pEntity->GetPosition().x > m_fInfX - fMargin && pEntity->GetPosition().x < m_fSupX + fMargin &&
		pEntity->GetPosition().y > m_fInfY - fMargin && pEntity->GetPosition().y < m_fSupY + fMargin)
		return false;
	CColModel *pColModel = pEntity->GetColModel();
	for (int16 i = 0; i < pColModel->numSpheres; i++) {
		CVector pos;
		pos = *pEntity * CVector(pColModel->GetSphere(i).center);
		if (IsPointInsideGarage(pos, fMargin + pColModel->GetSphere(i).radius))
			return false;
	}
	return true;
}

bool
CGarage::IsGarageEmpty()
{
	int16 num;
	CEntity *pEntities[16];
	CWorld::FindObjectsIntersectingCube(CVector(m_fInfX, m_fInfY, m_vecCorner1.z), CVector(m_fSupX, m_fSupY, m_fSupZ),
		&num, 16, pEntities, false, true, true, false, false);
	for (int16 i = 0; i < num; i++) {
		if (IsEntityTouching3D(pEntities[i]))
			return false;
	}
	return true;
}

bool
CGarage::IsPlayerOutsideGarage()
{
	return IsEntityEntirelyOutside(
		FindPlayerVehicle() ? (CEntity *)FindPlayerVehicle() : (CEntity *)FindPlayerPed(), 0.0f);
}

bool
CGarage::IsEntityTouching3D(CEntity *pEntity)
{
	CColModel *pColModel = pEntity->GetColModel();
	float radius = pColModel->boundingSphere.radius;
	if (m_fInfX - radius > pEntity->GetPosition().x || m_fSupX + radius < pEntity->GetPosition().x ||
		m_fInfY - radius > pEntity->GetPosition().y || m_fSupY + radius < pEntity->GetPosition().y ||
		m_vecCorner1.z - radius > pEntity->GetPosition().z || m_fSupZ + radius < pEntity->GetPosition().z)
		return false;
	for (int i = 0; i < pColModel->numSpheres; i++) {
		CVector pos;
		pos = *pEntity * CVector(pColModel->GetSphere(i).center);
		if (IsPointInsideGarage(pos, pColModel->GetSphere(i).radius))
			return true;
	}
	return false;
}

bool
CGarage::EntityHasASphereWayOutsideGarage(CEntity *pEntity, float fMargin)
{
	CColModel *pColModel = pEntity->GetColModel();
	for (int i = 0; i < pColModel->numSpheres; i++) {
		CVector pos;
		pos = *pEntity * CVector(pColModel->GetSphere(i).center);
		if (!IsPointInsideGarage(pos, fMargin + pColModel->GetSphere(i).radius))
			return true;
	}
	return false;
}

bool
CGarage::IsAnyOtherCarTouchingGarage(CVehicle *pException)
{
	CVehiclePool *pool = CPools::GetVehiclePool();
	int i = pool->GetSize();
	while (i--) {
		CVehicle *pVehicle = pool->GetSlot(i);
		if (!pVehicle || pVehicle == pException)
			continue;
		if (pVehicle->GetStatus() == STATUS_WRECKED)
			continue;
		if (!IsEntityTouching3D(pVehicle))
			continue;
		CColModel *pColModel = pVehicle->GetColModel();
		for (int j = 0; j < pColModel->numSpheres; j++) {
			CVector pos;
			pos = *pVehicle * CVector(pColModel->GetSphere(j).center);
			if (IsPointInsideGarage(pos, pColModel->GetSphere(j).radius))
				return true;
		}
	}
	return false;
}

void
CGarage::ThrowCarsNearDoorOutOfGarage(CVehicle *pException)
{
	CVehiclePool *pool = CPools::GetVehiclePool();
	int i = pool->GetSize();
	while (i--) {
		CVehicle *pVehicle = pool->GetSlot(i);
		if (!pVehicle || pVehicle == pException)
			continue;
		if (!IsEntityTouching3D(pVehicle))
			continue;
		CColModel *pColModel = pVehicle->GetColModel();
		for (int j = 0; j < pColModel->numSpheres; j++) {
			CVector pos;
			pos = *pVehicle * CVector(pColModel->GetSphere(j).center);
			if (!IsPointInsideGarage(pos, 0.0f)) {
				CVector dir;
				dir.x = pVehicle->GetPosition().x - GARAGE_CENTER_X;
				dir.y = pVehicle->GetPosition().y - GARAGE_CENTER_Y;
				dir.z = 0.0f;
				dir.Normalise();
				pVehicle->SetMoveSpeed(pVehicle->m_vecMoveSpeed + CTimer::GetTimeStep() * (0.02f * dir));
				j = pColModel->numSpheres; // one push per car
			}
		}
	}
}

bool
CGarage::IsAnyOtherPedTouchingGarage(CPed *pException)
{
	CPedPool *pool = CPools::GetPedPool();
	int i = pool->GetSize();
	while (i--) {
		CPed *pPed = pool->GetSlot(i);
		if (!pPed || pPed == pException)
			continue;
		if (!IsEntityTouching3D(pPed))
			continue;
		CColModel *pColModel = pPed->GetColModel();
		for (int j = 0; j < pColModel->numSpheres; j++) {
			CVector pos;
			pos = *pPed * CVector(pColModel->GetSphere(j).center);
			if (IsPointInsideGarage(pos, pColModel->GetSphere(j).radius))
				return true;
		}
	}
	return false;
}

bool
CGarage::IsAnyCarBlockingDoor()
{
	CVehiclePool *pool = CPools::GetVehiclePool();
	int i = pool->GetSize();
	while (i--) {
		CVehicle *pVehicle = pool->GetSlot(i);
		if (!pVehicle)
			continue;
		if (!IsEntityTouching3D(pVehicle))
			continue;
		CColModel *pColModel = pVehicle->GetColModel();
		for (int j = 0; j < pColModel->numSpheres; j++) {
			CVector pos;
			pos = *pVehicle * CVector(pColModel->GetSphere(j).center);
			if (!IsPointInsideGarage(pos, pColModel->GetSphere(j).radius))
				return true;
		}
	}
	return false;
}

int32
CGarage::CountCarsWithCenterPointWithinGarage(CEntity *pException)
{
	int32 total = 0;
	CVehiclePool *pool = CPools::GetVehiclePool();
	int i = pool->GetSize();
	while (i--) {
		CVehicle *pVehicle = pool->GetSlot(i);
		if (!pVehicle || pVehicle == pException)
			continue;
		if (IsPointInsideGarage(pVehicle->GetPosition()))
			total++;
	}
	return total;
}

void
CGarage::RemoveCarsBlockingDoorNotInside()
{
	CVehiclePool *pool = CPools::GetVehiclePool();
	int i = pool->GetSize();
	while (i--) {
		CVehicle *pVehicle = pool->GetSlot(i);
		if (!pVehicle)
			continue;
		if (!IsEntityTouching3D(pVehicle))
			continue;
		if (!IsPointInsideGarage(pVehicle->GetPosition())) {
			if (!pVehicle->bIsLocked && pVehicle->CanBeDeleted()) {
				CWorld::Remove(pVehicle);
				delete pVehicle;
				return;
			}
		}
	}
}

void
CGarage::UpdateDoorsHeight()
{
	RefreshDoorPointers(false);
	if (m_pDoor1) {
		m_pDoor1->GetPosition().z = m_fDoorPos + m_fDoor1Z;
		if (m_bRotatedDoor) {
			m_pDoor1->GetPosition().x = m_pDoor1->GetForward().y * m_fDoorPos * (0.8333333f) + m_fDoor1X;
			m_pDoor1->GetPosition().y = -m_pDoor1->GetForward().x * m_fDoorPos * (0.8333333f) + m_fDoor1Y;
			BuildRotatedDoorMatrix(m_pDoor1, m_fDoorPos / m_fDoorHeight);
		}
		m_pDoor1->UpdateRW();
		m_pDoor1->UpdateRslNode();
	}
	if (m_pDoor2) {
		m_pDoor2->GetPosition().z = m_fDoorPos + m_fDoor2Z;
		if (m_bRotatedDoor) {
			m_pDoor2->GetPosition().x = m_pDoor2->GetForward().y * m_fDoorPos * (0.8333333f) + m_fDoor2X;
			m_pDoor2->GetPosition().y = -m_pDoor2->GetForward().x * m_fDoorPos * (0.8333333f) + m_fDoor2Y;
			BuildRotatedDoorMatrix(m_pDoor2, m_fDoorPos / m_fDoorHeight);
		}
		m_pDoor2->UpdateRW();
		m_pDoor2->UpdateRslNode();
	}
}

void
CGarage::BuildRotatedDoorMatrix(CEntity *pDoor, float fPosition)
{
	float fAngle = -fPosition * HALFPI;
	float fSin = sinf(fAngle);
	float fCos = cosf(fAngle);
	CVector up(-fSin * pDoor->GetForward().y, fSin * pDoor->GetForward().x, fCos);
	CVector right = CrossProduct(up, pDoor->GetForward());
	pDoor->rx = right.x;
	pDoor->ry = right.y;
	pDoor->rz = right.z;
	pDoor->ux = up.x;
	pDoor->uy = up.y;
	pDoor->uz = up.z;
}

void
CGarage::UpdateCrusherAngle()
{
	RefreshDoorPointers(false);
	m_pDoor2->SetRotateXOnly(TWOPI - m_fDoorPos);
	m_pDoor2->UpdateRW();
	m_pDoor2->UpdateRslNode();
}

void
CGarage::RefreshDoorPointers(bool bCreate)
{
	bool bNeedToFindDoorEntities = bCreate || m_bRecreateDoorOnNextRefresh;
	m_bRecreateDoorOnNextRefresh = false;
	if (m_pDoor1) {
		if (m_bDoor1IsDummy) {
			int32 index = CPools::GetDummyPool()->GetEntryIndex((CDummy *)m_pDoor1);
			if (CPools::GetDummyPool()->GetIsFree(index))
				bNeedToFindDoorEntities = true;
			else {
				if (m_bDoor1PoolIndex != (CPools::GetDummyPool()->GetIndex((CDummy *)m_pDoor1) & 0x7F))
					bNeedToFindDoorEntities = true;
				if (!CGarages::IsModelIndexADoor(m_pDoor1->GetModelIndex()))
					bNeedToFindDoorEntities = true;
			}
		} else {
			int32 index = CPools::GetObjectPool()->GetEntryIndex((CObject *)m_pDoor1);
			if (CPools::GetObjectPool()->GetIsFree(index))
				bNeedToFindDoorEntities = true;
			else {
				if (m_bDoor1PoolIndex != (CPools::GetObjectPool()->GetIndex((CObject *)m_pDoor1) & 0x7F))
					bNeedToFindDoorEntities = true;
				if (!CGarages::IsModelIndexADoor(m_pDoor1->GetModelIndex()))
					bNeedToFindDoorEntities = true;
			}
		}
	}
	if (m_pDoor2) {
		if (m_bDoor2IsDummy) {
			int32 index = CPools::GetDummyPool()->GetEntryIndex((CDummy *)m_pDoor2);
			if (CPools::GetDummyPool()->GetIsFree(index))
				bNeedToFindDoorEntities = true;
			else {
				if (m_bDoor2PoolIndex != (CPools::GetDummyPool()->GetIndex((CDummy *)m_pDoor2) & 0x7F))
					bNeedToFindDoorEntities = true;
				if (!CGarages::IsModelIndexADoor(m_pDoor2->GetModelIndex()))
					bNeedToFindDoorEntities = true;
			}
		} else {
			int32 index = CPools::GetObjectPool()->GetEntryIndex((CObject *)m_pDoor2);
			if (CPools::GetObjectPool()->GetIsFree(index))
				bNeedToFindDoorEntities = true;
			else {
				if (m_bDoor2PoolIndex != (CPools::GetObjectPool()->GetIndex((CObject *)m_pDoor2) & 0x7F))
					bNeedToFindDoorEntities = true;
				if (!CGarages::IsModelIndexADoor(m_pDoor2->GetModelIndex()))
					bNeedToFindDoorEntities = true;
			}
		}
	}
	if (bNeedToFindDoorEntities)
		FindDoorsEntities();
}

bool
CGarage::HasCraigCollectedThisCar(int32 mi)
{
	uint32 index, count;
	if (m_eGarageType == GARAGE_COLLECTCARS_1) {
		index = 0;
		count = TOTAL_COLLECTCARS_CARS;
	} else
		count = 0;
	for (uint32 i = 0; i < count; i++) {
		if (gaCarsToCollectInCraigsGarages[index][i] == mi) {
			int32 mask = 1 << i;
			if (CGarages::CarTypesCollected[index] & mask)
				return false;
			return true;
		}
	}
	return false;
}

bool
CGarage::MarkThisCarAsCollectedForCraig(int32 mi)
{
	uint32 index, count;
	if (m_eGarageType == GARAGE_COLLECTCARS_1) {
		index = 0;
		count = TOTAL_COLLECTCARS_CARS;
	} else
		count = 0;
	for (uint32 i = 0; i < count; i++) {
		if (gaCarsToCollectInCraigsGarages[index][i] == mi) {
			CGarages::CarTypesCollected[index] |= 1 << i;
			for (uint32 j = 0; j < count; j++) {
				int32 mask = 1 << j;
				if ((CGarages::CarTypesCollected[index] & mask) == 0)
					return false;
			}
			return true;
		}
	}
	return false;
}

void
CGarage::OpenThisGarage()
{
	if (m_eGarageState == GS_FULLYCLOSED || m_eGarageState == GS_CLOSING || m_eGarageState == GS_CLOSEDCONTAINSCAR)
		m_eGarageState = GS_OPENING;
}

void
CGarage::CloseThisGarage()
{
	if (m_eGarageState == GS_OPENED || m_eGarageState == GS_OPENING)
		m_eGarageState = GS_CLOSING;
}

float
CGarage::CalcDistToGarageRectangleSquared(float X, float Y)
{
	float distX, distY;
	if (X < m_fInfX)
		distX = X - m_fInfX;
	else if (X > m_fSupX)
		distX = X - m_fSupX;
	else
		distX = 0.0f;
	if (Y < m_fInfY)
		distY = Y - m_fInfY;
	else if (Y > m_fSupY)
		distY = Y - m_fSupY;
	else
		distY = 0.0f;
	return SQR(distX) + SQR(distY);
}

float
CGarage::CalcSmallestDistToGarageDoorSquared(float X, float Y)
{
	float dist1 = 10000000.0f;
	float dist2 = 10000000.0f;
	float dist3 = 10000000.0f;
	if (m_pDoor1)
		dist1 = SQR(m_fDoor1X - X) + SQR(m_fDoor1Y - Y);
	if (m_pDoor2)
		dist2 = SQR(m_fDoor2X - X) + SQR(m_fDoor2Y - Y);
	if (!m_pDoor1 && !m_pDoor2) { // new in LCS: without doors the middle of the garage counts
		CVector centre;
		centre = CVector(m_vecCorner1.x + m_vDir1.x * 0.5f + m_vDir2.x * 0.5f,
			m_vecCorner1.y + m_vDir1.y * 0.5f + m_vDir2.y * 0.5f, m_vecCorner1.z);
		dist3 = SQR(centre.x - X) + SQR(centre.y - Y);
		dist3 *= 0.5f;
	}
	return MinF(dist3, MinF(dist2, dist1));
}

void
CGarage::FindDoorsEntities()
{
	m_pDoor1 = nil;
	m_pDoor2 = nil;
	int xstart = Max(GetSectorIndexX(GARAGE_CENTER_X - 100.0f), 0);
	int ystart = Max(GetSectorIndexY(GARAGE_CENTER_Y - 100.0f), 0);
	int xend = Min(GetSectorIndexX(GARAGE_CENTER_X + 100.0f), NUMSECTORS_X - 1);
	int yend = Min(GetSectorIndexY(GARAGE_CENTER_Y + 100.0f), NUMSECTORS_Y - 1);

	CWorld::AdvanceCurrentScanCode();

	for (int y = ystart; y <= yend; y++) {
		for (int x = xstart; x <= xend; x++) {
			CSector *s = CWorld::GetSector(x, y);
			FindDoorsEntitiesSectorList(s->m_lists[ENTITYLIST_OBJECTS], false);
			FindDoorsEntitiesSectorList(s->m_lists[ENTITYLIST_OBJECTS_OVERLAP], false);
			FindDoorsEntitiesSectorList(s->m_lists[ENTITYLIST_DUMMIES], true);
			FindDoorsEntitiesSectorList(s->m_lists[ENTITYLIST_DUMMIES_OVERLAP], true);
		}
	}
	if (m_pDoor2 && m_pDoor1) {
		float distX1 = m_pDoor1->GetPosition().x - GARAGE_CENTER_X;
		float distY1 = m_pDoor1->GetPosition().y - GARAGE_CENTER_Y;
		float distX2 = m_pDoor2->GetPosition().x - GARAGE_CENTER_X;
		float distY2 = m_pDoor2->GetPosition().y - GARAGE_CENTER_Y;
		if (distX1 * distX2 + distY1 * distY2 > 0.0f) {
			if (SQR(distX1) + SQR(distY1) < SQR(distX2) + SQR(distY2)) {
				m_pDoor2 = nil;
			} else {
				m_pDoor1 = m_pDoor2;
				m_bDoor1IsDummy = m_bDoor2IsDummy;
				m_pDoor2 = nil;
			}
			m_bDoor2IsDummy = false;
		}
	}
	if (m_pDoor1)
		m_pDoor1->SetUsesCollision(true);
	if (m_pDoor2)
		m_pDoor2->SetUsesCollision(true);
}

void
CGarage::FindDoorsEntitiesSectorList(CPtrList &list, bool dummy)
{
	CPtrNode *node = list.first;
	while (node) {
		CEntity *pEntity = (CEntity *)node->item;
		node = node->next;
		if (pEntity->m_scanCode == CWorld::GetCurrentScanCode())
			continue;
		pEntity->m_scanCode = CWorld::GetCurrentScanCode();
		if (!pEntity || !CGarages::IsModelIndexADoor(pEntity->GetModelIndex()))
			continue;
		bool bNear = false;
		if (__builtin_fabsf(pEntity->GetPosition().x - GARAGE_CENTER_X) < 20.0f &&
			__builtin_fabsf(pEntity->GetPosition().y - GARAGE_CENTER_Y) < 20.0f)
			bNear = true;
		if (!bNear)
			continue;
		if (!m_pDoor1) {
			m_pDoor1 = pEntity;
			m_bDoor1IsDummy = dummy;
			if (dummy)
				m_bDoor1PoolIndex = CPools::GetDummyPool()->GetIndex((CDummy *)pEntity) & 0x7F;
			else
				m_bDoor1PoolIndex = CPools::GetObjectPool()->GetIndex((CObject *)pEntity) & 0x7F;
		} else {
			m_pDoor2 = pEntity;
			m_bDoor2IsDummy = dummy;
			if (dummy)
				m_bDoor2PoolIndex = CPools::GetDummyPool()->GetIndex((CDummy *)pEntity) & 0x7F;
			else
				m_bDoor2PoolIndex = CPools::GetObjectPool()->GetIndex((CObject *)pEntity) & 0x7F;
		}
	}
}

void
CGarage::StoreAndRemoveCarsForThisHideOut(CStoredCar *aCars, int32 nMax)
{
	int index = NUM_GARAGE_STORED_CARS - 1;
	CStoredCar *car = &aCars[index];
	for (; index >= 0; index--, car--)
		car->Init();
	index = 0;
	CVehiclePool *pool = CPools::GetVehiclePool();
	int i = pool->GetSize();
	while (i--) {
		CVehicle *pVehicle = pool->GetSlot(i);
		if (pVehicle && IsPointInsideGarage(pVehicle->GetPosition())) {
			if (pVehicle->VehicleCreatedBy == MISSION_VEHICLE && !pVehicle->bIsReward)
				continue;
			bool bStore = index < Min(nMax, (int32)NUM_GARAGE_STORED_CARS) &&
				!EntityHasASphereWayOutsideGarage(pVehicle, 1.0f) && pVehicle->GetStatus() != STATUS_WRECKED;
			if (bStore)
				aCars[index++].StoreCar(pVehicle);
			CWorld::Players[CWorld::PlayerInFocus].CancelPlayerEnteringCars(pVehicle);
			CWorld::Remove(pVehicle);
			delete pVehicle;
		}
	}
	for (; index < NUM_GARAGE_STORED_CARS; index++)
		aCars[index].Init();
}

bool
CGarage::RestoreCarsForThisHideOut(CStoredCar *aCars)
{
	int i;
	for (i = 0; i < NUM_GARAGE_STORED_CARS; i++) {
		if (aCars[i].HasCar()) {
			CVehicle *pVehicle = aCars[i].RestoreCar();
			if (pVehicle) {
				CWorld::Add(pVehicle);
				aCars[i].Init();
			}
		}
	}
	for (i = 0; i < NUM_GARAGE_STORED_CARS; i++) {
		if (aCars[i].HasCar())
			return false;
	}
	return true;
}

void
CGarage::TidyUpGarage()
{
	CVehiclePool *pool = CPools::GetVehiclePool();
	for (int i = pool->GetSize() - 1; i; i--) {
		CVehicle *pVehicle = pool->GetSlot(i);
		if (pVehicle &&
			(pVehicle->m_vehType == VEHICLE_TYPE_CAR || pVehicle->m_vehType == VEHICLE_TYPE_BIKE ||
				pVehicle->m_vehType == VEHICLE_TYPE_QUAD || pVehicle->m_vehType == VEHICLE_TYPE_BICYCLE)) {
			if (IsPointInsideGarage(pVehicle->GetPosition())) {
				if (pVehicle->GetStatus() == STATUS_WRECKED || pVehicle->uz < 0.5f) {
					CWorld::Remove(pVehicle);
					delete pVehicle;
				}
			}
		}
	}
}

void
CGarage::TidyUpGarageClose()
{
	CVehiclePool *pool = CPools::GetVehiclePool();
	for (int i = pool->GetSize() - 1; i; i--) {
		CVehicle *pVehicle = pool->GetSlot(i);
		if (!pVehicle)
			continue;
		if (!pVehicle->IsCar() && pVehicle->m_vehType != VEHICLE_TYPE_BIKE &&
			pVehicle->m_vehType != VEHICLE_TYPE_QUAD && pVehicle->m_vehType != VEHICLE_TYPE_BICYCLE)
			continue;
		if (pVehicle->GetStatus() != STATUS_WRECKED || !IsEntityTouching3D(pVehicle))
			continue;
		bool bRemove = false;
		if (m_eGarageState == GS_FULLYCLOSED)
			bRemove = true;
		else {
			CColModel *pColModel = pVehicle->GetColModel();
			for (int j = 0; j < pColModel->numSpheres; j++) {
				CVector pos;
				pos = *pVehicle * CVector(pColModel->GetSphere(j).center);
				if (!IsPointInsideGarage(pos, pColModel->GetSphere(j).radius))
					bRemove = true;
			}
		}
		if (bRemove) {
			CWorld::Remove(pVehicle);
			delete pVehicle;
		}
	}
}

void
CGarage::PlayerArrestedOrDied()
{
	switch (m_eGarageType) {
	case GARAGE_BOMBSHOP1:
	case GARAGE_BOMBSHOP2:
	case GARAGE_BOMBSHOP3:
	case GARAGE_RESPRAY:
	case GARAGE_CRUSHER:
		switch (m_eGarageState) {
		case GS_FULLYCLOSED:
		case GS_CLOSING:
		case GS_OPENING: m_eGarageState = GS_OPENING; break;
		case GS_OPENED: break;
		}
		break;
	case GARAGE_MISSION:
	case GARAGE_COLLECTCARS_1:
	case GARAGE_COLLECTCARS_2:
	case GARAGE_COLLECTCARS_3:
	case GARAGE_FORCARTOCOMEOUTOF:
	case GARAGE_60SECONDS:
	case GARAGE_MISSION_KEEPCAR:
	case GARAGE_FOR_SCRIPT_TO_OPEN:
	case GARAGE_HIDEOUT_ONE:
	case GARAGE_HIDEOUT_TWO:
	case GARAGE_HIDEOUT_THREE:
	case GARAGE_FOR_SCRIPT_TO_OPEN_AND_CLOSE:
	case GARAGE_KEEPS_OPENING_FOR_SPECIFIC_CAR:
	case GARAGE_MISSION_KEEPCAR_REMAINCLOSED:
	case GARAGE_COLLECTCARS_4:
	case GARAGE_FOR_SCRIPT_TO_OPEN_FOR_CAR:
	case GARAGE_HIDEOUT_FOUR:
	case GARAGE_HIDEOUT_FIVE:
	case GARAGE_HIDEOUT_SIX:
	case GARAGE_HIDEOUT_SEVEN:
	case GARAGE_HIDEOUT_EIGHT:
	case GARAGE_HIDEOUT_NINE:
	case GARAGE_HIDEOUT_TEN:
	case GARAGE_HIDEOUT_ELEVEN:
	case GARAGE_HIDEOUT_TWELVE:
		switch (m_eGarageState) {
		case GS_FULLYCLOSED: break;
		case GS_OPENED:
		case GS_CLOSING:
		case GS_OPENING: m_eGarageState = GS_CLOSING; break;
		}
		break;
	}
}

void
CGarage::CenterCarInGarage(CVehicle *pVehicle)
{
	if (IsAnyOtherCarTouchingGarage(FindPlayerVehicle()))
		return;
	if (IsAnyOtherPedTouchingGarage(FindPlayerPed()))
		return;
	CVector centre, offset;
	CVector pos = pVehicle->GetPosition();
	centre = CVector(GARAGE_CENTER_X, GARAGE_CENTER_Y, pos.z);
	offset = centre - pos;
	float distance = offset.Magnitude();
	if (distance < RESPRAY_CENTERING_COEFFICIENT) {
		pVehicle->px = centre.x;
		pVehicle->py = centre.y;
	} else {
		pVehicle->px += offset.x * (RESPRAY_CENTERING_COEFFICIENT / distance);
		pVehicle->py += offset.y * (RESPRAY_CENTERING_COEFFICIENT / distance);
	}
	if (!IsEntityEntirelyInside3D(pVehicle, 0.3f))
		pVehicle->SetTranslateOnly(pos);
}

bool
CGarage::IsPointInsideGarage(CVector pos)
{
	if (pos.z < m_vecCorner1.z)
		return false;
	if (pos.z > m_fSupZ)
		return false;
	float x = pos.x - m_vecCorner1.x;
	float y = pos.y - m_vecCorner1.y;
	float dot = x * m_vDir1.x + y * m_vDir1.y;
	if (dot < 0.0f)
		return false;
	if (dot > m_fDir1Len)
		return false;
	dot = x * m_vDir2.x + y * m_vDir2.y;
	if (dot < 0.0f)
		return false;
	if (dot > m_fDir2Len)
		return false;
	return true;
}

bool
CGarage::IsPointInsideGarage(CVector pos, float fMargin)
{
	if (pos.z < m_vecCorner1.z - fMargin)
		return false;
	if (pos.z > m_fSupZ + fMargin)
		return false;
	float x = pos.x - m_vecCorner1.x;
	float y = pos.y - m_vecCorner1.y;
	float dot = x * m_vDir1.x + y * m_vDir1.y;
	if (dot < -fMargin)
		return false;
	if (dot > m_fDir1Len + fMargin)
		return false;
	dot = x * m_vDir2.x + y * m_vDir2.y;
	if (dot < -fMargin)
		return false;
	if (dot > m_fDir2Len + fMargin)
		return false;
	return true;
}

int32
CGarage::FindMaxNumStoredCarsForGarage()
{
	int32 num = m_nMaxStoredCars;
	if (num >= NUM_GARAGE_STORED_CARS)
		num = NUM_GARAGE_STORED_CARS;
	return num;
}

void
CStoredCar::StoreCar(CVehicle *pVehicle)
{
	m_nModelIndex = pVehicle->GetModelIndex();
	m_fPosX = pVehicle->GetPosition().x;
	m_fPosY = pVehicle->GetPosition().y;
	m_fPosZ = pVehicle->GetPosition().z;
	m_fAngleX = pVehicle->GetForward().x;
	m_fAngleY = pVehicle->GetForward().y;
	m_fAngleZ = pVehicle->GetForward().z;
	m_nPrimaryColor = pVehicle->m_currentColour1;
	m_nSecondaryColor = pVehicle->m_currentColour2;
	m_nRadioStation = pVehicle->m_nRadioStation;
	m_nVariationA = pVehicle->m_aExtras[0];
	m_nVariationB = pVehicle->m_aExtras[1];
	m_fTraction = 1.0f;
	m_nFlags = 0;
	if (pVehicle->bIsReward)
		m_nFlags = FLAG_IS_REWARD;
	if (pVehicle->bBulletProof == true)
		m_nFlags |= FLAG_BULLETPROOF;
	if (pVehicle->bFireProof == true)
		m_nFlags |= FLAG_FIREPROOF;
	if (pVehicle->bExplosionProof == true)
		m_nFlags |= FLAG_EXPLOSIONPROOF;
	if (pVehicle->bCollisionProof == true)
		m_nFlags |= FLAG_COLLISIONPROOF;
	if (pVehicle->bMeleeProof == true)
		m_nFlags |= FLAG_MELEEPROOF;
	if (pVehicle->bTyresDontBurst)
		m_nFlags |= FLAG_TYRESDONTBURST;
	if (pVehicle->bTakeLessDamage)
		m_nFlags |= FLAG_TAKELESSDAMAGE;
	if (pVehicle->bIsHeavy)
		m_nFlags |= FLAG_HEAVY;
	if (pVehicle->m_vehType == VEHICLE_TYPE_CAR) {
		if (pVehicle->bFixedColour)
			m_nFlags |= FLAG_FIXEDCOLOUR;
		if (((CAutomobile *)pVehicle)->bNotDamagedUpsideDown)
			m_nFlags |= FLAG_NOTDAMAGEDUPSIDEDOWN;
		if (((CAutomobile *)pVehicle)->m_bombType)
			m_nFlags |= ((CAutomobile *)pVehicle)->m_bombType << 10;
		m_fTraction = ((CAutomobile *)pVehicle)->m_fTraction;
	} else if (pVehicle->m_vehType == VEHICLE_TYPE_BIKE) {
		if (pVehicle->bFixedColour)
			m_nFlags |= FLAG_FIXEDCOLOUR;
		m_fTraction = ((CBike *)pVehicle)->m_fTraction;
	} else if (pVehicle->m_vehType == VEHICLE_TYPE_QUAD) {
		if (pVehicle->bFixedColour)
			m_nFlags |= FLAG_FIXEDCOLOUR;
		if (((CAutomobile *)pVehicle)->bNotDamagedUpsideDown)
			m_nFlags |= FLAG_NOTDAMAGEDUPSIDEDOWN;
		if (((CAutomobile *)pVehicle)->m_bombType)
			m_nFlags |= ((CAutomobile *)pVehicle)->m_bombType << 10;
		m_fTraction = ((CAutomobile *)pVehicle)->m_fTraction;
	} else if (pVehicle->m_vehType == VEHICLE_TYPE_BICYCLE) {
		if (pVehicle->bFixedColour)
			m_nFlags |= FLAG_FIXEDCOLOUR;
		m_fTraction = ((CBike *)pVehicle)->m_fTraction;
	}
}

CVehicle *
CStoredCar::RestoreCar()
{
	CStreaming::RequestModel(m_nModelIndex, STREAMFLAGS_DEPENDENCY, "Stored Car");
	uint8 createdBy = RANDOM_VEHICLE;
	if (m_nFlags & FLAG_IS_REWARD)
		createdBy = MISSION_VEHICLE;
	if (CStreaming::HasModelLoaded(m_nModelIndex)) {
		CVehicleModelInfo::SetComponentsToUse(m_nVariationA, m_nVariationB);
		CVehicle *pVehicle;
		if (CModelInfo::IsBikeModel(m_nModelIndex)) {
			pVehicle = new CBike(m_nModelIndex, createdBy);
			((CBike *)pVehicle)->bIsStanding = true;
		} else if (CModelInfo::IsBoatModel(m_nModelIndex))
			pVehicle = new CBoat(m_nModelIndex, createdBy);
		else if (CModelInfo::IsCarModel(m_nModelIndex))
			pVehicle = new CAutomobile(m_nModelIndex, createdBy);
		else if (CModelInfo::IsBicycleModel(m_nModelIndex)) {
			pVehicle = new CBicycle(m_nModelIndex, createdBy);
			((CBicycle *)pVehicle)->bIsStanding = true;
		} else if (CModelInfo::IsQuadModel(m_nModelIndex))
			pVehicle = new CQuad(m_nModelIndex, createdBy);
		else if (CModelInfo::IsHeliModel(m_nModelIndex))
			pVehicle = new CHeli(m_nModelIndex, createdBy);
		else if (CModelInfo::IsPlaneModel(m_nModelIndex))
			pVehicle = new CAirplane(m_nModelIndex, createdBy);
		else
			pVehicle = new CAutomobile(m_nModelIndex, createdBy);
		pVehicle->SetPosition(m_fPosX, m_fPosY, m_fPosZ);
		pVehicle->SetStatus(STATUS_ABANDONED);
		pVehicle->fx = m_fAngleX;
		pVehicle->fy = m_fAngleY;
		pVehicle->fz = m_fAngleZ;
		pVehicle->rx = m_fAngleY;
		pVehicle->ry = -m_fAngleX;
		pVehicle->rz = 0.0f;
		pVehicle->ux = 0.0f;
		pVehicle->uy = 0.0f;
		pVehicle->uz = 1.0f;
		pVehicle->SetDriverPointer(nil);
		pVehicle->m_currentColour1 = m_nPrimaryColor;
		pVehicle->m_currentColour2 = m_nSecondaryColor;
		pVehicle->m_nRadioStation = m_nRadioStation;
		pVehicle->bFreebies = false;
		pVehicle->bHasBeenOwnedByPlayer = true;
		pVehicle->m_nDoorLock = CARLOCK_UNLOCKED;
		if (m_nFlags & FLAG_IS_REWARD)
			pVehicle->bIsReward = true;
		if (m_nFlags & FLAG_BULLETPROOF)
			pVehicle->bBulletProof = true;
		if (m_nFlags & FLAG_FIREPROOF)
			pVehicle->bFireProof = true;
		if (m_nFlags & FLAG_EXPLOSIONPROOF)
			pVehicle->bExplosionProof = true;
		if (m_nFlags & FLAG_COLLISIONPROOF)
			pVehicle->bCollisionProof = true;
		if (m_nFlags & FLAG_MELEEPROOF)
			pVehicle->bMeleeProof = true;
		if (m_nFlags & FLAG_TYRESDONTBURST)
			pVehicle->bTyresDontBurst = true;
		if (m_nFlags & FLAG_TAKELESSDAMAGE)
			pVehicle->bTakeLessDamage = true;
		if (m_nFlags & FLAG_HEAVY) {
			pVehicle->bIsHeavy = true;
			pVehicle->m_fMass = pVehicle->pHandling->GetMass() * 3.0f;
			pVehicle->m_fTurnMass = pVehicle->pHandling->GetTurnMass() * 5.0f;
		} else {
			pVehicle->bIsHeavy = false;
			pVehicle->m_fMass = pVehicle->pHandling->GetMass();
			pVehicle->m_fTurnMass = pVehicle->pHandling->GetTurnMass();
		}
		if (pVehicle->m_vehType == VEHICLE_TYPE_CAR) {
			if (m_nFlags & FLAG_FIXEDCOLOUR)
				pVehicle->bFixedColour = true;
			if (m_nFlags & FLAG_NOTDAMAGEDUPSIDEDOWN)
				((CAutomobile *)pVehicle)->bNotDamagedUpsideDown = true;
			if (m_nFlags & FLAG_BOMB)
				((CAutomobile *)pVehicle)->m_bombType = (m_nFlags & FLAG_BOMB) >> 10;
			((CAutomobile *)pVehicle)->m_fTraction = m_fTraction;
		} else if (pVehicle->m_vehType == VEHICLE_TYPE_BIKE) {
			if (m_nFlags & FLAG_FIXEDCOLOUR)
				pVehicle->bFixedColour = true;
			((CBike *)pVehicle)->m_fTraction = m_fTraction;
		} else if (pVehicle->m_vehType == VEHICLE_TYPE_QUAD) {
			if (m_nFlags & FLAG_FIXEDCOLOUR)
				pVehicle->bFixedColour = true;
			if (m_nFlags & FLAG_NOTDAMAGEDUPSIDEDOWN)
				((CAutomobile *)pVehicle)->bNotDamagedUpsideDown = true;
			if (m_nFlags & FLAG_BOMB)
				((CAutomobile *)pVehicle)->m_bombType = (m_nFlags & FLAG_BOMB) >> 10;
			((CAutomobile *)pVehicle)->m_fTraction = m_fTraction;
		} else if (pVehicle->m_vehType == VEHICLE_TYPE_BICYCLE) {
			if (m_nFlags & FLAG_FIXEDCOLOUR)
				pVehicle->bFixedColour = true;
			((CBike *)pVehicle)->m_fTraction = m_fTraction;
		}
		return pVehicle;
	}
	return nil;
}
