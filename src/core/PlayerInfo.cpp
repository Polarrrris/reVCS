// CPlayerInfo and the functions that find the player
#include "playerinfo.h"
#include "world.h"
#include "camera.h"
#include "game.h"
#include "pad.h"
#include "darkel.h"
#include "general.h"
#include "timer.h"
#include "text.h"
#include "hud.h"
#include "stats.h"
#include "fire.h"
#include "explosion.h"
#include "projectileinfo.h"
#include "ZoneCull.h"
#include "renderer.h"
#include "streaming.h"
#include "pathfind.h"
#include "carctrl.h"
#include "modelinfo.h"
#include "darkel.h"
#include "netped.h"
#include "weaponeffects.h"
class CMessages {
public:
	static void AddBigMessage(uint16 *text, uint32 time, uint16 style);
};
class CCranes {
public:
	static bool IsThisCarBeingCarriedByAnyCrane(CVehicle *car);
};
class CRemote {
public:
	static void TakeRemoteControlledCarFromPlayer(bool blowUp);
};
class CGameLogic {
public:
	static CVehicle *pShortCutTaxi;
};

void
CPlayerInfo::Clear()
{
	m_pPed = nil;
	m_pRemoteVehicle = nil;
	if (m_pVehicleEx) {
		m_pVehicleEx->bUsingSpecialColModel = false;
		m_pVehicleEx = nil;
	}
	m_nVisibleMoney = 0;
	m_nMoney = m_nVisibleMoney;
	m_WBState = WBSTATE_PLAYING;
	m_nWBTime = 0;
	m_nCarTransferTimer = 0;
	m_nTrafficMultiplier = 0;
	m_fRoadDensity = 1.0f;
	m_bInRemoteMode = false;
	m_bBlowUpRemoteCar = false;
	m_bFadeAfterRemoteCar = false;
	m_bUnusedTaxiThing = false;
	m_nUnusedTaxiTimer = 0;
	m_nTimeLastHealthLoss = 0;
	m_nTimeLastArmourLoss = 0;
	m_nNextSexFrequencyUpdateTime = 0;
	m_nNextSexMoneyUpdateTime = 0;
	m_nSexFrequency = 0;
	m_pHooker = nil;
	m_nTimeTankShotGun = 0;
	unk_108 = 0;
	m_nUpsideDownCounter = 0;
	m_nTimeCarSpentOnTwoWheels = 0;
	m_nDistanceCarTravelledOnTwoWheels = 0;
	m_nTimeNotFullyOnGround = 0;
	m_nTimeSpentOnWheelie = 0;
	m_nDistanceTravelledOnWheelie = 0.0f;
	m_nTimeSpentOnStoppie = 0;
	m_nDistanceTravelledOnStoppie = 0.0f;
	m_nCancelWheelStuntTimer = 0;
	m_nLastTimeCarSpentOnTwoWheels = 0;
	m_nLastDistanceCarTravelledOnTwoWheels = 0;
	m_nLastTimeSpentOnWheelie = 0;
	m_nLastDistanceTravelledOnWheelie = 0;
	m_nLastTimeSpentOnStoppie = 0;
	m_nLastDistanceTravelledOnStoppie = 0;
	m_bInfiniteSprint = false;
	m_bFastReload = false;
	m_bFireproof = false;
	m_nMaxHealth = m_nMaxArmour = 100;
	m_bInfiniteOxygen = 0;
	m_bGetOutOfJailFree = false;
	m_bGetOutOfHospitalFree = false;
	m_bDriveByAllowed = true;
	m_nPreviousTimeRewardedForExplosion = 0;
	m_nExplosionsSinceLastReward = 0;
	m_nHavocLevel = 0;
	m_fMediaAttention = 0.0f;
	m_nCurrentBustedAudio = 20;
	m_nBustedAudioStatus = 0;
	m_nMultiplayerMissionCash = 0;
}

static inline bool
HasRemoteVehicle(const CPlayerInfo *player)
{
	if (player->m_pRemoteVehicle)
		return true;
	return false;
}

void
CPlayerInfo::Process()
{
	// Unused taxi feature. Gives you a dollar for every second with a passenger. Can be toggled via 0x29A opcode.
	bool startTaxiTimer = true;
	if (m_bUnusedTaxiThing && m_pPed->InVehicle()) {
		if ((m_pPed->m_pMyVehicle->GetModelIndex() == MI_TAXI || m_pPed->m_pMyVehicle->GetModelIndex() == MI_CABBIE ||
				m_pPed->m_pMyVehicle->GetModelIndex() == MI_BORGNINE) &&
			m_pPed->m_pMyVehicle->pDriver == m_pPed && m_pPed->m_pMyVehicle->GetNumPassengers() > 0) {
			for (uint32 timePassed = CTimer::GetTimeInMilliseconds() - m_nUnusedTaxiTimer; timePassed >= 1000;
				m_nUnusedTaxiTimer += 1000) {
				timePassed -= 1000;
				++m_nMoney;
			}
			startTaxiTimer = false;
		}
	}
	if (startTaxiTimer)
		m_nUnusedTaxiTimer = CTimer::GetTimeInMilliseconds();

	if (!m_pPed->InVehicle() || !m_pPed->m_pMyVehicle) {
		m_nTimeCarSpentOnTwoWheels = 0;
		m_nTimeNotFullyOnGround = 0;
		m_nTimeSpentOnWheelie = 0;
		m_nTimeSpentOnStoppie = 0;
		m_nCancelWheelStuntTimer = 0;
	} else if (m_pPed->m_pMyVehicle->m_vehType == VEHICLE_TYPE_CAR) {
		CAutomobile *car = (CAutomobile *)m_pPed->m_pMyVehicle;

		if (car->m_nWheelsOnGround < 3)
			m_nTimeNotFullyOnGround += CTimer::GetTimeStepInMilliseconds();
		else
			m_nTimeNotFullyOnGround = 0;

		if (car->m_aSuspensionSpringRatioPrev[2] == 1.0f && car->m_aSuspensionSpringRatioPrev[3] == 1.0f) {
			if (car->m_aSuspensionSpringRatioPrev[0] < 1.0f && car->m_aSuspensionSpringRatioPrev[1] < 1.0f &&
				car->m_fDamageImpulse == 0.0f) {
				m_nTimeCarSpentOnTwoWheels += CTimer::GetTimeStepInMilliseconds();
				m_nDistanceCarTravelledOnTwoWheels += car->m_fDistanceTravelled;
				m_nCancelWheelStuntTimer =
					MaxF(m_nCancelWheelStuntTimer - CTimer::GetTimeStepInMilliseconds() * 0.5f, 0.0f);

			} else {
				if (m_nTimeCarSpentOnTwoWheels != 0 && m_nCancelWheelStuntTimer < 500) {
					m_nCancelWheelStuntTimer += CTimer::GetTimeStepInMilliseconds();
				} else {
					if (m_nTimeCarSpentOnTwoWheels >= 2000) {
						m_nLastTimeCarSpentOnTwoWheels = m_nTimeCarSpentOnTwoWheels;
						m_nLastDistanceCarTravelledOnTwoWheels = m_nDistanceCarTravelledOnTwoWheels;
						if (CStats::Longest2Wheel < (int32)(m_nTimeCarSpentOnTwoWheels / 1000))
							CStats::Longest2Wheel = m_nTimeCarSpentOnTwoWheels / 1000;
						if (CStats::Longest2WheelDist < m_nDistanceCarTravelledOnTwoWheels)
							CStats::Longest2WheelDist = m_nDistanceCarTravelledOnTwoWheels;
					}
					m_nTimeCarSpentOnTwoWheels = 0;
					m_nDistanceCarTravelledOnTwoWheels = 0;
					m_nCancelWheelStuntTimer = 0;
				}
			}
		} else if (car->m_aSuspensionSpringRatioPrev[0] == 1.0f && car->m_aSuspensionSpringRatioPrev[1] == 1.0f) {
			if (car->m_aSuspensionSpringRatioPrev[1] < 1.0f && car->m_aSuspensionSpringRatioPrev[3] < 1.0f &&
				0.0f == car->m_fDamageImpulse) {
				m_nTimeCarSpentOnTwoWheels += CTimer::GetTimeStepInMilliseconds();
				m_nDistanceCarTravelledOnTwoWheels += car->m_fDistanceTravelled;
				m_nCancelWheelStuntTimer =
					MaxF(m_nCancelWheelStuntTimer - CTimer::GetTimeStepInMilliseconds() * 0.2f, 0.0f);

			} else if (m_nTimeCarSpentOnTwoWheels != 0 && m_nCancelWheelStuntTimer < 500) {
				m_nCancelWheelStuntTimer += CTimer::GetTimeStepInMilliseconds();

			} else {
				if (m_nTimeCarSpentOnTwoWheels >= 2000) {
					m_nLastTimeCarSpentOnTwoWheels = m_nTimeCarSpentOnTwoWheels;
					m_nLastDistanceCarTravelledOnTwoWheels = m_nDistanceCarTravelledOnTwoWheels;
					if (CStats::Longest2Wheel < (int32)(m_nTimeCarSpentOnTwoWheels / 1000))
						CStats::Longest2Wheel = m_nTimeCarSpentOnTwoWheels / 1000;
					if (CStats::Longest2WheelDist < m_nDistanceCarTravelledOnTwoWheels)
						CStats::Longest2WheelDist = m_nDistanceCarTravelledOnTwoWheels;
				}
				m_nTimeCarSpentOnTwoWheels = 0;
				m_nDistanceCarTravelledOnTwoWheels = 0;
				m_nCancelWheelStuntTimer = 0;
			}
		} else if (m_nTimeCarSpentOnTwoWheels != 0) {
			if (m_nTimeCarSpentOnTwoWheels >= 2000) {
				m_nLastTimeCarSpentOnTwoWheels = m_nTimeCarSpentOnTwoWheels;
				m_nLastDistanceCarTravelledOnTwoWheels = m_nDistanceCarTravelledOnTwoWheels;
				if (CStats::Longest2Wheel < (int32)(m_nTimeCarSpentOnTwoWheels / 1000))
					CStats::Longest2Wheel = m_nTimeCarSpentOnTwoWheels / 1000;
				if (CStats::Longest2WheelDist < m_nDistanceCarTravelledOnTwoWheels)
					CStats::Longest2WheelDist = m_nDistanceCarTravelledOnTwoWheels;
			}
			m_nTimeCarSpentOnTwoWheels = 0;
			m_nDistanceCarTravelledOnTwoWheels = 0;
			m_nCancelWheelStuntTimer = 0;
		}
		m_nTimeSpentOnWheelie = 0;
		m_nTimeSpentOnStoppie = 0;
	} else if (m_pPed->m_pMyVehicle->m_vehType == VEHICLE_TYPE_BIKE ||
		m_pPed->m_pMyVehicle->m_vehType == VEHICLE_TYPE_BICYCLE) {
		CBike *bike = (CBike *)m_pPed->m_pMyVehicle;
		if (bike->m_aSuspensionSpringRatioPrev[0] == 1.0f && bike->m_aSuspensionSpringRatioPrev[1] == 1.0f) {
			if (bike->m_aSuspensionSpringRatioPrev[2] < 1.0f ||
				(bike->m_aSuspensionSpringRatioPrev[3] < 1.0f && 0.0f == bike->m_fDamageImpulse)) {
				m_nTimeSpentOnWheelie += CTimer::GetTimeStepInMilliseconds();
				m_nDistanceTravelledOnWheelie += bike->m_fDistanceTravelled;
				m_nCancelWheelStuntTimer =
					MaxF(m_nCancelWheelStuntTimer - CTimer::GetTimeStepInMilliseconds() * 0.2f, 0.0f);

			} else {
				if (m_nTimeSpentOnWheelie != 0 && m_nCancelWheelStuntTimer < 500) {
					m_nCancelWheelStuntTimer += CTimer::GetTimeStepInMilliseconds();
				} else {
					if (m_nTimeSpentOnWheelie >= 3000.0f) {
						m_nLastTimeSpentOnWheelie = m_nTimeSpentOnWheelie;
						m_nLastDistanceTravelledOnWheelie = m_nDistanceTravelledOnWheelie;
						if (CStats::LongestWheelie < (int32)(m_nTimeSpentOnWheelie / 1000))
							CStats::LongestWheelie = m_nTimeSpentOnWheelie / 1000;
						if (CStats::LongestWheelieDist < m_nDistanceTravelledOnWheelie)
							CStats::LongestWheelieDist = m_nDistanceTravelledOnWheelie;
					}
					m_nTimeSpentOnWheelie = 0;
					m_nDistanceTravelledOnWheelie = 0;
					m_nCancelWheelStuntTimer = 0;
				}
			}
		} else if (m_nTimeSpentOnWheelie != 0) {
			if (m_nTimeSpentOnWheelie >= 3000.0f) {
				m_nLastTimeSpentOnWheelie = m_nTimeSpentOnWheelie;
				m_nLastDistanceTravelledOnWheelie = m_nDistanceTravelledOnWheelie;
				if (CStats::LongestWheelie < (int32)(m_nTimeSpentOnWheelie / 1000))
					CStats::LongestWheelie = m_nTimeSpentOnWheelie / 1000;
				if (CStats::LongestWheelieDist < m_nDistanceTravelledOnWheelie)
					CStats::LongestWheelieDist = m_nDistanceTravelledOnWheelie;
			}
			m_nTimeSpentOnWheelie = 0;
			m_nDistanceTravelledOnWheelie = 0;
			m_nCancelWheelStuntTimer = 0;

		} else if (bike->m_aSuspensionSpringRatioPrev[2] == 1.0f && bike->m_aSuspensionSpringRatioPrev[3] == 1.0f &&
			0.0f == bike->m_fDamageImpulse) {
			m_nTimeSpentOnStoppie += CTimer::GetTimeStepInMilliseconds();
			m_nDistanceTravelledOnStoppie += bike->m_fDistanceTravelled;
			m_nCancelWheelStuntTimer =
				MaxF(m_nCancelWheelStuntTimer - CTimer::GetTimeStepInMilliseconds() * 0.2f, 0.0f);

		} else {
			if (m_nTimeSpentOnStoppie != 0 && m_nCancelWheelStuntTimer < 500) {
				m_nCancelWheelStuntTimer += CTimer::GetTimeStepInMilliseconds();
			} else {
				if (m_nTimeSpentOnStoppie >= 2000) {
					m_nLastTimeSpentOnStoppie = m_nTimeSpentOnStoppie;
					m_nLastDistanceTravelledOnStoppie = m_nDistanceTravelledOnStoppie;
					if (CStats::LongestStoppie < (int32)(m_nTimeSpentOnStoppie / 1000))
						CStats::LongestStoppie = m_nTimeSpentOnStoppie / 1000;
					if (CStats::LongestStoppieDist < m_nDistanceTravelledOnStoppie)
						CStats::LongestStoppieDist = m_nDistanceTravelledOnStoppie;
				}
				m_nTimeSpentOnStoppie = 0;
				m_nDistanceTravelledOnStoppie = 0;
				m_nCancelWheelStuntTimer = 0;
			}
		}
		m_nTimeCarSpentOnTwoWheels = 0;
		m_nTimeNotFullyOnGround = 0;
	} else {
		m_nTimeCarSpentOnTwoWheels = 0;
		m_nTimeNotFullyOnGround = 0;
		m_nTimeSpentOnWheelie = 0;
		m_nTimeSpentOnStoppie = 0;
		m_nCancelWheelStuntTimer = 0;
	}

	// the money counter runs after the money
	if (m_nVisibleMoney != m_nMoney) {
		int32 diff = m_nMoney - m_nVisibleMoney;
		int32 diffAbs = Abs(diff);
		int32 changeBy;
		if (diffAbs > 100000)
			changeBy = 12345;
		else if (diffAbs > 10000)
			changeBy = 1234;
		else if (diffAbs > 1000)
			changeBy = 123;
		else if (diffAbs > 50)
			changeBy = 42;
		else
			changeBy = 1;
		if (diff < 0)
			m_nVisibleMoney -= changeBy;
		else
			m_nVisibleMoney += changeBy;
	}

	m_fRoadDensity = (m_fRoadDensity - 1.0f) * 0.6f + 1.0f;
	m_fRoadDensity = MinF(MaxF(m_fRoadDensity, 0.5f), 1.45f);

	bool enterOrExitVeh; // the same button does both
	if (m_pPed->bVehExitWillBeInstant && m_pPed->InVehicle())
		enterOrExitVeh = CPad::GetPad(0)->ExitVehicleJustDown();
	else
		enterOrExitVeh = CPad::GetPad(0)->GetExitVehicle();
	if (m_nCarTransferTimer != 0) {
		enterOrExitVeh = true;
		m_nCarTransferTimer--;
	}

	if (enterOrExitVeh && m_pPed->GetPedState() != PED_ANSWER_MOBILE && m_pPed->GetPedState() != PED_SNIPER_MODE &&
		m_pPed->GetPedState() != PED_DRAG_FROM_CAR && m_pPed->GetPedState() != PED_ROCKET_MODE &&
		!m_pPed->DyingOrDead()) {
		if (m_pPed->InVehicle() && !m_pPed->m_pMyVehicle->bIsBeingCarJacked) {
			if (!HasRemoteVehicle(this)) {
				if (m_pPed->m_pMyVehicle->GetVehicleType() == VEHICLE_TYPE_BOAT &&
					m_pPed->m_pMyVehicle->m_nDoorLock != CARLOCK_LOCKED_PLAYER_INSIDE) {
					m_pPed->SetExitBoat(m_pPed->m_pMyVehicle);
					m_pPed->bTryingToReachDryLand = true;
				} else if (m_pPed->m_pMyVehicle->GetStatus() != STATUS_WRECKED &&
					m_pPed->m_pMyVehicle->GetStatus() != STATUS_TRAIN_MOVING &&
					m_pPed->m_pMyVehicle->m_nDoorLock != CARLOCK_LOCKED_PLAYER_INSIDE) {
					bool canJumpOut = m_pPed->m_pMyVehicle->CanPedJumpOutCar();
					if (m_pPed->m_pMyVehicle->IsSeaplane() &&
						(canJumpOut || m_pPed->m_pMyVehicle->m_vecMoveSpeed.Magnitude() < 0.4f)) {
						m_pPed->SetObjective(OBJECTIVE_LEAVE_CAR, m_pPed->m_pMyVehicle);
					} else if (m_pPed->m_pMyVehicle->GetVehicleType() == VEHICLE_TYPE_HELI ||
						m_pPed->m_pMyVehicle->GetVehicleType() == VEHICLE_TYPE_PLANE) {
						if (canJumpOut)
							m_pPed->SetObjective(OBJECTIVE_LEAVE_CAR, m_pPed->m_pMyVehicle);
					} else if (canJumpOut || m_pPed->m_pMyVehicle->m_vecMoveSpeed.Magnitude() < 0.1f) {
						m_pPed->SetObjective(OBJECTIVE_LEAVE_CAR, m_pPed->m_pMyVehicle);
					} else if (m_pPed->m_pMyVehicle->GetStatus() != STATUS_PLAYER &&
						m_pPed->m_pMyVehicle != CGameLogic::pShortCutTaxi) {
						m_pPed->m_pMyVehicle->AutoPilot.m_nTempAction = TEMPACT_WAIT;
						m_pPed->m_pMyVehicle->AutoPilot.m_nTimeTempAction = CTimer::GetTimeInMilliseconds() + 1000;
					}
				}
			}
		} else if ((CPad::GetPad(0)->ExitVehicleJustDown() || m_nCarTransferTimer != 0) &&
			m_pPed->GetPedState() != PED_FIGHT && m_pPed->GetPedState() != PED_ATTACK &&
			m_pPed->GetPedState() != PED_AIM_GUN) {
			CVehicle *carBelow = nil;
			bool weAreOnBoat = false;
			float lastCloseness = 0.0f;
			CEntity *surfaceBelow = m_pPed->m_pCurrentPhysSurface;
			if (surfaceBelow && surfaceBelow->IsVehicle() && !((CVehicle *)surfaceBelow)->bIsDrowning) {
				carBelow = (CVehicle *)surfaceBelow;
				if ((carBelow->GetVehicleType() == VEHICLE_TYPE_BOAT ||
						carBelow->GetVehicleType() == VEHICLE_TYPE_JETSKI) &&
					carBelow->GetModelIndex() != MI_SKIMMER) {
					weAreOnBoat = true;
					m_pPed->bOnBoat = true;
					if (carBelow->GetStatus() != STATUS_WRECKED && carBelow->GetUp().z > 0.3f)
						m_pPed->SetSeekBoatPosition(carBelow);
				}
			}
			if (!weAreOnBoat) {
				float minX = m_pPed->GetPosition().x - 10.0f;
				float maxX = m_pPed->GetPosition().x + 10.0f;
				float minY = m_pPed->GetPosition().y - 10.0f;
				float maxY = m_pPed->GetPosition().y + 10.0f;
				int32 minXSector = Max(GetSectorIndexX(minX), 0);
				int32 minYSector = Max(GetSectorIndexY(minY), 0);
				int32 maxXSector = Min(GetSectorIndexX(maxX), NUMSECTORS_X - 1);
				int32 maxYSector = Min(GetSectorIndexY(maxY), NUMSECTORS_Y - 1);
				CWorld::AdvanceCurrentScanCode();
				for (int32 curY = minYSector; curY <= maxYSector; curY++)
					for (int32 curX = minXSector; curX <= maxXSector; curX++) {
						CSector *sector = CWorld::GetSector(curX, curY);
						FindClosestCarSectorList(sector->m_lists[ENTITYLIST_VEHICLES], m_pPed, minX, minY, maxX, maxY,
							&lastCloseness, &carBelow, true);
						FindClosestCarSectorList(sector->m_lists[ENTITYLIST_VEHICLES_OVERLAP], m_pPed, minX, minY, maxX,
							maxY, &lastCloseness, &carBelow, true);
						FindClosestCarSectorList(sector->m_lists[ENTITYLIST_TYPE_7], m_pPed, minX, minY, maxX, maxY,
							&lastCloseness, &carBelow, true);
					}
			}
			if (carBelow && !weAreOnBoat) {
				if (carBelow->Is7()) {
					CNetVehicle *netVeh = (CNetVehicle *)carBelow;
					bool canSteal = true;
					if (m_pPed->m_pPointGunAt != nil)
						canSteal = false;
					if (m_pPed->GetPedState() == PED_AIM_GUN)
						canSteal = false;
					if (m_pPed->GetPedState() == PED_ATTACK)
						canSteal = false;
					if (m_pPed->GetPedState() == PED_FALL)
						canSteal = false;
					//! @bug the second is a model number, not a type of vehicle
					if (netVeh->GetState()->IsDrivenByPlayer() &&
						(netVeh->GetVehicleType() == VEHICLE_TYPE_BOAT || netVeh->GetVehicleType() == 233))
						canSteal = false;
					if (canSteal)
						StealNetVehicle((CNetVehicle *)carBelow);
				} else if (carBelow->GetStatus() == STATUS_TRAIN_NOT_MOVING) {
					m_pPed->SetObjective(OBJECTIVE_ENTER_CAR_AS_PASSENGER, carBelow);
				} else if (m_pPed->m_pPointGunAt == nil && m_pPed->GetPedState() != PED_AIM_GUN &&
					m_pPed->GetPedState() != PED_ATTACK && m_pPed->GetPedState() != PED_FALL) {
					bool isJetski = false;
					if (carBelow->GetVehicleType() == VEHICLE_TYPE_JETSKI && !m_pPed->GetIsInWater() &&
						carBelow->pDriver == nil) {
						isJetski = true;
						if (carBelow->CanPedOpenLocks(m_pPed)) {
							m_pPed->SetObjective(OBJECTIVE_ENTER_CAR_AS_DRIVER, carBelow);
							m_pPed->m_vehDoor = CAR_DOOR_LF;
							m_pPed->SetInVehicle(true);
							m_pPed->SetEnterCar(carBelow, m_pPed->m_vehDoor, true);
						}
					}
					if (!isJetski) {
						if (carBelow->GetVehicleType() != VEHICLE_TYPE_BOAT) {
							carBelow->bUnk268_1 = true;
							m_nCarTransferTimer = 0;
							m_pPed->SetObjective(OBJECTIVE_ENTER_CAR_AS_DRIVER, carBelow);
						} else if (carBelow->pDriver == nil && carBelow->CanPedOpenLocks(m_pPed)) {
							m_pPed->m_vehDoor = 0;
							m_pPed->SetInVehicle(true);
							m_pPed->SetEnterCar(carBelow, m_pPed->m_vehDoor, true);
						}
					}
				}
			}
		}
	}

	if (m_bInRemoteMode) {
		uint32 timeWithoutRemoteCar = CTimer::GetTimeInMilliseconds() - m_nTimeLostRemoteCar;
		if (CTimer::m_snPreviousTimeInMilliseconds - m_nTimeLostRemoteCar < 1000 && timeWithoutRemoteCar >= 1000 &&
			m_WBState == WBSTATE_PLAYING && m_bFadeAfterRemoteCar) {
			TheCamera.SetFadeColour(0, 0, 0);
			TheCamera.Fade(1.0f, 0);
		}
		if (timeWithoutRemoteCar > 2000) {
			if (m_WBState == WBSTATE_PLAYING && m_bFadeAfterRemoteCar) {
				TheCamera.RestoreWithJumpCut();
				TheCamera.SetFadeColour(0, 0, 0);
				TheCamera.Fade(1.0f, 1);
				TheCamera.Process();
				CTimer::Stop();
				CRenderer::RequestObjectsInFrustum();
				CStreaming::LoadAllRequestedModels(false);
				CTimer::Update();
			}
			m_bInRemoteMode = false;
			if (CWorld::Players[CWorld::PlayerInFocus].m_pRemoteVehicle) {
				CWorld::Players[CWorld::PlayerInFocus].m_pRemoteVehicle->bRemoveFromWorld = true;
				CWorld::Players[CWorld::PlayerInFocus].m_pRemoteVehicle = nil;
			}
			if (FindPlayerVehicle())
				FindPlayerVehicle()->SetStatus(STATUS_PLAYER);
		}
	}

	if ((CTimer::m_FrameCounter & 31) == 0) {
		if (FindPlayerVehicle() && m_pPed->InVehicle() && FindPlayerVehicle()->GetUp().z < 0.0f &&
			FindPlayerVehicle()->m_vecMoveSpeed.Magnitude() < 0.050000004f &&
			(FindPlayerVehicle()->GetVehicleType() == VEHICLE_TYPE_CAR ||
				FindPlayerVehicle()->GetVehicleType() == VEHICLE_TYPE_BOAT ||
				FindPlayerVehicle()->GetVehicleType() == VEHICLE_TYPE_JETSKI) &&
			!FindPlayerVehicle()->bIsInWater) {
			if (FindPlayerVehicle()->GetUp().z < -0.5f)
				m_nUpsideDownCounter += 2;
			else
				m_nUpsideDownCounter++;
		} else
			m_nUpsideDownCounter = 0;
		if (m_nUpsideDownCounter > 6 && FindPlayerVehicle()->bCanBeDamaged == true) {
			FindPlayerVehicle()->m_fHealth = Min(249.0f, FindPlayerVehicle()->m_fHealth);
			if (FindPlayerVehicle()->m_vehType == VEHICLE_TYPE_CAR) {
				((CAutomobile *)FindPlayerVehicle())->Damage.SetEngineStatus(ENGINE_STATUS_ON_FIRE);
				((CAutomobile *)FindPlayerVehicle())->m_pSetOnFireEntity = nil;
			}
		}
	}

	if (FindPlayerVehicle()) {
		FindPlayerVehicle()->m_nZoneLevel = -1;
		for (int32 i = 0; i < FindPlayerVehicle()->m_nNumMaxPassengers; i++)
			if (FindPlayerVehicle()->GetPassenger(i))
				FindPlayerVehicle()->GetPassenger(i)->m_nZoneLevel = LEVEL_GENERIC;
		if (FindPlayerVehicle()->GetModelIndex() != (uint32)MI_CADDY) {
			if (FindPlayerVehicle()->GetVehicleAppearance() == VEHICLE_APPEARANCE_PLANE ||
				FindPlayerVehicle()->GetVehicleAppearance() == VEHICLE_APPEARANCE_HELI)
				CStats::DistanceTravelledByPlane += FindPlayerVehicle()->m_fDistanceTravelled;
			if (FindPlayerVehicle()->GetVehicleAppearance() == VEHICLE_APPEARANCE_CAR)
				CStats::DistanceTravelledByCar += FindPlayerVehicle()->m_fDistanceTravelled;
			if (FindPlayerVehicle()->GetVehicleAppearance() == VEHICLE_APPEARANCE_BIKE)
				CStats::DistanceTravelledByBike += FindPlayerVehicle()->m_fDistanceTravelled;
			if (FindPlayerVehicle()->GetVehicleAppearance() == VEHICLE_APPEARANCE_BOAT)
				CStats::DistanceTravelledByBoat += FindPlayerVehicle()->m_fDistanceTravelled;
		}
	} else if (FindPlayerPed()->bIsInWater)
		CStats::DistanceTravelledSwimming += FindPlayerPed()->m_fDistanceTravelled;
	else
		CStats::DistanceTravelledOnFoot += FindPlayerPed()->m_fDistanceTravelled;

	if (m_pPed->m_Wanted.m_nWantedLevel == 0)
		m_fMediaAttention = 0.0f;
	else {
		float maxDelta = 0.0f;
		static CVector lastPlayerPos;
		static bool movedSignificantly = true;
		static bool thereIsACarPathNear = true;
		if (CTimer::GetTimeInMilliseconds() / 20000 != CTimer::m_snPreviousTimeInMilliseconds / 20000) {
			float posChange = (lastPlayerPos - FindPlayerCoors()).Magnitude();
			if (posChange < 10.0f)
				movedSignificantly = false;
			else
				movedSignificantly = true;
			lastPlayerPos = FindPlayerCoors();
			if (gpThePaths->FindNodeClosestToCoors(FindPlayerCoors(), PATH_CAR, 60.0f, true, false, false, false))
				thereIsACarPathNear = true;
			else
				thereIsACarPathNear = false;
		}
		switch (m_pPed->m_Wanted.m_nWantedLevel) {
		case 1: maxDelta = 31.0f; break;
		case 2: maxDelta = 62.0f; break;
		case 3: maxDelta = 125.0f; break;
		case 4: maxDelta = 250.0f; break;
		case 5: maxDelta = 500.0f; break;
		case 6: maxDelta = 1000.0f; break;
		}
		maxDelta -= m_fMediaAttention;
		float increasePerFrame = maxDelta * 0.0001f;
		float increaseAttentionBy = increasePerFrame * CTimer::GetTimeStep();
		if (increaseAttentionBy < 0.0f ||
			(movedSignificantly && thereIsACarPathNear && !CCullZones::NoPolice() && !CCullZones::PoliceAbandonCars() &&
				CGame::currArea == AREA_MAIN_MAP))
			m_fMediaAttention += increaseAttentionBy;
	}
	CStats::HighestChaseValue = MaxF(CStats::HighestChaseValue, m_fMediaAttention);
	m_nMoney = Min(m_nMoney, 99999999);
	m_nVisibleMoney = Min(m_nVisibleMoney, 99999999);
}

bool
CPlayerInfo::IsPlayerInRemoteMode()
{
	if (m_pRemoteVehicle)
		return true;
	return m_bInRemoteMode != false;
}

#define CopyFromBuf(buf, data) (memcpy(&data, buf, sizeof(data)), buf += sizeof(data))
#define CopyToBuf(buf, data) (memcpy(buf, &data, sizeof(data)), buf += sizeof(data))
void
CPlayerInfo::SavePlayerInfo(uint8 *buf, uint32 *size)
{
#ifdef LCS_64
	*size = 0x180; // as in the original, the fields below need less
#else
	*size = sizeof(CPlayerInfo);
#endif
#define PLAYER CWorld::Players[CWorld::PlayerInFocus]
	CopyToBuf(buf, PLAYER.m_nMoney);
	CopyToBuf(buf, PLAYER.m_WBState);
	CopyToBuf(buf, PLAYER.m_nWBTime);
	CopyToBuf(buf, PLAYER.m_nTrafficMultiplier);
	CopyToBuf(buf, PLAYER.m_fRoadDensity);
	CopyToBuf(buf, PLAYER.m_nVisibleMoney);
	CopyToBuf(buf, PLAYER.m_bInfiniteSprint);
	CopyToBuf(buf, PLAYER.m_bFastReload);
	CopyToBuf(buf, PLAYER.m_bFireproof);
	CopyToBuf(buf, PLAYER.m_nMaxHealth);
	CopyToBuf(buf, PLAYER.m_nMaxArmour);
	CopyToBuf(buf, PLAYER.m_bGetOutOfJailFree);
	CopyToBuf(buf, PLAYER.m_bGetOutOfHospitalFree);
	CopyToBuf(buf, PLAYER.m_bDriveByAllowed);
	CopyToBuf(buf, PLAYER.m_aPlayerName);
	CopyToBuf(buf, PLAYER.m_nBustedAudioStatus);
	CopyToBuf(buf, PLAYER.m_nCurrentBustedAudio);
#undef PLAYER
}

void
CPlayerInfo::LoadPlayerInfo(uint8 *buf, uint32 size)
{
#define PLAYER CWorld::Players[CWorld::PlayerInFocus]
	CopyFromBuf(buf, PLAYER.m_nMoney);
	CopyFromBuf(buf, PLAYER.m_WBState);
	CopyFromBuf(buf, PLAYER.m_nWBTime);
	CopyFromBuf(buf, PLAYER.m_nTrafficMultiplier);
	CopyFromBuf(buf, PLAYER.m_fRoadDensity);
	CopyFromBuf(buf, PLAYER.m_nVisibleMoney);
	CopyFromBuf(buf, PLAYER.m_bInfiniteSprint);
	CopyFromBuf(buf, PLAYER.m_bFastReload);
	CopyFromBuf(buf, PLAYER.m_bFireproof);
	CopyFromBuf(buf, PLAYER.m_nMaxHealth);
	CopyFromBuf(buf, PLAYER.m_nMaxArmour);
	CopyFromBuf(buf, PLAYER.m_bGetOutOfJailFree);
	CopyFromBuf(buf, PLAYER.m_bGetOutOfHospitalFree);
	CopyFromBuf(buf, PLAYER.m_bDriveByAllowed);
	CopyFromBuf(buf, PLAYER.m_aPlayerName);
	CopyFromBuf(buf, PLAYER.m_nBustedAudioStatus);
	CopyFromBuf(buf, PLAYER.m_nCurrentBustedAudio);
#undef PLAYER
}

void
CPlayerInfo::StealNetVehicle(CNetVehicle *veh)
{
	cNetVehicleStates *states = (cNetVehicleStates *)veh->GetStates();
#define NETSTATE ((cNetVehicleState *)states->Get())
	if (NETSTATE->IsDrivenByPlayer()) {
		CVector doorPos;
		if (veh->GetModelIndex() == 246 || veh->GetModelIndex() == MI_HUNTER)
			return;
		if (NETSTATE->m_matrix.GetUp().z < 0.7f && veh->GetVehicleType() != VEHICLE_TYPE_BIKE)
			return;
		if (m_pPed->GetNearestDoor(veh, &doorPos) != CAR_DOOR_LF)
			return;
		if (!m_pPed->IsRoomToEnterNetVehicle(veh, &doorPos))
			return;
		cNetVehicleState *state = NETSTATE;
		if (Sqrt(SQR(state->m_vecMoveSpeed.x) + SQR(state->m_vecMoveSpeed.y)) > 0.0125f)
			return;
		if (states->GetKind() == 2) {
			cNetVehicleStates *vehicleStates = states;
			int32 team = FindPlayerPed()->GetTeam();
			if (team == 1 && ((cNetVehicleState *)vehicleStates->Get())->m_nObjectType == 7)
				return;
			if (team == 2 && ((cNetVehicleState *)vehicleStates->Get())->m_nObjectType == 8)
				return;
		}
	} else if (NETSTATE->m_nLastDriver >= 0)
		return;
	if (NETSTATE->unk_C1)
		return;
	if (m_nCarTransferTimer == 0)
		m_nCarTransferTimer = 20;
}

// name ours
inline CVector
GetCarCentre(CEntity *car)
{
	CVector centre(CModelInfo::GetColModel(car->m_modelIndex)->boundingSphere.center);
	return *car * centre;
}
bool
IsNetVehicle(CEntity *entity) // 0x247258, name ours
{
	return entity->Is7() && ((CNetVehicle *)entity)->m_pStates->IsA(VehicleType);
}

void
CPlayerInfo::FindClosestCarSectorList(CPtrList &carList, CPed *ped, float unk1, float unk2, float unk3, float unk4,
	float *lastCloseness, CVehicle **closestCarOutput, bool checkLineOfSight)
{
	for (CPtrNode *node = carList.first; node;) {
		float range = 10.0f;
		CVehicle *car = (CVehicle *)node->item;
		node = node->next;
		bool isNetVehicle = IsNetVehicle(car);
		if (car->m_scanCode != CWorld::GetCurrentScanCode() && car->bUsesCollision &&
			(car->IsVehicle() || isNetVehicle)) {
			car->m_scanCode = CWorld::GetCurrentScanCode();
			bool isDrowning;
			if (car->Is7())
				isDrowning = ((CNetVehicle *)car)->GetState()->bIsDrowning;
			else
				isDrowning = car->bIsDrowning;
			if (car->GetStatus() == STATUS_WRECKED || car->GetStatus() == STATUS_TRAIN_MOVING || isDrowning)
				continue;
			bool isBike = false;
			if (car->Is7()) {
				if (car->bIsNetVehicle) {
					int32 type = ((CNetVehicle *)car)->GetVehicleType();
					if (type == VEHICLE_TYPE_BIKE)
						isBike = true;
					else
						isBike = false;
					if (type == VEHICLE_TYPE_BICYCLE)
						isBike = true;
				}
			} else if (car->IsVehicle()) {
				int32 type = car->GetVehicleType();
				if (type == VEHICLE_TYPE_BIKE)
					isBike = true;
				else
					isBike = false;
				if (type == VEHICLE_TYPE_BICYCLE)
					isBike = true;
			}
			if (car->GetUp().z > 0.3f || isBike) {
				float maxDistZ = 2.0f;
				if (ped->GetIsInWater() && car->IsVehicle() && car->GetVehicleType() == VEHICLE_TYPE_BOAT)
					maxDistZ = 2.6f;
				if (Abs(ped->GetPosition().z - GetCarCentre(car).z) < maxDistZ) {
					float dist = Sqrt(SQR(ped->GetPosition().x - GetCarCentre(car).x) +
						SQR(ped->GetPosition().y - GetCarCentre(car).y));
					if (dist <= range) {
						if (checkLineOfSight) {
							CColPoint point;
							CEntity *entity;
							bool isClear = !CWorld::ProcessLineOfSight(ped->GetPosition(), GetCarCentre(car), point,
								entity, true, false, false, false, false, false);
							if (!isClear)
								continue;
						}
						if (!CCranes::IsThisCarBeingCarriedByAnyCrane(car))
							EvaluateCarPosition(car, ped, dist, lastCloseness, closestCarOutput);
					}
				}
			}
		}
	}
}

inline float
GetATanOfXY(float x, float y) // name ours
{
	float angle = atan2f(y, x);
	if (angle < 0.0f)
		angle += TWOPI;
	return angle;
}

void
CPlayerInfo::EvaluateCarPosition(
	CEntity *carToTest, CPed *player, float carBoundCentrePedDist, float *lastCloseness, CVehicle **closestCarOutput)
{
	float neededTurn = GetATanOfXY(player->GetForward().x, player->GetForward().y);
	neededTurn -= GetATanOfXY(
		carToTest->GetPosition().x - player->GetPosition().x, carToTest->GetPosition().y - player->GetPosition().y);
	neededTurn = CGeneral::LimitRadianAngle(neededTurn);
	float closeness = (10.0f - carBoundCentrePedDist) * (1.0f - Abs(neededTurn) / TWOPI);
	if (closeness > *lastCloseness) {
		*lastCloseness = closeness;
		*closestCarOutput = (CVehicle *)carToTest;
	}
}

#define PLAYERPED CWorld::Players[CWorld::PlayerInFocus].m_pPed
CVector
CPlayerInfo::GetSpeed()
{
	if (m_pPed->InVehicle() && m_pPed->m_pMyVehicle)
		return m_pPed->m_pMyVehicle->m_vecMoveSpeed;
	return m_pPed->m_vecMoveSpeed;
}

CVector
CPlayerInfo::GetPos()
{
	if (m_pPed->InVehicle() && m_pPed->m_pMyVehicle)
		return m_pPed->m_pMyVehicle->GetPosition();
	return m_pPed->GetPosition();
}

CVector
FindPlayerCoors()
{
	if (PLAYERPED->InVehicle() && PLAYERPED->m_pMyVehicle)
		return PLAYERPED->m_pMyVehicle->GetPosition();
	return PLAYERPED->GetPosition();
}

CVector &
FindPlayerSpeed()
{
	if (PLAYERPED->InVehicle() && PLAYERPED->m_pMyVehicle)
		return PLAYERPED->m_pMyVehicle->m_vecMoveSpeed;
	return PLAYERPED->m_vecMoveSpeed;
}

CVehicle *
FindPlayerVehicle()
{
	if (PLAYERPED && PLAYERPED->InVehicle())
		return PLAYERPED->m_pMyVehicle;
	return nil;
}

CEntity *
FindPlayerEntity()
{
	if (PLAYERPED->InVehicle() && PLAYERPED->m_pMyVehicle)
		return PLAYERPED->m_pMyVehicle;
	return PLAYERPED;
}

CVehicle *
FindPlayerTrain()
{
	if (FindPlayerVehicle() && FindPlayerVehicle()->m_vehType == VEHICLE_TYPE_TRAIN)
		return FindPlayerVehicle();
	return nil;
}

CPlayerPed *
FindPlayerPed()
{
	return PLAYERPED;
}

const CVector &
FindPlayerCentreOfWorld(int32 player)
{
	if (CCarCtrl::bCarsGeneratedAroundCamera)
		return TheCamera.GetPosition();
	if (CWorld::Players[player].m_pRemoteVehicle)
		return CWorld::Players[player].m_pRemoteVehicle->GetPosition();
	if (FindPlayerVehicle())
		return FindPlayerVehicle()->GetPosition();
	return CWorld::Players[player].m_pPed->GetPosition();
}

const CVector &
FindPlayerCentreOfWorld_NoSniperShift()
{
	if (CCarCtrl::bCarsGeneratedAroundCamera)
		return TheCamera.GetPosition();
	if (CWorld::Players[CWorld::PlayerInFocus].m_pRemoteVehicle)
		return CWorld::Players[CWorld::PlayerInFocus].m_pRemoteVehicle->GetPosition();
	if (FindPlayerVehicle())
		return FindPlayerVehicle()->GetPosition();
	return PLAYERPED->GetPosition();
}

// name ours
inline float
GetHeading(const CVector &forward)
{
	float x = -forward.x, y = forward.y;
	if (x == 0.0f && y == 0.0f)
		return 0.0f;
	return atan2f(x, y);
}

float
FindPlayerHeading()
{
	if (CWorld::Players[CWorld::PlayerInFocus].m_pRemoteVehicle)
		return GetHeading(CWorld::Players[CWorld::PlayerInFocus].m_pRemoteVehicle->GetForward());
	if (FindPlayerVehicle())
		return GetHeading(FindPlayerVehicle()->GetForward());
	return GetHeading(PLAYERPED->GetForward());
}

bool
CPlayerInfo::IsRestartingAfterDeath()
{
	return m_WBState == WBSTATE_WASTED;
}

bool
CPlayerInfo::IsRestartingAfterArrest()
{
	return m_WBState == WBSTATE_BUSTED;
}

void
CPlayerInfo::KillPlayer()
{
	if (m_WBState != WBSTATE_PLAYING || CHud::Instance()->GetBigMessage(0)[0] != 0)
		return;
	m_WBState = WBSTATE_WASTED;
	m_nWBTime = CTimer::GetTimeInMilliseconds();
	CDarkel::ResetOnPlayerDeath();
	CMessages::AddBigMessage(TheText.Get("DEAD"), 4000, 2);
	CStats::TimesDied++;
	CPlayerPed *ped = FindPlayerPed();
	if (ped) {
		ped->bKnockedUpIntoAir = false;
		ped->bKnockedOffBike = false;
	}
}

void
CPlayerInfo::ArrestPlayer()
{
	if (m_WBState != WBSTATE_PLAYING || CHud::Instance()->GetBigMessage(0)[0] != 0)
		return;
	m_WBState = WBSTATE_BUSTED;
	m_nWBTime = CTimer::GetTimeInMilliseconds();
	m_nBustedAudioStatus = 0;
	CDarkel::ResetOnPlayerDeath();
	uint16 *text = TheText.Get("BUSTED");
	CWeaponEffects::ClearCrossHair();
	CMessages::AddBigMessage(text, 5000, 2);
	CStats::TimesArrested++;
	CPlayerPed *ped = FindPlayerPed();
	if (ped) {
		ped->bKnockedUpIntoAir = false;
		ped->bKnockedOffBike = false;
	}
}

void
CPlayerInfo::PlayerFailedCriticalMission()
{
	if (m_WBState != WBSTATE_PLAYING)
		return;
	m_WBState = WBSTATE_FAILED_CRITICAL_MISSION;
	m_nWBTime = CTimer::GetTimeInMilliseconds();
	CDarkel::ResetOnPlayerDeath();
}

void
CPlayerInfo::CancelPlayerEnteringCars(CVehicle *car)
{
	if (car == nil || car == m_pPed->m_pMyVehicle)
		if (m_pPed->GetPedState() == PED_CARJACK || m_pPed->GetPedState() == PED_ENTER_CAR)
			m_pPed->QuitEnteringCar();
	if (m_pPed->GetObjective() == OBJECTIVE_ENTER_CAR_AS_PASSENGER ||
		m_pPed->GetObjective() == OBJECTIVE_ENTER_CAR_AS_DRIVER)
		m_pPed->ClearObjective();
}

void
CPlayerInfo::MakePlayerSafe(bool toggle)
{
	if (toggle) {
		m_pPed->m_Wanted.m_bIgnoredByEveryone = true;
		CWorld::StopAllLawEnforcersInTheirTracks();
		CPad::GetPad(0)->SetDisablePlayerControls(PLAYERCONTROL_PLAYERINFO);
		CPad::StopPadsShaking();
		m_pPed->bOnlyDamagedByPlayer = true;
		m_pPed->bBulletProof = true;
		m_pPed->bFireProof = true;
		m_pPed->bExplosionProof = true;
		m_pPed->bCollisionProof = true;
		m_pPed->bMeleeProof = true;
		m_pPed->m_bCanBeDamaged = false;
		m_pPed->ClearAdrenaline();
		CancelPlayerEnteringCars(nil);
		gFireManager.ExtinguishPoint(GetPos(), 4000.0f);
		CExplosion::RemoveAllExplosionsInArea(GetPos(), 4000.0f);
		CProjectileInfo::RemoveAllProjectiles();
		CWorld::SetAllCarsCanBeDamaged(false);
		CWorld::ExtinguishAllCarFiresInArea(GetPos(), 4000.0f);
	} else {
		m_pPed->m_Wanted.m_bIgnoredByEveryone = false;
		CPad::GetPad(0)->SetEnablePlayerControls(PLAYERCONTROL_PLAYERINFO);
		m_pPed->bOnlyDamagedByPlayer = false;
		m_pPed->bBulletProof = false;
		m_pPed->bFireProof = false;
		m_pPed->bExplosionProof = false;
		m_pPed->bCollisionProof = false;
		m_pPed->bMeleeProof = false;
		m_pPed->m_bCanBeDamaged = !toggle;
		CWorld::SetAllCarsCanBeDamaged(true);
	}
}

void
CPlayerInfo::BlowUpRCBuggy(bool actually)
{
	if (m_pRemoteVehicle == nil || m_pRemoteVehicle->bRemoveFromWorld == true)
		return;
	CRemote::TakeRemoteControlledCarFromPlayer(actually);
	if (actually)
		m_pRemoteVehicle->BlowUpCar(FindPlayerPed(), false);
}
