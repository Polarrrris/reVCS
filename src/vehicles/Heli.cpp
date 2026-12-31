// CHeli. In VCS made from CAutomobile, so that helicopters can be flown; the three fixed helicopters of LCS (random,
// script, Catalina) are gone, police helicopters are ordinary vehicles with a driver that CCarCtrl steers. Written from
// the machine code (0x2E62E8 to 0x2EBA6F); the text of LCS is in ref/lcs
#include "formats.h"
#include "notext.h"
#include "vehicle.h"
#include "heli.h"
#include "handling.h"
#include "ped.h"
#include "playerinfo.h"
#include "world.h"
#include "timer.h"
#include "general.h"
#include "camera.h"
#include "clock.h"
#include "carctrl.h"
#include "fire.h"
#include "shadows.h"
#include "explosion.h"
#include "darkel.h"
#include "stats.h"
#include "object.h"
#include "pad.h"
#include "streaming.h"
#include "population.h"
#include "animation.h"
#include "dmaudio.h"
#include "modelindices.h"
#include "ZoneCull.h"
#include "game.h"
#include "ropes.h"
#include "windmodifiers.h"
#include "waterlevel.h"

CHeli *CHeli::pHelis[NUM_HELIS];
int32 CHeli::NumSearchLights;
uint32 CHeli::TestForNewRandomHelisTimer;
CHeliSearchLight CHeli::aSearchLights[NUM_HELI_SEARCHLIGHTS];
bool CHeli::bPoliceHelisAllowed = true;
// names ours
bool gbHeliAlternativeControls = false; // 0x488194: the sticks change roll and yaw (also in CVehicle::FlyingControl)
float gHeliShootPauseChance = 0.15f; // 0x488198
float gHeliRunTime = 0.0f; // 0x48819C
float gHeliRotorSpeedMult = 1.66f; // 0x4881A0
int32 gHeliMaxBlurAlpha = 250; // 0x4881A4
CVector vecHunterGunPos(0.0f, 4.8f, -1.3f); // 0x51F700

CHeli::CHeli(int32 id, uint8 CreatedBy) : CAutomobile(id, CreatedBy)
{
	CVehicleModelInfo *mi = (CVehicleModelInfo *)CModelInfo::GetModelInfo(id);
	m_vehType = VEHICLE_TYPE_HELI;
	m_fYawInput = 0.0f;
	m_fPitchInput = 0.0f;
	m_fRollInput = 0.0f;
	m_fThrottleInput = 0.0f;
	unk_834 = 0.0f;
	m_fRotorAngle = 0.0f;
	m_fRearRotorAngle = 0.0f;
	unk_821_0 = false;
	bSearchLightOnTarget = false;
	m_fMinHeightAboveGround = 10.0f;
	m_fTargetHeight = 10.0f;
	m_fFlyHeight = 10.0f;
	bDontCollideWithFlyers = true;
	m_fCreationHeading = 0;
	m_fSearchLightIntensity = 0.0f;
	m_nBulletDamage = 0;
	m_nExplosionTimer = 0;
	m_numSwat = 4;
	for (int32 i = 0; i < 4; i++)
		m_aSwatState[i] = 0;
	m_nSearchLightTimer = CTimer::GetTimeInMilliseconds();
	for (int32 i = 0; i < 6; i++) {
		m_aSearchLightHistoryX[i] = 0.0f;
		m_aSearchLightHistoryY[i] = 0.0f;
	}
	m_nShootTimer = 0;
	m_nPoliceShoutTimer = CTimer::GetTimeInMilliseconds();
	bNeverUseSmallerRemovalRange = true;
	GetAutoPilot()->m_nHoverDistance = 10;
	m_bObstacleAhead = 0;
	m_bSearchLightOn = false;
	m_nFiringMultiplier = 16;
	unk_8A8 = CGeneral::GetRandomNumberInRange(2.0f, 8.0f);
}

CHeli::~CHeli() {}

void
CHeli::ProcessControl()
{
	int shootTimeout;

	CAutomobile::ProcessControl();

	if (CPad::GetPad(pDriver && pDriver->m_nPedType == PEDTYPE_PLAYER2)->HornJustDown())
		m_bSearchLightOn = !m_bSearchLightOn;

	bool hasTarget = false;
	bool isPlayer = false;
	CEntity *target;
	if (!bRenderScorched && !CCullZones::PlayerNoRain()) {
		// Whom does the search light follow?
		if (AutoPilot.GetCarMission() == MISSION_HELI_ATTACKTARGETCAR &&
			(!FindPlayerVehicle() ||
				FindPlayerVehicle()->m_vehType != VEHICLE_TYPE_HELI &&
					FindPlayerVehicle()->m_vehType != VEHICLE_TYPE_PLANE)) {
			hasTarget = true;
			target = FindPlayerEntity();
			isPlayer = true;
		} else if (AutoPilot.GetCarMission() == MISSION_29 && AutoPilot.GetTargetCar() && bSearchLightOnTarget) {
			target = AutoPilot.GetTargetCar();
			hasTarget = true;
			isPlayer = false;
		} else if (GetStatus() == STATUS_PLAYER && CEntity::GetModelIndex() == MI_POLMAV && m_bSearchLightOn) {
			hasTarget = true;
			isPlayer = false;
			target = nil;
		}
		if (bIsInWater) {
			hasTarget = false;
			isPlayer = false;
		}
		m_bSearchLightOn = hasTarget;
		if (m_bSearchLightOn) {
			CVector targetPos;
			CVector targetSpeed;
			if (target) {
				targetPos = target->GetPosition();
				targetSpeed = ((CPhysical *)target)->GetMoveSpeed();
			} else {
				targetPos = GetPosition() + GetForward() * 10.0f + GetUp() * -30.0f;
				targetSpeed = GetMoveSpeed();
			}

			// Update search light history once every 1000ms
			int timeDiff = CTimer::GetTimeInMilliseconds() - m_nSearchLightTimer;
			while (timeDiff > 1000) {
				for (int32 i = 5; i > 0; i--) {
					m_aSearchLightHistoryX[i] = m_aSearchLightHistoryX[i - 1];
					m_aSearchLightHistoryY[i] = m_aSearchLightHistoryY[i - 1];
				}
				m_aSearchLightHistoryX[0] = targetPos.x + targetSpeed.x * 50.0f * 2;
				m_aSearchLightHistoryY[0] = targetPos.y + targetSpeed.y * 50.0f * 2;

				timeDiff -= 1000;
				m_nSearchLightTimer += 1000;
			}
			float f1 = timeDiff / 1000.0f;
			float f2 = 1.0f - f1;
			m_fSearchLightX = m_aSearchLightHistoryX[1] * f1 + m_aSearchLightHistoryX[2] * f2;
			m_fSearchLightY = m_aSearchLightHistoryY[1] * f1 + m_aSearchLightHistoryY[2] * f2;
			m_fSearchLightZ = targetPos.z;

			float searchLightDist =
				Sqrt(SQR(m_fSearchLightX - GetPosition().x) + SQR(m_fSearchLightY - GetPosition().y));
			if (searchLightDist > 60.0f)
				m_fSearchLightIntensity = 0.0f;
			else if (searchLightDist < 40.0f)
				m_fSearchLightIntensity = 1.0f;
			else
				m_fSearchLightIntensity = 1.0f - (searchLightDist - 40.0f) / (60.0f - 40.0f);

			float targetDistSq = SQR(targetPos.x - m_fSearchLightX) + SQR(targetPos.y - m_fSearchLightY);
			if (m_fSearchLightIntensity < 0.9f || targetDistSq > sq(7.0f)) {
				m_nShootTimer = CTimer::GetTimeInMilliseconds();
				m_nNextShotTime = m_nShootTimer;
			} else {
				uint32 time = CTimer::GetTimeInMilliseconds();
				if (time > m_nPoliceShoutTimer) {
					DMAudio.PlayOneShot(m_audioEntityId, SOUND_PED_HELI_PLAYER_FOUND, 0.0f);
					m_nPoliceShoutTimer = time + 4500 + (CGeneral::GetRandomNumber() & 0xFFF);
				}
			}

			// Shoot
			if (isPlayer && pDriver && pDriver->m_fHealth > 0.0f) {
				switch (FindPlayerPed()->m_Wanted.m_nWantedLevel) {
				case 0:
				case 1:
				case 2: shootTimeout = 999999; break;
				case 3: shootTimeout = 10000; break;
				case 4: shootTimeout = 5000; break;
				case 5: shootTimeout = 3500; break;
				case 6: shootTimeout = 2000; break;
				}
				if (CCullZones::NoPolice())
					shootTimeout /= 2;
				if (target != FindPlayerPed())
					shootTimeout = 5000;

				if (!FindPlayerPed()->m_Wanted.m_bIgnoredByCops) {
					CVector gunPos = GetMatrix() * CVector(0.0f, 3.5f, -1.0f);
					// Check if line of sight is clear
					if (CTimer::GetTimeInMilliseconds() > m_nShootTimer + shootTimeout) {
						if (CTimer::GetPreviousTimeInMilliseconds() <= m_nShootTimer + shootTimeout)
							if (!CWorld::GetIsLineOfSightClear(
									gunPos, targetPos, true, false, false, false, false, false, false, false)) {
								m_nShootTimer = CTimer::GetTimeInMilliseconds();
								m_nNextShotTime = m_nShootTimer;
							}

						// Shoot!
						if (CTimer::GetTimeInMilliseconds() > m_nShootTimer + shootTimeout &&
							CTimer::GetTimeInMilliseconds() > m_nNextShotTime) {
							CVector shootTarget = targetPos;
							// some inaccuracy
							shootTarget.x += ((CGeneral::GetRandomNumber() & 0xFF) - 128) / 50.0f;
							shootTarget.y += ((CGeneral::GetRandomNumber() & 0xFF) - 128) / 50.0f;
							CVector dir;
							CVector source;
							dir = targetPos - gunPos;
							dir.Normalise();
							shootTarget += 3.0f * dir;
							source = gunPos;
							source += 3.0f * dir;
							FireOneInstantHitRound(&source, &shootTarget, 20);
							DMAudio.PlayOneShot(m_audioEntityId, SOUND_WEAPON_SHOT_FIRED, 0.0f);
							if (base::RandomReal() < gHeliShootPauseChance)
								m_nNextShotTime = CTimer::GetTimeInMilliseconds() + 400;
							else
								m_nNextShotTime = CTimer::GetTimeInMilliseconds() + 150;
						}
					}
				} else {
					m_nShootTimer = CTimer::GetTimeInMilliseconds();
					m_nNextShotTime = m_nShootTimer;
				}
			}
		}
	} else
		m_fSearchLightIntensity = 0.0f;

	if (AutoPilot.GetCarMission() == MISSION_HELI_ATTACKTARGETCAR && m_numSwat)
		SendDownSwat();

	// Drop Swat from helicopter
	for (int32 i = 0; i < 4; i++)
		if (m_aSwatState[i] != 0) {
			m_aSwatState[i]--;
			CRopes::RegisterRope(
				(uint32)this + i, ROPE_SWAT, GetMatrix() * FindSwatPositionRelativeToHeli(i), nil, false);
			if (m_aSwatState[i] == 0) {
				CVector speed = Multiply3x3(GetMatrix(), FindSwatPositionRelativeToHeli(i) * 0.05f);
				speed.z = 0.0f;
				CRopes::SetSpeedOfTopNode((uint32)this + i, speed);
			}
		}
}

void
CHeli::ProcessControlInputs(uint8 pad)
{
	bool noControl = false;
	if (pDriver == nil)
		noControl = true;
	else if (!pDriver->IsPedInControl())
		noControl = pDriver->m_nPedState != PED_DRIVING;

	if (noControl) {
		m_fThrottleInput = 0.0f;
		m_fPitchInput = 0.0f;
		m_fRollInput = 0.0f;
		m_fYawInput = 0.0f;
	} else {
		CPad *p = CPad::GetPad(pad);
		m_fThrottleInput = (p->GetAccelerate() - p->GetBrake()) / 255.0f;
		if (!gbHeliAlternativeControls) {
			m_fPitchInput = p->GetSteeringUpDown() / 128.0f;
			m_fRollInput = -p->GetSteeringLeftRight() / 128.0f;
			m_fYawInput = p->GetLookRight();
			if (p->GetLookLeft())
				m_fYawInput = -1.0f;
		} else {
			m_fPitchInput = p->GetSteeringUpDown() / 128.0f;
			m_fRollInput = p->GetLookLeft();
			if (p->GetLookRight())
				m_fRollInput = -1.0f;
			m_fYawInput = p->GetSteeringLeftRight() / 128.0f;
		}

		// keep the helicopter in its place
		if (p->GetHorn() && GetUp().z > 0.0f) {
			CVector dir = CrossProduct(CVector(0.0f, 0.0f, 1.0f), GetRight());
			dir.Normalise();
			m_fPitchInput = MaxF(MinF(DotProduct(GetMoveSpeed(), dir) * pFlyingHandling->fPitchStab, 2.0f), -2.0f);
			dir = CrossProduct(GetForward(), CVector(0.0f, 0.0f, 1.0f));
			dir.Normalise();
			m_fRollInput = MaxF(MinF(DotProduct(GetMoveSpeed(), dir) * pFlyingHandling->fRollStab, 2.0f), -2.0f);
		}

		m_fSteerAngle = 0.0f;
		m_fGasPedal = 0.0f;
		m_fBrakePedal = 1.0f;
		SetHandbrake(false);

		if (p->DisablePlayerControls) {
			FindPlayerPed()->KeepAreaAroundPlayerClear();

			// slow down immediately
			float moveSpeed = m_vecMoveSpeed.Magnitude();
			if (moveSpeed > 0.28f)
				SetMoveSpeed(m_vecMoveSpeed * (0.28f / moveSpeed));
		}

		if (m_fHealth < 250.0f) {
			m_fThrottleInput = -0.1f;
			m_fYawInput += 0.5f;
		}
	}
}

void
CHeli::ProcessFlight()
{
	bool playRotorSound = false;
	bool playerBusted = false;
	bool onWater;

	if (GetDriver() == FindPlayerPed())
		playerBusted = FindPlayerPed()->GetPlayerInfoForThisPlayerPed()->m_WBState == WBSTATE_BUSTED;
	if (GetStatus() == STATUS_PLAYER)
		gHeliRunTime = 3.0f;

	if (GetStatus() == STATUS_PLAYER || GetStatus() == STATUS_PLAYER_REMOTE || GetStatus() == STATUS_PHYSICS ||
		gHeliRunTime > 0.0f) {
		gHeliRunTime -= CTimer::GetTimeStep() * 0.02f;

		// resting on the floats
		onWater = false;
		if (!bIsDrowning) {
			if (bTouchingWater && HasFloats() && m_fThrottleInput <= 0.0f) {
				m_aWheelSpeed[1] = 0.15f;
				onWater = true;
			} else
				bTouchingWater = false;
		}

		// Speed up rotor
		if (!onWater && !bIsDrowning && pDriver && !playerBusted && m_aWheelSpeed[1] < 0.22f &&
			(!bIsInWater || HasFloats())) {
			if (GetModelIndex() == MI_RCRAIDER || GetModelIndex() == MI_RCGOBLIN)
				m_aWheelSpeed[1] += 0.003f;
			else
				m_aWheelSpeed[1] += 0.001f;
		}

		// Fly
		if (!bIsDrowning && m_aWheelSpeed[1] > 0.15f) {
			if (bFliesAsRCHeli)
				FlyingControl(FLIGHT_MODEL_RCHELI, m_fYawInput, m_fPitchInput, m_fRollInput, m_fThrottleInput);
			else if (m_nWheelsOnGround < 4 && !onWater || m_fThrottleInput > 0.0f || Abs(GetMoveSpeed().x) > 0.02f ||
				Abs(GetMoveSpeed().y) > 0.02f || Abs(GetMoveSpeed().z) > 0.02f)
				FlyingControl(FLIGHT_MODEL_HELI, m_fYawInput, m_fPitchInput, m_fRollInput, m_fThrottleInput);
		}

		// Blade collision
		if (m_aWheelSpeed[1] > 0.15f / 10.0f && m_aCarNodes[HELI_STATIC_ROTOR]) {
			CMatrix mat(RslNodeGetMatrix(m_aCarNodes[HELI_STATIC_ROTOR]), false);
			float radius = 0.0f;
			RslElement *element = 0;
			RslNodeForAllObjects(m_aCarNodes[HELI_STATIC_ROTOR], GetFirstElementObjectCB, &element);
			if (element)
				radius = RslElementGetBoundingSphere(element)->radius;
			if (radius > 0.1f) {
				float damageMult = 1.0f;
				if (GetModelIndex() == MI_RCRAIDER || GetModelIndex() == MI_RCGOBLIN)
					damageMult = 0.9f;
				else if (GetModelIndex() == MI_SPARROW_VC || GetModelIndex() == MI_SEASPAR)
					damageMult = 0.8f;
				else if (GetModelIndex() == MI_HUNTER)
					damageMult = 0.5f;
				if (GetStatus() == STATUS_PLAYER || GetStatus() == STATUS_PLAYER_REMOTE)
					DoBladeCollision(mat.GetPosition(), GetMatrix(), ROTOR_BOTTOM, radius, damageMult);
			}
			if ((GetStatus() == STATUS_PLAYER || GetStatus() == STATUS_PHYSICS) && m_aWheelSpeed[1] > 0.15f / 20.0f)
				CWindModifiers::RegisterOne(GetPosition(), 1, MinF(m_aWheelSpeed[1] / 0.15f, 1.0f));
			else if (GetStatus() == STATUS_SIMPLE)
				CWindModifiers::RegisterOne(GetPosition(), 1, 1.0f);
		}

		if (CPad::GetPad(0)->GetCarGunFired() || CPad::GetPad(0)->GetHandBrake())
			FireGuns();

		if (GetModelIndex() != MI_RCRAIDER && GetModelIndex() != MI_RCGOBLIN)
			if (m_aWheelSpeed[1] < 0.154f && m_aWheelSpeed[1] > 0.0044f)
				playRotorSound = true;
	}

	if ((pDriver == nil || playerBusted) && IsRealHeli()) {
		bEngineOn = false;
		float slowDown = CTimer::GetTimeStep() * 0.00055f;
		if (m_aWheelSpeed[1] > slowDown) {
			m_nStaticFrames = 0;
			m_aWheelSpeed[1] -= slowDown;
		} else
			m_aWheelSpeed[1] = 0.0f;
		if (GetModelIndex() != MI_RCRAIDER && GetModelIndex() != MI_RCGOBLIN)
			if (m_aWheelSpeed[1] < 0.154f && m_aWheelSpeed[1] > 0.0044f)
				playRotorSound = true;
	}

	// Play rotor sound
	if (playRotorSound && m_aCarNodes[HELI_STATIC_ROTOR]) {
		CVector camDist = TheCamera.GetPosition() - GetPosition();
		float distSq = camDist.MagnitudeSqr();
		if (distSq < SQR(20.0f) && Abs(m_fPropellerRotation - m_aWheelRotation[1]) > DEGTORAD(30.0f)) {
			CMatrix mat;
			CMatrix unused;
			mat.Attach(RslNodeGetMatrix(m_aCarNodes[HELI_STATIC_ROTOR]));
			CVector blade = mat.GetRight();
			blade = Multiply3x3(GetMatrix(), blade);
			camDist *= 1.0f / MaxF(Sqrt(distSq), 0.01f);
			if (Abs(DotProduct(camDist, blade)) > 0.95f) {
				DMAudio.PlayOneShot(m_audioEntityId, SOUND_HELI_BLADE, 0.0f);
				m_fPropellerRotation = m_aWheelRotation[1];
			}
		}
	}

	if (GetModelIndex() == MI_AUTOGYRO && GetStatus() == STATUS_PLAYER) {
		CVector guns[2];
		guns[0] = CVector(-0.4f, 1.9f, -0.75f);
		guns[1] = CVector(0.4f, 1.9f, -0.75f);
		if (CPad::GetPad(0)->GetCarGunFired() && CTimer::GetTimeInMilliseconds() > m_nGunFiringTime + 90) {
			CWeapon weapon(WEAPONTYPE_M4, 5000);
			for (int32 i = 0; i < 2; i++) {
				CVector pos = guns[i];
				pos = GetMatrix() * pos + GetMoveSpeed() * CTimer::GetTimeStep();
				weapon.FireInstantHit(this, &pos);
				CWeapon::AddGunshell(this, pos, CVector2D(0.0f, 0.1f), 0.025f);
				DMAudio.PlayOneShot(m_audioEntityId, SOUND_WEAPON_SHOT_FIRED, 0.0f);
				m_nGunFiringTime = CTimer::GetTimeInMilliseconds();
			}
		}
	}
}

bool
CHeli::FireGuns()
{
	if (CEntity::GetModelIndex() == MI_HUNTER && GetStatus() == STATUS_PLAYER) {
		CVector rocketPos(2.75f, 2.5f, -0.5f);
		// Hunter rockets
		if (CPad::GetPad(0)->CarGunJustDown() && CTimer::GetTimeInMilliseconds() > m_nGunFiringTime + 350) {
			CWeapon gun(WEAPONTYPE_ROCKETLAUNCHER, 100);
			CVector source = rocketPos;
			source = GetMatrix() * source +
				MaxF(DotProduct(GetMoveSpeed(), GetForward()), 0.0f) * GetForward() * CTimer::GetTimeStep();
			gun.FireProjectile(this, &source, 0.0f);

			source = rocketPos;
			source.x = -source.x;
			source = GetMatrix() * source +
				MaxF(DotProduct(GetMoveSpeed(), GetForward()), 0.0f) * GetForward() * CTimer::GetTimeStep();
			gun.FireProjectile(this, &source, 0.0f);

			DMAudio.PlayOneShot(m_audioEntityId, SOUND_WEAPON_SHOT_FIRED, 0.0f);
			m_nGunFiringTime = CTimer::GetTimeInMilliseconds();
			return true;
			// Hunter gun
		} else if (CPad::GetPad(0)->GetHandBrake() && CTimer::GetTimeInMilliseconds() > m_nGunFiringTime + 60) {
			CWeapon gun(WEAPONTYPE_MINIGUN, 5000);
			CVector source = vecHunterGunPos;
			source = GetMatrix() * source + GetMoveSpeed() * CTimer::GetTimeStep();
			gun.FireInstantHit(this, &source);
			CWeapon::AddGunshell(this, source, CVector2D(0.0f, 0.1f), 0.025f);
			DMAudio.PlayOneShot(m_audioEntityId, SOUND_WEAPON_SHOT_FIRED, 0.0f);
			m_nGunFiringTime = CTimer::GetTimeInMilliseconds();
			return true;
		}
	} else if (CEntity::GetModelIndex() == MI_SEASPAR && GetStatus() == STATUS_PLAYER) {
		CVector gunPos(-0.5f, 2.4f, -0.785f);
		// Sea sparrow gun
		if (CPad::GetPad(0)->GetCarGunFired() && CTimer::GetTimeInMilliseconds() > m_nGunFiringTime + 40) {
			CWeapon gun(WEAPONTYPE_M4, 5000);
			CVector source = gunPos;
			source = GetMatrix() * source + GetMoveSpeed() * CTimer::GetTimeStep();
			gun.FireInstantHit(this, &source);
			CWeapon::AddGunshell(this, source, CVector2D(0.0f, 0.1f), 0.025f);
			DMAudio.PlayOneShot(m_audioEntityId, SOUND_WEAPON_SHOT_FIRED, 0.0f);
			m_nGunFiringTime = CTimer::GetTimeInMilliseconds();
			return true;
		}
	}
	return false;
}

void
CHeli::PreRender()
{
	CVehicle::PreRender();
	CVehicleModelInfo *mi = GetModelInfo();
	CMatrix mat;
	CVector pos;

	if (m_bSearchLightOn && m_fSearchLightIntensity > 0.0f && CClock::GetIsTimeInRange(19, 6)) {
		CVector lightPos(0.0f, 3.5f, -0.3f);
		AddSearchLight(GetMatrix() * lightPos, CVector(m_fSearchLightX, m_fSearchLightY, m_fSearchLightZ), 20.0f,
			m_fSearchLightIntensity, (uint32)this + 11, 1, 1);
	}

	if (bVehicleColProcessed)
		for (int32 i = 0; i < 4; i++) {
			float ratio = 1.0f - m_aSuspensionSpringLength[i] / m_aSuspensionLineLength[i];
			ratio = (m_aSuspensionSpringRatio[i] - ratio) / (1.0f - ratio);
			mi->GetWheelPosn(i, pos, true);
			float height = pos.z + pHandling->fSuspensionUpperLimit;
			if (ratio > 0.0f)
				height -= ratio * m_aSuspensionSpringLength[i];
			if (height > m_aWheelPosition[i])
				m_aWheelPosition[i] = height;
			else if (bAddMovingCollisionSpeed && m_nHandlingFlags & VEHICLE_HYDRAULIC_INST)
				m_aWheelPosition[i] = height;
			else
				m_aWheelPosition[i] += (height - m_aWheelPosition[i]) * 0.75f;
		}

	if (GetModelIndex() != MI_RCRAIDER && GetModelIndex() != MI_RCGOBLIN && m_aWheelSpeed[1] > 0.05f) {
		float radius = 10.0f;
		radius += (GetPosition().z - FindPlayerCoors().z - 1.0f - 10.0f) * 0.3f;
		HeliDustGenerate(this, radius, FindPlayerCoors().z, MaxF(16.0f - 4.0f * CTimer::GetTimeStep(), 2.0f));
	}

	if (GetModelIndex() == MI_SPARROW_VC || GetModelIndex() == MI_SEASPAR || GetModelIndex() == MI_MAVERICK_VC ||
		GetModelIndex() == MI_VCNMAV || GetModelIndex() == MI_POLMAV)
		m_fRotorAngle -= m_aWheelSpeed[1] * gHeliRotorSpeedMult * CTimer::GetTimeStep();
	else
		m_fRotorAngle -= m_aWheelSpeed[1] * CTimer::GetTimeStep();
	while (m_fRotorAngle < -TWOPI)
		m_fRotorAngle += TWOPI;

	if (GetModelIndex() == MI_HELI_978)
		m_fRearRotorAngle -= 2.0f * m_aWheelSpeed[1] * CTimer::GetTimeStep();
	else
		m_fRearRotorAngle -= 2.3f * m_aWheelSpeed[1] * CTimer::GetTimeStep();
	while (m_fRearRotorAngle > TWOPI)
		m_fRearRotorAngle -= TWOPI;

	if (m_aCarNodes[HELI_STATIC_ROTOR]) {
		mat.Attach(RslNodeGetMatrix(m_aCarNodes[HELI_STATIC_ROTOR]));
		pos = mat.GetPosition();
		mat.SetRotateZ(m_fRotorAngle);
		mat.Translate(pos);
		mat.UpdateRW();
	}
	if (m_aCarNodes[HELI_MOVING_ROTOR]) {
		mat.Attach(RslNodeGetMatrix(m_aCarNodes[HELI_MOVING_ROTOR]));
		pos = mat.GetPosition();
		mat.SetRotateZ(m_fRotorAngle);
		mat.Translate(pos);
		mat.UpdateRW();
	}
	if (m_aCarNodes[HELI_STATIC_ROTOR2]) {
		mat.Attach(RslNodeGetMatrix(m_aCarNodes[HELI_STATIC_ROTOR2]));
		pos = mat.GetPosition();
		mat.SetRotateX(m_fRearRotorAngle);
		mat.Translate(pos);
		mat.UpdateRW();
	}
	if (m_aCarNodes[HELI_MOVING_ROTOR2]) {
		mat.Attach(RslNodeGetMatrix(m_aCarNodes[HELI_MOVING_ROTOR2]));
		pos = mat.GetPosition();
		mat.SetRotateX(m_fRearRotorAngle);
		mat.Translate(pos);
		mat.UpdateRW();
	}
	if (m_aCarNodes[HELI_RUDDER]) {
		mat.Attach(RslNodeGetMatrix(m_aCarNodes[HELI_RUDDER]));
		pos = mat.GetPosition();
		mat.SetRotateZ(m_fYawInput * DEGTORAD(20.0f));
		mat.Translate(pos);
		mat.UpdateRW();
	}

	CShadows::StoreShadowForVehicle(this, VEH_SHD_TYPE_HELI);
	AddDamagedVehicleParticles();
}

void
CHeli::Render()
{
	CVehicleModelInfo *mi = (CVehicleModelInfo *)CModelInfo::GetModelInfo(CEntity::GetModelIndex());

	m_nSetPieceExtendedRangeTime = CTimer::GetTimeInMilliseconds() + 3000;
	mi->SetVehicleColour(m_currentColour1, m_currentColour2);

	int32 rotorAlpha = (1.5f - MinF(1.7f * Max(0.0f, m_aWheelSpeed[1]) / 0.22f, 1.5f)) * 255.0f;
	if (rotorAlpha > 255)
		rotorAlpha = 255;
	int32 blurAlpha = gHeliMaxBlurAlpha * MaxF(1.5f * m_aWheelSpeed[1] / 0.22f - 0.4f, 0.0f);
	if (blurAlpha > gHeliMaxBlurAlpha)
		blurAlpha = gHeliMaxBlurAlpha;

	// top rotor, rear rotor and their blurred versions
	RslElement *element = 0;
	RslElement **pElement = &element;
	if (m_aCarNodes[HELI_STATIC_ROTOR]) {
		RslNodeForAllObjects(m_aCarNodes[HELI_STATIC_ROTOR], GetFirstElementObjectCB, pElement);
		if (element) {
			if (rotorAlpha < 16)
				RslElementSetFlags(element, 0);
			else
				RslElementSetFlags(element, 4);
		}
		element = 0;
		RslNodeForAllObjects(m_aCarNodes[HELI_STATIC_ROTOR], GetCurrentElementObjectCB, pElement);
		if (element)
			SetComponentElementAlpha(element, rotorAlpha);
	}
	element = 0;
	if (m_aCarNodes[HELI_STATIC_ROTOR2]) {
		RslNodeForAllObjects(m_aCarNodes[HELI_STATIC_ROTOR2], GetFirstElementObjectCB, pElement);
		if (element) {
			if (rotorAlpha < 16)
				RslElementSetFlags(element, 0);
			else
				RslElementSetFlags(element, 4);
		}
		element = 0;
		RslNodeForAllObjects(m_aCarNodes[HELI_STATIC_ROTOR2], GetCurrentElementObjectCB, pElement);
		if (element)
			SetComponentElementAlpha(element, rotorAlpha);
	}
	element = 0;
	if (m_aCarNodes[HELI_MOVING_ROTOR]) {
		RslNodeForAllObjects(m_aCarNodes[HELI_MOVING_ROTOR], GetCurrentElementObjectCB, pElement);
		if (element)
			SetComponentElementAlpha(element, blurAlpha);
	}
	element = 0;
	if (m_aCarNodes[HELI_MOVING_ROTOR2]) {
		RslNodeForAllObjects(m_aCarNodes[HELI_MOVING_ROTOR2], GetCurrentElementObjectCB, pElement);
		if (element)
			SetComponentElementAlpha(element, blurAlpha);
	}

	CEntity::Render();
}

void
CHeli::Fix()
{
	Damage.ResetDamageStatus();
	bIsDamaged = false;
}

void
CHeli::SetupDamageAfterLoad()
{
	bIsDamaged = false;
}

void
CHeli::InitHelis()
{
	int32 i;

	for (i = 0; i < NUM_HELIS; i++)
		pHelis[i] = nil;
	for (i = 0; i < NUM_HELI_SEARCHLIGHTS; i++) {
		aSearchLights[i].m_pos = CVector(0.0f, 0.0f, 0.0f);
		aSearchLights[i].m_target = CVector(0.0f, 0.0f, 0.0f);
		aSearchLights[i].m_fRadius = 0.0f;
		aSearchLights[i].m_fIntensity = 0.0f;
	}
	NumSearchLights = 0;
	bPoliceHelisAllowed = true;
}

void
CHeli::UpdateHelis()
{
	int32 numHelis = 0;
	CHeli *heli;

	NumSearchLights = 0;
	int32 numHelisRequired = FindPlayerPed()->m_Wanted.NumOfHelisRequired();
	for (int32 i = 0; i < NUM_HELIS; i++)
		if (pHelis[i]) {
			//! FAKE: not used, but it keeps the branch of the original
			heli = pHelis[i];
			numHelis++;
		}
	if (CCullZones::PlayerNoRain() || CGame::currArea != AREA_MAIN_MAP)
		numHelisRequired = 0;
	if (!bPoliceHelisAllowed)
		numHelisRequired = 0;
	for (int32 i = 0; i < NUM_HELIS; i++) {} // nothing left in it

	// Spawn new police helis
	if (CStreaming::HasModelLoaded(MI_POLMAV) && CTimer::GetTimeInMilliseconds() > TestForNewRandomHelisTimer) {
		TestForNewRandomHelisTimer = CTimer::GetTimeInMilliseconds() + 15000;
		if (numHelis < numHelisRequired) {
			heli = GenerateHeli(FindPlayerPed(), false);
			if (pHelis[0] == nil) {
				pHelis[0] = heli;
				if (heli)
					heli->RegisterReference((CEntity **)&pHelis[0]);
			} else if (pHelis[1] == nil) {
				pHelis[1] = heli;
				if (heli)
					heli->RegisterReference((CEntity **)&pHelis[1]);
			}
		}
	}

	// Delete helis that we no longer need
	for (int32 i = 0; i < NUM_HELIS; i++)
		if (pHelis[i]) {
			if (pHelis[i]->bRenderScorched || pHelis[i]->bIsDrowning) {
				pHelis[i]->AutoPilot.SetCarMission(MISSION_HELI_FLEEPLAYER);
				pHelis[i] = nil;
			} else if (pHelis[i]->AutoPilot.GetCarMission() == MISSION_HELI_FLEEPLAYER &&
				AbsRef((FindPlayerCoors() - pHelis[i]->GetPosition()).Magnitude()) > 170.0f) {
				CWorld::Remove(pHelis[i]);
				delete pHelis[i];
				pHelis[i] = nil;
			}
		}

	// Find police helis to send away
	int32 numHelisLeft = numHelisRequired;
	for (int32 i = 0; i < NUM_HELIS; i++)
		if (pHelis[i] && pHelis[i]->AutoPilot.GetCarMission() != MISSION_HELI_FLEEPLAYER) {
			if (numHelisLeft > 0)
				numHelisLeft--;
			else {
				pHelis[i]->AutoPilot.SetCarMission(MISSION_HELI_FLEEPLAYER);
				pHelis[i]->m_fTargetHeight = pHelis[i]->m_fMinHeightAboveGround = 100.0f;
			}
		}
}

void
CHeli::AddSearchLight(
	const CVector &pos, const CVector &target, float radius, float intensity, uint32 id, uint8 unk1, uint8 unk2)
{
	aSearchLights[NumSearchLights].m_pos = pos;
	aSearchLights[NumSearchLights].m_target = target;
	aSearchLights[NumSearchLights].m_fRadius = radius;
	aSearchLights[NumSearchLights].m_fIntensity = intensity;
	aSearchLights[NumSearchLights].m_nId = id;
	aSearchLights[NumSearchLights].unk_2C = unk1;
	aSearchLights[NumSearchLights].unk_2D = unk2;
	NumSearchLights++;
}

void
CHeli::PreRenderAlways()
{
	CVector unused;
}

CHeli *
GenerateHeli(CEntity *target, bool catalina)
{
	CHeli *heli;
	CVector heliPos;
	int8 i;

	if (catalina)
		heli = new CHeli(MI_VCNMAV, RANDOM_VEHICLE);
	else
		heli = new CHeli(MI_POLMAV, RANDOM_VEHICLE);

	heliPos = target->GetPosition();
	float angle = (CGeneral::GetRandomNumber() & 0xFF) * 6.28f / 256.0f;
	heliPos.x += 250.0f * Cos(angle);
	heliPos.y += 250.0f * Sin(angle);
	if (heliPos.x < -2400.0f || heliPos.x > 1600.0f || heliPos.y < -2000.0f || heliPos.y > 2000.0f) {
		angle += PI;
		heliPos = target->GetPosition();
		heliPos.x += 250.0f * Cos(angle);
		heliPos.y += 250.0f * Sin(angle);
	}
	heliPos.z += 50.0f;
	heliPos.z = MaxF(CWorld::FindGroundZForCoord(heliPos.x, heliPos.y) + 20.0f, heliPos.z);
	heli->SetTranslate(heliPos.x, heliPos.y, heliPos.z);
	heli->SetStatus(STATUS_PHYSICS);
	heli->bIsLocked = true;

	for (i = 0; i < NUM_HELIS && CHeli::pHelis[i]; i++)
		;

	if (catalina) {
		heli->AutoPilot.SetCarMission(MISSION_31);
		heli->AutoPilot.SetTargetCar(heli, (CVehicle *)FindPlayerPed());
		heli->AutoPilot.SetCruiseSpeed(35);
	} else {
		heli->AutoPilot.SetCarMission(MISSION_HELI_ATTACKTARGETCAR);
		heli->AutoPilot.SetCruiseSpeed(70);
	}
	heli->m_fTargetHeight = 20.0f;
	heli->m_fMinHeightAboveGround = 12.0f;
	heli->AutoPilot.SetTargetCar(heli, (CVehicle *)target);
	if (catalina) {
		heli->m_fTargetHeight += 10.0f;
		heli->m_fMinHeightAboveGround += 15.0f;
	}
	heli->m_aWheelSpeed[1] = 0.165f;

	CWorld::Add(heli);
	heli->SetUpDriver();
	if (heli->pDriver)
		heli->pDriver->bCanBeShotInVehicle = false;

	return heli;
}

bool
CHeli::TestSniperCollision(CVector *line0, CVector *line1)
{
	bool hit = false;

	float z, length;
	{
		CVector line = *line1 - *line0;
		z = line.z;
		length = line.Magnitude();
	}
	if (z < 0.5f * length) {
		for (int32 i = 0; i < NUM_HELIS; i++) {
			//! @bug nothing sets this flag, bBulletProof was meant, as in TestBulletCollision
			if (pHelis[i] && !pHelis[i]->bPhysBulletProof) {
				CVector pilotPos = pHelis[i]->GetMatrix() * CVector(-0.43f, 1.49f, 1.5f);
				if (CCollision::DistToLine(line0, line1, &pilotPos) < 0.8f) {
					bool left = CGeneral::GetRandomNumberInRange(0, 2) == 0;
					pHelis[i]->m_fPlaneSteer = -0.05f + left * 0.1f;
					pHelis[i]->m_numSwat = 0;
					pHelis[i]->BlowUpCar(FindPlayerPed(), false);

					hit = true;
				}
			}
		}
	}
	return hit;
}

void
CHeli::SpecialHeliPreRender()
{
	int32 i;
	for (i = 0; i < NUM_HELIS; i++)
		if (pHelis[i])
			pHelis[i]->PreRenderAlways();
}

bool
CHeli::SendDownSwat()
{
	if (AutoPilot.GetTargetCar() == nil)
		return false;
	CVector targetPos = AutoPilot.GetTargetCar()->GetPosition();
	if (m_numSwat == 0)
		return false;
	if (bIsInWater)
		return false;
	if (!CStreaming::HasModelLoaded(MI_SWAT))
		return false;
	if (CGeneral::GetRandomNumber() & 0x7F)
		return false;
	if ((GetPosition() - targetPos).Magnitude() > 50.0f)
		return false;
	if (GetMoveSpeed().Magnitude() > 0.1f)
		return false;

	CVector pos;
	CMatrix mat(GetMatrix());
	pos = Multiply3x3(mat, FindSwatPositionRelativeToHeli(m_numSwat - 1));
	pos += GetPosition();

	float waterLevel;
	float groundZ = CWorld::FindGroundZFor3DCoord(pos.x, pos.y, pos.z, nil);
	if (Abs(targetPos.z - groundZ) < 2.5f &&
		!(CWaterLevel::GetWaterLevelNoWaves(pos.x, pos.y, pos.z, &waterLevel) && !(waterLevel < groundZ)) &&
		CRopes::RegisterRope((uint32)this + m_numSwat - 1, ROPE_SWAT, pos, nil, false)) {
		CCopPed *swat = (CCopPed *)CPopulation::AddPed(PEDTYPE_COP, 3, pos, 0, true);
		swat->bUsesCollision = false;
		swat->bUsesCollision = true;
		swat->m_pRopeEntity = this;
		if (swat->m_pRopeEntity)
			swat->m_pRopeEntity->RegisterReference(&swat->m_pRopeEntity);
		swat->m_nRopeID = (uint32)this + m_numSwat - 1;
		m_numSwat--;
		m_aSwatState[m_numSwat] = 255;
		CAnimManager::Instance()->BlendAnimation(
			(RslElementGroup *)swat->m_rslObject, ASSOCGRP_STD, ANIM_STD_ABSEIL, 4.0f);
		return true;
	}
	return false;
}

CVector
CHeli::FindSwatPositionRelativeToHeli(int32 n)
{
	switch (n) {
	case 3: return CVector(1.2f, 1.0f, -0.5f);
	case 2: return CVector(-1.2f, 1.0f, -0.5f);
	case 1: return CVector(1.2f, -1.0f, -0.5f);
	case 0: return CVector(-1.2f, -1.0f, -0.5f);
	default: return CVector(0.0f, 0.0f, 0.0f);
	}
}

void
CHeli::BlowUpCar(CEntity *culprit, bool unk)
{
	if (!bCanBeDamaged)
		return;

	// an AI pilot loses control first
	if (GetStatus() != STATUS_PLAYER && AutoPilot.GetCarMission() != MISSION_HELI_OUTOFCONTROL &&
		GetModelIndex() != MI_RCRAIDER && GetModelIndex() != MI_RCGOBLIN) {
		AutoPilot.SetCarMission(MISSION_HELI_OUTOFCONTROL);
		m_fHealth = 0.0f;
		return;
	}

	if (culprit == FindPlayerPed() || culprit == FindPlayerVehicle()) {
		CWorld::Players[CWorld::PlayerInFocus].m_nHavocLevel += 20;
		CWorld::Players[CWorld::PlayerInFocus].m_fMediaAttention += 10.0f;
		CStats::PropertyDestroyed += CGeneral::GetRandomNumber() % 6000 + 4000;
	}

	if (GetStatus() == STATUS_PLAYER) {
		bIsVisible = false;
		bUsesCollision = false;
		GetMoveSpeed().x = GetMoveSpeed().y = GetMoveSpeed().z = 0.0f;
		m_vecTurnSpeed.x = m_vecTurnSpeed.y = m_vecTurnSpeed.z = 0.0f;
	}
	SetStatus(STATUS_WRECKED);
	bRenderScorched = true;
	m_nTimeOfDeath = CTimer::GetTimeInMilliseconds();
	Damage.FuckCarCompletely();

	if (m_modelIndex != MI_RCRAIDER && m_modelIndex != MI_RCGOBLIN) {
		SetBumperDamage(CAR_BUMP_FRONT, VEHBUMPER_FRONT);
		SetBumperDamage(CAR_BUMP_REAR, VEHBUMPER_REAR);
		SetDoorDamage(CAR_BONNET, DOOR_BONNET);
		SetDoorDamage(CAR_BOOT, DOOR_BOOT);
		SetDoorDamage(CAR_DOOR_LF, DOOR_FRONT_LEFT);
		SetDoorDamage(CAR_DOOR_RF, DOOR_FRONT_RIGHT);
		SetDoorDamage(CAR_DOOR_LR, DOOR_REAR_LEFT);
		SetDoorDamage(CAR_DOOR_RR, DOOR_REAR_RIGHT);
		SpawnFlyingComponent(CAR_WHEEL_LF, COMPGROUP_WHEEL);
		RslElement *element = 0;
		RslNodeForAllObjects(m_aCarNodes[CAR_WHEEL_LF], GetCurrentElementObjectCB, &element);
		if (element)
			RslElementSetFlags(element, 0);
	}

	m_fHealth = 0.0f;
	m_nBombTimer = 0;
	m_bombType = CARBOMB_NONE;

	TheCamera.CamShake(0.4f, GetPosition().x, GetPosition().y, GetPosition().z);

	// kill driver and passengers
	CVector pos = GetPosition();
	KillPedsInVehicle(culprit);

	unk_2C2 = 0;
	bEngineOn = false;
	bLightsOn = false;
	m_bSirenOrAlarm = false;
	SetTaxiLight(false);
	if (bIsAmbulanceOnDuty) {
		bIsAmbulanceOnDuty = false;
		CCarCtrl::NumAmbulancesOnDuty--;
	}
	if (bIsFireTruckOnDuty) {
		bIsFireTruckOnDuty = false;
		CCarCtrl::NumFiretrucksOnDuty--;
	}
	ChangeLawEnforcerState(false);

	gFireManager.StartFire(this, culprit, 0.8f, true, true);
	CDarkel::RegisterCarBlownUpByPlayer(this);
	if (m_modelIndex == MI_RCRAIDER || m_modelIndex == MI_RCGOBLIN)
		CExplosion::AddExplosion(this, culprit, EXPLOSION_RC, GetPosition(), 0, true, true, false);
	else
		CExplosion::AddExplosion(this, culprit, EXPLOSION_HELI, GetPosition(), 0, true, true, false);
}

void
CHeli::OpenAllDoors()
{
	CVehicleModelInfo *mi = (CVehicleModelInfo *)CModelInfo::GetModelInfo(CEntity::GetModelIndex());

	if (!IsDoorMissing(DOOR_FRONT_LEFT))
		OpenDoor(CAR_DOOR_LF, DOOR_FRONT_LEFT, 0.0f);
	if (mi->m_numDoors > 1) {
		if (!IsDoorMissing(DOOR_FRONT_RIGHT))
			OpenDoor(CAR_DOOR_RF, DOOR_FRONT_RIGHT, 0.0f);
		if (mi->m_numDoors > 2) {
			if (!IsDoorMissing(DOOR_REAR_LEFT))
				OpenDoor(CAR_DOOR_LR, DOOR_REAR_LEFT, 0.0f);
			if (!IsDoorMissing(DOOR_REAR_RIGHT))
				OpenDoor(CAR_DOOR_RR, DOOR_REAR_RIGHT, 0.0f);
		}
	}
}

bool
CHeli::TestRocketCollision(CVector *rocketPos, CVector *rocketSpeed)
{
	bool hit = false;

	for (int32 i = 0; i < NUM_HELIS; i++) {
		if (pHelis[i] && !pHelis[i]->GetExplosionProof()) {
			CVector dist;
			dist = *rocketPos - pHelis[i]->GetPosition();
			if (dist.MagnitudeSqr() < SQR(8.0f)) {
				CColModel *colModel = pHelis[i]->GetColModel();
				CMatrix inverse;
				Invert(pHelis[i]->GetMatrix(), inverse);
				CVector pos = inverse * *rocketPos;
				CVector nextPos = inverse * (*rocketSpeed + *rocketPos);
				bool collision = false;
				for (int32 j = 0; j < colModel->numSpheres; j++) {
					float radiusSqr = colModel->GetSphere(j).radius;
					radiusSqr *= radiusSqr;
					if ((CVector(colModel->GetSphere(j).center) - pos).MagnitudeSqr() < radiusSqr ||
						(CVector(colModel->GetSphere(j).center) - nextPos).MagnitudeSqr() < radiusSqr) {
						collision = true;
						break;
					}
				}
				if (collision) {
					pHelis[i]->m_numSwat = 0;
					bool left = CGeneral::GetRandomNumberInRange(0, 2) == 0;
					pHelis[i]->m_fPlaneSteer = -0.05f + left * 0.1f;
					pHelis[i]->unk_820 = 3;
					pHelis[i]->m_nExplosionTimer = CTimer::GetTimeInMilliseconds() + 10000;
					hit = true;
				}
			}
		}
	}
	return hit;
}

bool
CHeli::TestBulletCollision(CVector *line0, CVector *line1, CVector *bulletPos, int32 damage, uint32 weapon)
{
	bool hit = false;

	for (int32 i = 0; i < NUM_HELIS; i++)
		if (pHelis[i] && !pHelis[i]->bBulletProof) {
			CVector dist;
			CVector heliPos = pHelis[i]->GetPosition();
			if (CCollision::DistToLine(line0, line1, &heliPos) < 5.0f) {
				// Find bullet position
				float distToHeli = (pHelis[i]->GetPosition() - *line0).Magnitude();
				float length = (*line1 - *line0).Magnitude();
				*bulletPos = *line0 + MaxR(distToHeli - 5.0f, 1.0f) / length * (*line1 - *line0);

				pHelis[i]->m_nBulletDamage += damage;

				if (pHelis[i]->m_heliType == HELI_TYPE_CATALINA && pHelis[i]->m_nBulletDamage > 400 ||
					pHelis[i]->m_heliType != HELI_TYPE_CATALINA && pHelis[i]->m_nBulletDamage > 500) {
					pHelis[i]->m_numSwat = 0;
					bool left = CGeneral::GetRandomNumberInRange(0, 2) == 0;
					pHelis[i]->m_fPlaneSteer = -0.05f + left * 0.1f;
					pHelis[i]->BlowUpCar(FindPlayerPed(), false);
				}

				hit = true;
			}
		}
	return hit;
}

bool
CHeli::IsDoorMissing(eDoors door)
{
	uint8 status = Damage.GetDoorStatus(door);
	return status == DOOR_STATUS_MISSING;
}

bool
CHeli::CanPedJumpOutCar()
{
	if (GetUp().z < 0.3f)
		return false;
	return true;
}
