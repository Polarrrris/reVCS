// cAudioManager: sounds of the vehicles of the other players in a network game (entity type 7, new in VCS; the PS2
// version has no network game). Name of the file ours; the code stands between CPhysical and CRenderer in the
// executable. Copies of the functions in AudioVehicles.cpp that take everything from the received state: what the state
// does not have (engine on or off, alarm, bombs, one-shots) is missing here
#include "audiomanager.h"
#include "audiosamples.h"
#include "sampman.h"
#include "handling.h"
#include "modelinfo.h"
#include "netped.h"
#include "surface.h"
#include "vehicle.h"
class CGame {
public:
	static int32 currArea;
}; // see MusicManager.cpp
extern const bool8 HornPattern[8][44]; // AudioVehicles.cpp

// not 0: on the ground
inline uint8
WheelTimer(CNetVehicle *veh, int32 wheel)
{
	return veh->GetState()->m_aWheelTimer[(uint8)wheel];
}
inline uint32
WheelState(CNetVehicle *veh, int32 wheel)
{
	return veh->GetState()->m_aWheelState[wheel];
} // tWheelState
inline uint8
Surface(CNetVehicle *veh)
{
	return veh->GetState()->m_aWheelColPoints[0].surfaceA.type;
}

// 0x4B86A0, index is the sample bank - 4. Not the table of AudioVehicles.cpp
static const struct {
	int32 m_nIdle, m_nRev;
} aNetEngineSamples[] = {
	{ 58, 81 },
	{ 54, 76 },
	{ 54, 76 },
	{ 58, 81 },
	{ 64, 87 },
	{ 54, 76 },
	{ 54, 76 },
	{ 58, 81 },
	{ 58, 81 },
	{ 58, 81 },
	{ 58, 81 },
	{ 52, 74 },
	{ 52, 74 },
	{ 52, 74 },
	{ 52, 74 },
	{ 52, 74 },
	{ 62, 85 },
	{ 62, 85 },
	{ 62, 85 },
	{ 62, 85 },
	{ 58, 81 },
	{ 65, 88 },
	{ 65, 88 },
	{ 65, 88 },
};

void
cAudioManager::ProcessNetVehicle(CPhysical *phys)
{
	CNetVehicle *veh = (CNetVehicle *)phys;
	if (veh->m_pStates->m_nPlayer == gNetGame.m_pLocalPlayer->m_number)
		return;
	cNetVehicleParams params;
	switch (CGame::currArea) {
	case 0:
	case 2:
	case 4:
	case 13:
	case 14:
	case 15:
	case 16: break;
	default: return;
	}
	CVehicleModelInfo *mi = (CVehicleModelInfo *)CModelInfo::GetModelInfo(veh->m_modelIndex);
	tHandlingData *handling = mi->m_pHandling;
	m_sQueueSample.m_vecPos = veh->GetPosition();
	params.m_bDistanceCalculated = FALSE;
	params.m_fDistance = GetDistanceSquared(m_sQueueSample.m_vecPos);
	params.m_pVehicle = veh;
	params.m_nIndex = veh->m_modelIndex - 170;
	params.m_pTransmission = nil;
	if (handling)
		params.m_pTransmission = &handling->Transmission;
	params.m_nIndex = veh->m_modelIndex - 170;
	params.m_fVelocityChange = params.m_pVehicle->GetState()->m_vecMoveSpeed.Magnitude();
	if (params.m_pVehicle->m_pStates->IsA(AutomobileType))
		params.m_VehicleType = VEHICLE_TYPE_CAR;
	else if (params.m_pVehicle->m_pStates->IsA(BikeType))
		params.m_VehicleType = VEHICLE_TYPE_BIKE;
	else if (params.m_pVehicle->m_pStates->IsA(BoatType))
		params.m_VehicleType = VEHICLE_TYPE_BOAT;
	else if (params.m_pVehicle->m_pStates->IsA(HeliType))
		params.m_VehicleType = VEHICLE_TYPE_HELI;
	else if (params.m_pVehicle->m_pStates->IsA(AirplaneType))
		params.m_VehicleType = VEHICLE_TYPE_PLANE;
	else if (params.m_pVehicle->m_pStates->IsA(BicycleType))
		params.m_VehicleType = VEHICLE_TYPE_BICYCLE;
	else if (params.m_pVehicle->m_pStates->IsA(QuadType))
		params.m_VehicleType = VEHICLE_TYPE_QUAD;
	switch (params.m_VehicleType) {
	case VEHICLE_TYPE_BIKE:
		UpdateNetGasPedalAudio(params.m_pVehicle, params.m_VehicleType);
		if (ProcessNetVehicleRoadNoise(params)) {
			ProcessNetVehicleSkidding(params);
			ProcessNetVehicleHorn(params);
			ProcessNetVehicleSiren(params);
			ProcessNetEngineDamage(params);
			ProcessNetVehicleEngine(params);
			ProcessNetVehicleFlatTyre(params);
		}
		veh->m_fVelocityChangeForAudio = params.m_fVelocityChange;
		break;
	case VEHICLE_TYPE_CAR:
		UpdateNetGasPedalAudio(params.m_pVehicle, params.m_VehicleType);
		if (ProcessNetVehicleRoadNoise(params)) {
			ProcessNetReverseGear(params);
			ProcessNetVehicleSkidding(params);
			ProcessNetVehicleFlatTyre(params);
			ProcessNetVehicleHorn(params);
			ProcessNetVehicleSiren(params);
			ProcessNetVehicleEngine(params);
			ProcessNetEngineDamage(params);
			ProcessNetVehicleDoors(params);
		}
		veh->m_fVelocityChangeForAudio = params.m_fVelocityChange;
		break;
	default: break;
	}
}

void
cAudioManager::UpdateNetGasPedalAudio(CNetVehicle *veh, int32 vehType)
{
	float gasPedal = Abs(veh->GetState()->m_fGasPedal);
	float *gasPedalAudioPtr = &veh->m_fGasPedalAudio;
	if (*gasPedalAudioPtr < gasPedal)
		*gasPedalAudioPtr = Min(*gasPedalAudioPtr + 0.09f, gasPedal);
	else
		*gasPedalAudioPtr = Max(*gasPedalAudioPtr - 0.07f, gasPedal);
}

bool
cAudioManager::ProcessNetVehicleEngine(cNetVehicleParams &params)
{
	bool isGolfCart = false, isMoped = false;
	float modificator;
	uint32 freq = 0;
	float traction = 0.0f;
	uint8 currentGear, vol, wheelsOnGround, wheelsOnGroundPrev;
	float *gasPedalAudioPtr;
	if (params.m_fDistance < 37.0f * 37.0f) {
		CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
		if (params.m_pTransmission) {
			switch (params.m_pVehicle->m_modelIndex) {
			case 229:
			case -968:
			case -969:
				isMoped = true;
				currentGear = params.m_pTransmission->nNumberOfGears;
				break;
			case -1000:
			case 174:
			case 184:
			case 208:
				isGolfCart = true;
				currentGear = params.m_pTransmission->nNumberOfGears;
				break;
			default: currentGear = params.m_pVehicle->GetState()->m_nCurrentGear; break;
			}
			switch (params.m_VehicleType) {
			case VEHICLE_TYPE_CAR:
				wheelsOnGround = 4;
				wheelsOnGroundPrev = 4;
				gasPedalAudioPtr = &params.m_pVehicle->m_fGasPedalAudio;
				break;
			case VEHICLE_TYPE_BIKE:
				wheelsOnGround = 2;
				wheelsOnGroundPrev = 2;
				gasPedalAudioPtr = &params.m_pVehicle->m_fGasPedalAudio;
				break;
			default: return true;
			}
			if (wheelsOnGround > 0) {
				if (params.m_pVehicle->GetState()->bIsHandbrakeOn && (!isMoped || !isGolfCart)) {
					if (params.m_fVelocityChange == 0.0f)
						traction = 0.9f;
				} else if (params.m_pVehicle->GetState()->m_nStatus == STATUS_SIMPLE || isMoped || isGolfCart)
					traction = 0.0f;
				else {
					switch (params.m_pTransmission->nDriveType) {
					case 'R':
						if (params.m_VehicleType == VEHICLE_TYPE_BIKE) {
							if (WheelState(params.m_pVehicle, 1) == WHEEL_STATE_SPINNING)
								traction += 0.2f;
						} else {
							if (WheelState(params.m_pVehicle, 1) == WHEEL_STATE_SPINNING)
								traction += 0.1f;
							if (WheelState(params.m_pVehicle, 3) == WHEEL_STATE_SPINNING)
								traction += 0.1f;
						}
						break;
					case 'F':
						if (params.m_VehicleType == VEHICLE_TYPE_BIKE) {
							if (WheelState(params.m_pVehicle, 0) == WHEEL_STATE_SPINNING)
								traction += 0.2f;
						} else {
							if (WheelState(params.m_pVehicle, 0) == WHEEL_STATE_SPINNING)
								traction += 0.1f;
							if (WheelState(params.m_pVehicle, 2) == WHEEL_STATE_SPINNING)
								traction += 0.1f;
						}
						break;
					case '4':
						if (params.m_VehicleType == VEHICLE_TYPE_BIKE) {
							for (uint8 i = 0; i < 2; i++)
								if (WheelState(params.m_pVehicle, i) == WHEEL_STATE_SPINNING)
									traction += 0.1f;
						} else {
							for (uint8 i = 0; i < 4; i++)
								if (WheelState(params.m_pVehicle, i) == WHEEL_STATE_SPINNING)
									traction += 0.05f;
						}
						break;
					}
				}
				if (params.m_pTransmission->fMaxVelocity > 0.0f) {
					//! GUESS: an empty macro (debug output of another build?): the original has a barrier for the first
					//! cse pass here
					do {
					} while (0);
					if (isMoped || isGolfCart)
						modificator = Min(1.0f, Abs(params.m_fVelocityChange / params.m_pTransmission->fMaxVelocity));
					else if (currentGear != 0) {
						float shift = params.m_pTransmission->Gears[currentGear].fShiftDownVelocity;
						modificator = MinF(
							(params.m_fVelocityChange - shift) / params.m_pTransmission->fMaxVelocity * 2.5f, 1.0f);
						if (traction == 0.0f && params.m_pVehicle->GetState()->m_nStatus != STATUS_SIMPLE &&
							params.m_fVelocityChange < params.m_pTransmission->Gears[1].fShiftUpVelocity)
							traction = 0.7f;
						modificator = (1.0f - traction) * modificator + traction * *gasPedalAudioPtr * 0.95f;
					} else {
						float shift = params.m_pTransmission->Gears[0].fShiftDownVelocity;
						modificator = MinF(1.0f -
								Abs((params.m_fVelocityChange - shift) / params.m_pTransmission->fMaxReverseVelocity),
							1.0f);
					}
				} else
					modificator = 0.0f;
			} else {
				if (wheelsOnGroundPrev > 0)
					*gasPedalAudioPtr *= 0.4f;
				modificator = *gasPedalAudioPtr;
			}
			if (currentGear == 0 && wheelsOnGround > 0) {
				if (params.m_VehicleType == VEHICLE_TYPE_BIKE)
					freq = 22050;
				else
					freq = (uint32)(modificator * 13000.0f) + 14000;
			} else {
				freq = (uint32)(modificator * 18000.0f) + 14000;
				freq += currentGear * 1200;
			}
			if (modificator < 0.75f)
				vol = modificator * 20.0f + 90.0f;
			else
				vol = 105;
		} else {
			modificator = 0.0f;
			vol = 90;
		}
		if (isGolfCart) {
			vol = modificator * 100.0f;
			freq = (uint32)(modificator * 2130.0f) + 4270;
			m_sQueueSample.m_nCounter = 2;
		}
		m_sQueueSample.m_nVolume = ComputeVolume(vol, 37.0f, m_sQueueSample.m_fDistance);
		if (m_sQueueSample.m_nVolume > 0) {
			if (!isGolfCart) {
				CBaseModelInfo *mi = CModelInfo::GetModelInfo(params.m_pVehicle->m_modelIndex);
				uint32 bank = SampleData(mi)->m_nBank - 4;
				if (params.m_pVehicle->GetState()->m_nStatus == STATUS_SIMPLE) {
					if (modificator < 0.02f) {
						m_sQueueSample.m_nSampleIndex = aNetEngineSamples[bank].m_nIdle;
						freq = (uint32)(modificator * 10000.0f) + 22050;
						m_sQueueSample.m_nCounter = 52;
					} else {
						m_sQueueSample.m_nSampleIndex = SampleData(mi)->m_nAccelerationSampleIndex;
						m_sQueueSample.m_nCounter = 2;
					}
				} else {
					if (params.m_pVehicle->GetState()->m_fGasPedal < 0.02f) {
						m_sQueueSample.m_nSampleIndex = aNetEngineSamples[bank].m_nIdle;
						freq = (uint32)(modificator * 10000.0f) + 22050;
						m_sQueueSample.m_nCounter = 52;
					} else {
						m_sQueueSample.m_nSampleIndex = SampleData(mi)->m_nAccelerationSampleIndex;
						m_sQueueSample.m_nCounter = 2;
					}
				}
			}
			if (isGolfCart) {
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_nSampleIndex = 74;
				m_sQueueSample.m_nFrequency = freq + 20 * m_sQueueSample.m_nEntityIndex % 100;
			} else {
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_nFrequency = freq + 100 * m_sQueueSample.m_nEntityIndex % 1000;
			}
			m_sQueueSample.m_nPriority = 3;
			m_sQueueSample.m_bIs2D = FALSE;
			if (m_sQueueSample.m_nSampleIndex == 64 || m_sQueueSample.m_nSampleIndex == 87)
				m_sQueueSample.m_nFrequency >>= 1;
			m_sQueueSample.m_fSpeedMultiplier = 6.0f;
			m_sQueueSample.m_nLoopCount = 0;
			m_sQueueSample.m_bStatic = FALSE;
			m_sQueueSample.m_MaxDistance = 37.0f;
			m_sQueueSample.m_nFramesToPlay = 8;
			m_sQueueSample.m_bReflections = FALSE;
			AudioManager.AddSampleToRequestedQueue();
		}
		return true;
	}
	return false;
}

bool
cAudioManager::ProcessNetReverseGear(cNetVehicleParams &params)
{
	if (params.m_fDistance < 30.0f * 30.0f) {
		if (params.m_pVehicle->m_modelIndex == -1000)
			return true;
		if (params.m_pVehicle->GetState()->m_fGasPedal < 0.0f || params.m_pVehicle->GetState()->m_nCurrentGear == 0) {
			CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
			float maxVelocity = params.m_pTransmission->fMaxReverseVelocity;
			float modificator = params.m_fVelocityChange / maxVelocity;
			if (modificator < 0.0f)
				modificator = -modificator;
			uint8 vol = modificator * 24.0f;
			m_sQueueSample.m_nVolume = ComputeVolume(vol, 30.0f, m_sQueueSample.m_fDistance);
			if (m_sQueueSample.m_nVolume > 0) {
				if (params.m_pVehicle->GetState()->m_fGasPedal < 0.0f) {
					m_sQueueSample.m_nCounter = 61;
					m_sQueueSample.m_nSampleIndex = 240;
				} else {
					m_sQueueSample.m_nCounter = 62;
					m_sQueueSample.m_nSampleIndex = 241;
				}
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_bIs2D = FALSE;
				m_sQueueSample.m_nPriority = 3;
				m_sQueueSample.m_nFrequency = (uint32)(modificator * 6000.0f) + 7000;
				m_sQueueSample.m_nLoopCount = 0;
				m_sQueueSample.m_fSpeedMultiplier = 3.0f;
				m_sQueueSample.m_MaxDistance = 30.0f;
				m_sQueueSample.m_bStatic = FALSE;
				m_sQueueSample.m_nFramesToPlay = 5;
				m_sQueueSample.m_bReflections = FALSE;
				AudioManager.AddSampleToRequestedQueue();
			}
		}
		return true;
	}
	return false;
}

static inline CVector
GetTurnSpeed(CNetVehicle *veh)
{
	return veh->GetState()->m_vecTurnSpeed;
}
float
cAudioManager::GetNetVehicleDriveWheelSkidValue(
	CNetVehicle *veh, tWheelState wheelState, float gasPedalAudio, cTransmission *transmission, float velocityChange)
{
	float relativeVelChange = 0.0f;
	switch (wheelState) {
	case WHEEL_STATE_SPINNING:
		if (gasPedalAudio > 0.4f) {
			relativeVelChange = (gasPedalAudio - 0.4f) * 1.6666666f;
			relativeVelChange *= 0.75f;
		}
		break;
	case WHEEL_STATE_FIXED: {
		if (gasPedalAudio > 0.4f)
			gasPedalAudio = (gasPedalAudio - 0.4f) * 1.6666666f;
		velocityChange = Abs(velocityChange);
		if (velocityChange > 0.04f)
			relativeVelChange = Min(1.0f, velocityChange / transmission->fMaxVelocity);
		if (gasPedalAudio > relativeVelChange)
			relativeVelChange = gasPedalAudio;
		break;
	}
	case WHEEL_STATE_SKIDDING: relativeVelChange = Min(1.0f, Abs(velocityChange) / transmission->fMaxVelocity); break;
	default: break;
	}
	return Max(relativeVelChange, Min(1.0f, Abs(GetTurnSpeed(veh).z) * 20.0f));
}

float
cAudioManager::GetNetVehicleNonDriveWheelSkidValue(
	CNetVehicle *veh, tWheelState wheelState, cTransmission *transmission, float velocityChange)
{
	float relativeVelChange = 0.0f;
	if (wheelState == WHEEL_STATE_SKIDDING)
		relativeVelChange = Min(1.0f, Abs(velocityChange) / transmission->fMaxVelocity);
	return Max(relativeVelChange, Min(1.0f, Abs(GetTurnSpeed(veh).z) * 20.0f));
}

bool
cAudioManager::ProcessNetVehicleSkidding(cNetVehicleParams &params)
{
	uint8 numWheels, wheelsOnGround = 0;
	float gasPedalAudio, newSkidVal = 0.0f, skidVal = 0.0f;
	if (params.m_fDistance < 40.0f * 40.0f) {
		switch (params.m_VehicleType) {
		case VEHICLE_TYPE_CAR:
			for (int32 i = 0; i < 4; i++)
				if (WheelTimer(params.m_pVehicle, i))
					wheelsOnGround++;
			numWheels = 4;
			gasPedalAudio = params.m_pVehicle->m_fGasPedalAudio;
			break;
		case VEHICLE_TYPE_BIKE:
			for (int32 i = 0; i < 2; i++)
				if (WheelTimer(params.m_pVehicle, i))
					wheelsOnGround++;
			numWheels = 2;
			gasPedalAudio = params.m_pVehicle->m_fGasPedalAudio;
			break;
		default: return true;
		}
		if (wheelsOnGround > 0) {
			CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
			for (uint8 i = 0; i < numWheels; i++) {
				tWheelState wheelState = (tWheelState)WheelState(params.m_pVehicle, i);
				if (wheelState == WHEEL_STATE_NORMAL)
					continue;
				cTransmission *transmission = params.m_pTransmission;
				switch (transmission->nDriveType) {
				case 'R':
					if (i == 1 || i == 3)
						newSkidVal = GetNetVehicleDriveWheelSkidValue(
							params.m_pVehicle, wheelState, gasPedalAudio, transmission, params.m_fVelocityChange);
					else
						newSkidVal = GetNetVehicleNonDriveWheelSkidValue(
							params.m_pVehicle, wheelState, transmission, params.m_fVelocityChange);
					break;
				case 'F':
					if (i == 0 || i == 2)
						newSkidVal = GetNetVehicleDriveWheelSkidValue(
							params.m_pVehicle, wheelState, gasPedalAudio, transmission, params.m_fVelocityChange);
					else
						newSkidVal = GetNetVehicleNonDriveWheelSkidValue(
							params.m_pVehicle, wheelState, transmission, params.m_fVelocityChange);
					break;
				case '4':
					newSkidVal = GetNetVehicleDriveWheelSkidValue(
						params.m_pVehicle, wheelState, gasPedalAudio, transmission, params.m_fVelocityChange);
					break;
				default: break;
				}
				if (newSkidVal > skidVal)
					skidVal = newSkidVal;
			}
			if (skidVal > 0.0f) {
				uint8 vol = skidVal * 55.0f;
				m_sQueueSample.m_nVolume = ComputeVolume(vol, 40.0f, m_sQueueSample.m_fDistance);
				if (m_sQueueSample.m_nVolume > 0) {
					m_sQueueSample.m_nCounter = 3;
					switch (Surface(params.m_pVehicle)) {
					case 2:
					case 25:
						m_sQueueSample.m_nSampleIndex = 239;
						m_sQueueSample.m_nFrequency = skidVal * 13000.0f + 35000.0f;
						m_sQueueSample.m_nVolume >>= 2;
						if (m_sQueueSample.m_nVolume == 0)
							return true;
						break;
					case 3:
					case 4:
					case 18:
					case SURFACE_WATER:
					case 33:
						m_sQueueSample.m_nSampleIndex = 175;
						m_sQueueSample.m_nFrequency = skidVal * 3000.0f + 5000.0f;
						break;
					default:
						m_sQueueSample.m_nSampleIndex = 260;
						m_sQueueSample.m_nFrequency = skidVal * 5000.0f + 11000.0f;
						if (params.m_VehicleType == VEHICLE_TYPE_BIKE)
							m_sQueueSample.m_nFrequency += 2000;
						break;
					}
					m_sQueueSample.m_nBankIndex = SFX_BANK_0;
					m_sQueueSample.m_bIs2D = FALSE;
					m_sQueueSample.m_nPriority = 8;
					m_sQueueSample.m_nLoopCount = 0;
					m_sQueueSample.m_fSpeedMultiplier = 3.0f;
					m_sQueueSample.m_MaxDistance = 40.0f;
					m_sQueueSample.m_bStatic = FALSE;
					m_sQueueSample.m_nFramesToPlay = 3;
					m_sQueueSample.m_bReflections = FALSE;
					AudioManager.AddSampleToRequestedQueue();
				}
			}
		}
		return true;
	}
	return false;
}

bool
cAudioManager::ProcessNetVehicleRoadNoise(cNetVehicleParams &params)
{
	uint8 wheelsOnGround = 0;
	if (params.m_fDistance < 70.0f * 70.0f) {
		switch (params.m_VehicleType) {
		case VEHICLE_TYPE_CAR:
			for (int32 i = 0; i < 4; i++)
				if (WheelTimer(params.m_pVehicle, i))
					wheelsOnGround++;
			break;
		case VEHICLE_TYPE_BIKE:
			for (int32 i = 0; i < 2; i++)
				if (WheelTimer(params.m_pVehicle, i))
					wheelsOnGround++;
			break;
		default: wheelsOnGround = 4; break;
		}
		if (params.m_pTransmission != nil && wheelsOnGround > 0) {
			float velChange = Abs(params.m_fVelocityChange);
			if (velChange > 0.0f) {
				CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
				uint8 vol = Min(1.0f, velChange / (params.m_pTransmission->fMaxVelocity * 0.5f)) * 30.0f;
				m_sQueueSample.m_nVolume = ComputeVolume(vol, 70.0f, m_sQueueSample.m_fDistance);
				if (m_sQueueSample.m_nVolume > 0) {
					m_sQueueSample.m_nCounter = 0;
					m_sQueueSample.m_nBankIndex = SFX_BANK_0;
					m_sQueueSample.m_bIs2D = FALSE;
					m_sQueueSample.m_nPriority = 3;
					if (Surface(params.m_pVehicle) == SURFACE_WATER) {
						m_sQueueSample.m_nSampleIndex = 20;
						m_sQueueSample.m_nFrequency = 6050u * vol / 30 + 16000;
					} else {
						m_sQueueSample.m_nSampleIndex = 244;
						float multiplier = m_sQueueSample.m_fDistance / 70.0f * 0.5f;
						uint32 freq = SampleManager.GetSampleBaseFrequency(244);
						m_sQueueSample.m_nFrequency = 3 * freq / 4 + (uint32)(multiplier * freq);
					}
					m_sQueueSample.m_nLoopCount = 0;
					m_sQueueSample.m_fSpeedMultiplier = 6.0f;
					m_sQueueSample.m_MaxDistance = 70.0f;
					m_sQueueSample.m_bStatic = FALSE;
					m_sQueueSample.m_nFramesToPlay = 4;
					m_sQueueSample.m_bReflections = FALSE;
					AudioManager.AddSampleToRequestedQueue();
				}
			}
		}
		return true;
	}
	return false;
}

bool
cAudioManager::ProcessNetEngineDamage(cNetVehicleParams &params)
{
	uint8 vol;
	if (params.m_fDistance < 30.0f * 30.0f) {
		if (params.m_pVehicle->m_modelIndex == -1000)
			return true;
		if (params.m_pVehicle->GetState()->m_nStatus == STATUS_WRECKED)
			return true;
		if (params.m_pVehicle->GetState()->m_fHealth >= 390.0f)
			return true;
		if (params.m_pVehicle->GetState()->m_fHealth < 250.0f) {
			m_sQueueSample.m_nSampleIndex = 68;
			m_sQueueSample.m_nPriority = 7;
			m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(68);
			vol = 60;
		} else {
			vol = 30;
			m_sQueueSample.m_nSampleIndex = 220;
			m_sQueueSample.m_nPriority = 7;
			m_sQueueSample.m_nFrequency = 27000;
		}
		CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
		m_sQueueSample.m_nVolume = ComputeVolume(vol, 30.0f, m_sQueueSample.m_fDistance);
		if (m_sQueueSample.m_nVolume > 0) {
			m_sQueueSample.m_nCounter = 28;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_bIs2D = FALSE;
			m_sQueueSample.m_nLoopCount = 0;
			m_sQueueSample.m_fSpeedMultiplier = 2.0f;
			m_sQueueSample.m_MaxDistance = 30.0f;
			m_sQueueSample.m_bStatic = FALSE;
			m_sQueueSample.m_nFramesToPlay = 3;
			m_sQueueSample.m_bReflections = FALSE;
			AudioManager.AddSampleToRequestedQueue();
		}
		return true;
	}
	return false;
}

//! @bug 0x378 lies behind the end of the state of a car (0x370): the status of the doors is read where the state has
//! none
struct tNetDoorStatus {
	uint8 unk_0[0x378];
	uint8 m_status[6];
};
inline uint8
DoorStatus(CNetVehicle *veh, int32 door)
{
	return ((tNetDoorStatus *)veh->GetState())->m_status[door];
}
inline tNetDoorState &
DoorState(CNetVehicle *veh, int32 door)
{
	return ((cNetFourWheelerState *)veh->GetState())->m_doors[door];
}
inline cNetFourWheelerStates::tDoor &
DoorLimits(CNetVehicle *veh, int32 door)
{
	return ((cNetFourWheelerStates *)veh->m_pStates)->m_doors[door];
}
bool
cAudioManager::ProcessNetVehicleDoors(cNetVehicleParams &params)
{
	if (params.m_fDistance < 40.0f * 40.0f) {
		CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
		for (uint8 i = 0; i < 6; i++) {
			CNetVehicle *veh = params.m_pVehicle;
			if (DoorStatus(veh, i) == DOOR_STATUS_SWINGING) {
				float angle = DoorState(veh, i).m_fAngle;
				cNetFourWheelerStates::tDoor &limits = DoorLimits(veh, i);
				if (angle > limits.m_fMaxAngle || angle < limits.m_fMinAngle) {
					float velocity = Abs(DoorState(veh, i).m_fAngVel);
					if (velocity > 0.0035f) {
						if (velocity > 0.3f)
							velocity = 0.3f;
						uint8 vol = velocity * (100.0f / 0.3f);
						m_sQueueSample.m_nVolume = ComputeVolume(vol, 40.0f, m_sQueueSample.m_fDistance);
						if (m_sQueueSample.m_nVolume > 0) {
							m_sQueueSample.m_nCounter = i + 6;
							m_sQueueSample.m_nSampleIndex = m_anRandomTable[1] % 4 + 99;
							m_sQueueSample.m_nFrequency =
								SampleManager.GetSampleBaseFrequency(m_sQueueSample.m_nSampleIndex) +
								RandomDisplacement(1000);
							m_sQueueSample.m_nBankIndex = SFX_BANK_0;
							m_sQueueSample.m_MaxDistance = 40.0f;
							m_sQueueSample.m_nPriority = 10;
							m_sQueueSample.m_bIs2D = FALSE;
							m_sQueueSample.m_fSpeedMultiplier = 1.0f;
							m_sQueueSample.m_nLoopCount = 1;
							m_sQueueSample.m_bStatic = TRUE;
							m_sQueueSample.m_bReflections = TRUE;
							AudioManager.AddSampleToRequestedQueue();
						}
					}
				}
			}
		}
		return true;
	}
	return false;
}

// Compares the state of the wheel (spinning) with WHEEL_STATUS_BURST, also 1: the state has nothing about burst tyres
bool
cAudioManager::ProcessNetVehicleFlatTyre(cNetVehicleParams &params)
{
	uint8 i;
	bool wheelBurst = false;
	if (params.m_fDistance < 30.0f * 30.0f) {
		switch (params.m_VehicleType) {
		case VEHICLE_TYPE_CAR:
			for (i = 0; i < 4; i++) {
				if (WheelState(params.m_pVehicle, i) == WHEEL_STATUS_BURST &&
					(float)WheelTimer(params.m_pVehicle, i) > 0.0f) {
					wheelBurst = true;
					break;
				}
			}
			if (!wheelBurst)
				return true;
			break;
		case VEHICLE_TYPE_BIKE:
			for (i = 0; i < 2; i++) {
				if (WheelState(params.m_pVehicle, i) == WHEEL_STATUS_BURST &&
					(float)WheelTimer(params.m_pVehicle, i) > 0.0f) {
					wheelBurst = true;
					break;
				}
			}
			if (!wheelBurst)
				return true;
			break;
		default: return true;
		}
		float modifier = Min(1.0f, Abs(params.m_fVelocityChange) / (0.3f * params.m_pTransmission->fMaxVelocity));
		if (modifier > 0.01f) {
			CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
			uint8 vol = modifier * 100.0f;
			m_sQueueSample.m_nVolume = ComputeVolume(vol, 30.0f, m_sQueueSample.m_fDistance);
			if (m_sQueueSample.m_nVolume > 0) {
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_bIs2D = FALSE;
				m_sQueueSample.m_nCounter = 95;
				m_sQueueSample.m_nPriority = 5;
				m_sQueueSample.m_nSampleIndex = 283;
				m_sQueueSample.m_nFrequency = (uint32)(modifier * 5500.0f) + 8000;
				m_sQueueSample.m_MaxDistance = 30.0f;
				m_sQueueSample.m_fSpeedMultiplier = 2.0f;
				m_sQueueSample.m_nLoopCount = 0;
				m_sQueueSample.m_nFramesToPlay = 3;
				m_sQueueSample.m_bStatic = FALSE;
				m_sQueueSample.m_bReflections = FALSE;
				AudioManager.AddSampleToRequestedQueue();
			}
		}
		return true;
	}
	return false;
}

bool
cAudioManager::ProcessNetVehicleHorn(cNetVehicleParams &params)
{
	uint8 pattern = 0;
	if (params.m_fDistance < 40.0f * 40.0f) {
		if (params.m_pVehicle->m_modelIndex == 244 || params.m_pVehicle->m_modelIndex == 227)
			return true;
		if (params.m_pVehicle->GetState()->m_nCarHornTimer > 0) {
			if (params.m_pVehicle->GetState()->m_nStatus != STATUS_PLAYER) {
				if (params.m_pVehicle->GetState()->m_nCarHornTimer > 44)
					params.m_pVehicle->GetState()->m_nCarHornTimer = 44;
				if (params.m_pVehicle->GetState()->m_nCarHornTimer == 44)
					pattern = (m_sQueueSample.m_nEntityIndex + m_FrameCounter) % 8;
				if (!HornPattern[pattern][44 - params.m_pVehicle->GetState()->m_nCarHornTimer])
					return true;
			}
			CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
			m_sQueueSample.m_nVolume = ComputeVolume(80, 40.0f, m_sQueueSample.m_fDistance);
			CBaseModelInfo *mi = CModelInfo::GetModelInfo(params.m_pVehicle->m_modelIndex);
			if (m_sQueueSample.m_nVolume > 0) {
				m_sQueueSample.m_nCounter = 4;
				m_sQueueSample.m_nSampleIndex = SampleData(mi)->m_nHornSample;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_bIs2D = FALSE;
				m_sQueueSample.m_nPriority = 2;
				m_sQueueSample.m_nFrequency = SampleData(mi)->m_nHornFrequency;
				m_sQueueSample.m_nLoopCount = 0;
				m_sQueueSample.m_fSpeedMultiplier = 5.0f;
				m_sQueueSample.m_MaxDistance = 40.0f;
				m_sQueueSample.m_bStatic = FALSE;
				m_sQueueSample.m_nFramesToPlay = 4;
				m_sQueueSample.m_bReflections = FALSE;
				AudioManager.AddSampleToRequestedQueue();
			}
		}
		return true;
	}
	return false;
}

bool
cAudioManager::ProcessNetVehicleSiren(cNetVehicleParams &params)
{
	if (params.m_fDistance < 110.0f * 110.0f) {
		if (params.m_pVehicle->GetState()->m_bSirenOrAlarm) {
			CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
			uint8 vol = 80;
			if (params.m_pVehicle->GetState()->IsDrowning())
				vol = 20;
			m_sQueueSample.m_nVolume = ComputeVolume(vol, 110.0f, m_sQueueSample.m_fDistance);
			CBaseModelInfo *mi = CModelInfo::GetModelInfo(params.m_pVehicle->m_modelIndex);
			if (m_sQueueSample.m_nVolume > 0) {
				m_sQueueSample.m_nCounter = 5;
				if (NetVehicleUsesSiren(params)) {
					if (params.m_pVehicle->GetStatus() == STATUS_ABANDONED)
						return true;
					if (params.m_pVehicle->GetState()->m_nCarHornTimer > 0 && params.m_nIndex != 194 - 170 &&
						params.m_nIndex != 244 - 170) {
						m_sQueueSample.m_nSampleIndex = 257;
						if (params.m_nIndex == 193 - 170)
							m_sQueueSample.m_nFrequency = 12668;
						else
							m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(257);
						m_sQueueSample.m_nCounter = 60;
					} else if (params.m_nIndex == 204 - 170) {
						m_sQueueSample.m_nSampleIndex = 229;
						m_sQueueSample.m_nFrequency = 11440;
					} else {
						m_sQueueSample.m_nSampleIndex = SampleData(mi)->m_nSirenOrAlarmSample;
						m_sQueueSample.m_nFrequency = SampleData(mi)->m_nSirenOrAlarmFrequency;
					}
				} else {
					m_sQueueSample.m_nSampleIndex = SampleData(mi)->m_nHornSample;
					m_sQueueSample.m_nFrequency = SampleData(mi)->m_nHornFrequency;
				}
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_nPriority = 1;
				m_sQueueSample.m_MaxDistance = 110.0f;
				m_sQueueSample.m_bIs2D = FALSE;
				m_sQueueSample.m_nLoopCount = 0;
				m_sQueueSample.m_fSpeedMultiplier = 0.0f;
				m_sQueueSample.m_bStatic = FALSE;
				m_sQueueSample.m_nFramesToPlay = 5;
				m_sQueueSample.m_bReflections = FALSE;
				AudioManager.AddSampleToRequestedQueue();
			}
		}
		return true;
	}
	return false;
}

bool
cAudioManager::NetVehicleUsesSiren(cNetVehicleParams &params)
{
	switch (params.m_pVehicle->m_modelIndex) {
	case 191:
	case 193:
	case 194:
	case 204:
	case 207:
	case 219:
	case 227:
	case 234:
	case 244:
	case -992:
	case -934:
	case -935: return true;
	default: return false;
	}
}
