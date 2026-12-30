// Commands of the scripts: Stats. See Script.cpp for the table
#include "commands.h"

// 1DF PLAYER_MADE_PROGRESS
int32
CRunningScript::CommandPlayerMadeProgress(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CStats::ProgressMade += ScriptParams[0];
	if (CStats::ProgressMade == CStats::TotalProgressInGame - 1.0f)
		CStats::ProgressMade += 1.0f;
	if (CStats::ProgressMade > CStats::TotalProgressInGame)
		CStats::ProgressMade = CStats::TotalProgressInGame;
	return 0;
}

// 1E0 SET_PROGRESS_TOTAL
int32
CRunningScript::CommandSetProgressTotal(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CStats::TotalProgressInGame = ScriptParams[0];
	return 0;
}

// 1E1 REGISTER_JUMP_DISTANCE
int32
CRunningScript::CommandRegisterJumpDistance(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CStats::MaximumJumpDistance = FMax(GET_FLOAT_PARAM(0), CStats::MaximumJumpDistance);
	return 0;
}

// 1E2 REGISTER_JUMP_HEIGHT
int32
CRunningScript::CommandRegisterJumpHeight(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CStats::MaximumJumpHeight = FMax(GET_FLOAT_PARAM(0), CStats::MaximumJumpHeight);
	return 0;
}

// 1E3 REGISTER_JUMP_FLIPS
int32
CRunningScript::CommandRegisterJumpFlips(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CStats::MaximumJumpFlips = Max(CStats::MaximumJumpFlips, ScriptParams[0]);
	return 0;
}

// 1E4 REGISTER_JUMP_SPINS
int32
CRunningScript::CommandRegisterJumpSpins(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CStats::MaximumJumpSpins = Max(CStats::MaximumJumpSpins, ScriptParams[0]);
	return 0;
}

// 1E5 REGISTER_JUMP_STUNT
int32
CRunningScript::CommandRegisterJumpStunt(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CStats::BestStuntJump = Max(CStats::BestStuntJump, ScriptParams[0]);
	return 0;
}

// 1E6 REGISTER_UNIQUE_JUMP_FOUND
int32
CRunningScript::CommandRegisterUniqueJumpFound(int32 command)
{
	++CStats::NumberOfUniqueJumpsFound;
	return 0;
}

// 1E7 SET_UNIQUE_JUMPS_TOTAL
int32
CRunningScript::CommandSetUniqueJumpsTotal(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CStats::TotalNumberOfUniqueJumps = ScriptParams[0];
	return 0;
}

// 1E8 REGISTER_PASSENGER_DROPPED_OFF_TAXI
int32
CRunningScript::CommandRegisterPassengerDroppedOffTaxi(int32 command)
{
	++CStats::PassengersDroppedOffWithTaxi;
	return 0;
}

// 1E9 REGISTER_MONEY_MADE_TAXI
int32
CRunningScript::CommandRegisterMoneyMadeTaxi(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CStats::MoneyMadeWithTaxi += ScriptParams[0];
	return 0;
}

// 1EA REGISTER_MISSION_GIVEN
int32
CRunningScript::CommandRegisterMissionGiven(int32 command)
{
	++CStats::MissionsGiven;
	return 0;
}

// 1EB REGISTER_MISSION_PASSED
int32
CRunningScript::CommandRegisterMissionPassed(int32 command)
{
	char *missionName = GetTextParam();
	TheText.Get(missionName);
	strncpy(CStats::LastMissionPassedName, missionName, KEY_LENGTH_IN_SCRIPT);
	++CStats::MissionsPassed;
	CStats::CheckPointReachedSuccessfully();
	CTheScripts::LastMissionPassedTime = CTimer::GetTimeInMilliseconds();
	CGameLogic::RemoveShortCutDropOffPointForMission();
	return 0;
}

// 27A REGISTER_LIFE_SAVED
int32
CRunningScript::CommandRegisterLifeSaved(int32 command)
{
	CStats::AnotherLifeSavedWithAmbulance();
	return 0;
}

// 27B REGISTER_CRIMINAL_CAUGHT
int32
CRunningScript::CommandRegisterCriminalCaught(int32 command)
{
	CStats::AnotherCriminalCaught();
	return 0;
}

// 27C REGISTER_AMBULANCE_LEVEL
int32
CRunningScript::CommandRegisterAmbulanceLevel(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CStats::RegisterLevelAmbulanceMission(ScriptParams[0]);
	return 0;
}

// 27D REGISTER_FIRE_EXTINGUISHED
int32
CRunningScript::CommandRegisterFireExtinguished(int32 command)
{
	CStats::AnotherFireExtinguished();
	return 0;
}

// 296 SET_TOTAL_NUMBER_OF_MISSIONS
int32
CRunningScript::CommandSetTotalNumberOfMissions(int32 command)
{
	CollectParameters(&m_nIp, 1);
	return 0;
}

// 315 GET_WHEELIE_STATS
int32
CRunningScript::CommandGetWheelieStats(int32 command)
{
	CPlayerInfo *pPlayerInfo;
	CollectParameters(&m_nIp, 1);
	pPlayerInfo = GetPlayerInfo(ScriptParams[0]);
	ScriptParams[0] = pPlayerInfo->m_nLastTimeCarSpentOnTwoWheels;
	SET_FLOAT_PARAM(1, pPlayerInfo->m_nLastDistanceCarTravelledOnTwoWheels);
	ScriptParams[2] = pPlayerInfo->m_nLastTimeSpentOnWheelie;
	SET_FLOAT_PARAM(3, pPlayerInfo->m_nLastDistanceTravelledOnWheelie);
	ScriptParams[4] = pPlayerInfo->m_nLastTimeSpentOnStoppie;
	SET_FLOAT_PARAM(5, pPlayerInfo->m_nLastDistanceTravelledOnStoppie);
	StoreParameters(&m_nIp, 6);
	pPlayerInfo->m_nLastTimeCarSpentOnTwoWheels = 0;
	pPlayerInfo->m_nLastDistanceCarTravelledOnTwoWheels = 0.0f;
	pPlayerInfo->m_nLastTimeSpentOnWheelie = 0;
	pPlayerInfo->m_nLastDistanceTravelledOnWheelie = 0.0f;
	pPlayerInfo->m_nLastTimeSpentOnStoppie = 0;
	pPlayerInfo->m_nLastDistanceTravelledOnStoppie = 0.0f;
	return 0;
}

// 32E ADD_MONEY_SPENT_ON_WEAPONS
int32
CRunningScript::CommandAddMoneySpentOnWeapons(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CStats::MoneySpentOnWeapons(ScriptParams[0]);
	return 0;
}

// 351 REGISTER_VIGILANTE_LEVEL
int32
CRunningScript::CommandRegisterVigilanteLevel(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CStats::RegisterLevelVigilanteMission(ScriptParams[0]);
	return 0;
}

// 358 GET_BUS_FARES_COLLECTED_BY_PLAYER
int32
CRunningScript::CommandGetBusFaresCollectedByPlayer(int32 command)
{
	CPlayerInfo *pPlayerInfo;
	CollectParameters(&m_nIp, 1);
	pPlayerInfo = GetPlayerInfo(ScriptParams[0]);
	ScriptParams[0] = pPlayerInfo->m_pPed->m_nLastBusFareCollected;
	pPlayerInfo->m_pPed->m_nLastBusFareCollected = 0;
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 362 GET_PROGRESS_PERCENTAGE
int32
CRunningScript::CommandGetProgressPercentage(int32 command)
{
	SET_FLOAT_PARAM(0, floorf(CStats::GetPercentageProgress()));
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 36A REGISTER_ODDJOB_MISSION_PASSED
int32
CRunningScript::CommandRegisterOddjobMissionPassed(int32 command)
{
	++CStats::MissionsPassed;
	CStats::CheckPointReachedSuccessfully();
	CTheScripts::LastMissionPassedTime = CTimer::GetTimeInMilliseconds();
	CGameLogic::RemoveShortCutDropOffPointForMission();
	return 0;
}

// 36E REGISTER_FIRE_LEVEL
int32
CRunningScript::CommandRegisterFireLevel(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CStats::RegisterLevelFireMission(ScriptParams[0]);
	return 0;
}

// 3AC SET_UNIQUE_JUMPS_FOUND
int32
CRunningScript::CommandSetUniqueJumpsFound(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CStats::NumberOfUniqueJumpsFound = ScriptParams[0];
	return 0;
}

// 3AD UNUSED_3AD
int32
CRunningScript::CommandUnused3ad(int32 command)
{
	CollectParameters(&m_nIp, 1);
	return 0;
}

// 3B0 INCREMENT_STAT_TMSOUT
// Sanny Builder library: REGISTER_OUTFIT_CHANGED
int32
CRunningScript::CommandIncrementStatTmsout(int32 command)
{
	CStats::NumberOfClothingChanges++;
	return 0;
}

// 3DF REGISTER_LONGEST_FACE_PLANT_DIST
// Sanny Builder library: REGISTER_FACE_PLANT_DISTANCE
int32
CRunningScript::CommandRegisterLongestFacePlantDist(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CStats::LongestFacePlantDist = MaxF(GET_FLOAT_PARAM(0), CStats::LongestFacePlantDist);
	return 0;
}

// 3E0 REGISTER_EXPORTED_CARS
// name: Sanny Builder library
int32
CRunningScript::CommandRegisterCarExported(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CStats::NumberOfExportedCars += ScriptParams[0];
	return 0;
}

// 3E1 SET_TOTAL_NUMBER_OF_CARS_FOR_EXPORT
// Sanny Builder library: SET_EXPORT_CARS_TOTAL
int32
CRunningScript::CommandSetTotalNumberOfCarsForExport(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CStats::TotalNumberOfCarsForExport = ScriptParams[0];
	return 0;
}

// 3F2 UNLOCK_COSTUME
// Sanny Builder library: UNLOCK_OUTFIT
int32
CRunningScript::CommandUnlockCostume(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CStats::AddUnlockedCostume(ScriptParams[0]);
	return 0;
}

// 44D ADD_RADAR_PATH_POINT
// Sanny Builder library: ADD_TOGGLEABLE_BLIP_FOR_COORD_COORDS
int32
CRunningScript::CommandAddRadarPathPoint(int32 command)
{
	CollectParameters(&m_nIp, 4);
	CVector pos(GET_FLOAT_PARAM(1), GET_FLOAT_PARAM(2), GET_FLOAT_PARAM(3));
	CRadar::Instance()->AddPathPoint(ScriptParams[0], (CVector2D *)&pos);
	return 0;
}

// 4D9 SET_BALLOONS_BURST
// name: Sanny Builder library
int32
CRunningScript::CommandSetNumberOfBalloonsBurst(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CStats::BalloonsBurst = ScriptParams[0];
	return 0;
}

// 4DA SET_TOTAL_NUMBER_OF_BALLOONS
// name: Sanny Builder library
int32
CRunningScript::CommandSetTotalBalloonsTo(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CStats::TotalNumberOfBalloons = ScriptParams[0];
	return 0;
}

// 4DB UNUSED_4DB
int32
CRunningScript::CommandUnused4db(int32 command)
{
	CollectParameters(&m_nIp, 1);
	return 0;
}

// 4E5 SET_PROPERTIES_OWNED
// name: Sanny Builder library
int32
CRunningScript::CommandSetNumberOfEmpireBusinessSitesOwned(int32 command)
{
	CollectParameters(&m_nIp, 2);
	CStats::PropertiesOwned[ScriptParams[0] - 1] = ScriptParams[1];
	return 0;
}

// 4EA INCREMENT_STAT_FEST_SH
// Sanny Builder library: REGISTER_SHOPLIFTER_APPRENDED
int32
CRunningScript::CommandIncrementStatFestSh(int32 command)
{
	CStats::TotalShopliftersApprehended++;
	return 0;
}

// 4F3 LOCK_COSTUME
// name: Sanny Builder library
int32
CRunningScript::CommandLockTheCostume(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CStats::RemoveUnlockedCostume(ScriptParams[0]);
	return 0;
}

// 4F4 REGISTER_STAT_BSDR
// Sanny Builder library: REGISTER_DRIVING_RANGE_STAT_BEST_SCORE_FURTHEST_DRIVE
int32
CRunningScript::CommandRegisterStatBsdr(int32 command)
{
	CollectParameters(&m_nIp, 2);
	CStats::BestScoreDrivingRange = Max(CStats::BestScoreDrivingRange, ScriptParams[0]);
	CStats::FurthestDriveOnRange = MaxF(GET_FLOAT_PARAM(1), CStats::FurthestDriveOnRange);
	return 0;
}

// 50A REGISTER_ATTACK_WON
// name: Sanny Builder library
int32
CRunningScript::CommandRegisterEmpireAttackSuccessful(int32 command)
{
	CStats::AttacksWon++;
	return 0;
}

// 50B REGISTER_ATTACK_LOST
// name: Sanny Builder library
int32
CRunningScript::CommandRegisterEmpireAttackUnsuccessful(int32 command)
{
	CStats::AttacksLost++;
	return 0;
}

// 50C REGISTER_DEFENCE_WON
// name: Sanny Builder library
int32
CRunningScript::CommandRegisterSiteWasDefendedSuccessfully(int32 command)
{
	CStats::TotalSuccessfulDefences++;
	return 0;
}

// 50D REGISTER_DEFENCE_LOST
// name: Sanny Builder library
int32
CRunningScript::CommandRegisterSiteWasNotDefendedSuccessfully(int32 command)
{
	CStats::DefencesLost++;
	return 0;
}

// 50E REGISTER_STAT_CRA
// Sanny Builder library: REGISTER_MOST_DAMAGE_CAUSED_ON_CRASH_MISSION
int32
CRunningScript::CommandRegisterStatCra(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CStats::MostDamageCausedOnCrash = Max(CStats::MostDamageCausedOnCrash, ScriptParams[0]);
	return 0;
}

// 50F REGISTER_STAT_BMX_MAL
// Sanny Builder library: REGISTER_FASTEST_TIME_ON_MASHING_UP_THE_MALL
int32
CRunningScript::CommandRegisterStatBmxMal(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CStats::FastestTimeForMashinUpTheMall = Min(CStats::FastestTimeForMashinUpTheMall, ScriptParams[0]);
	return 0;
}

// 510 REGISTER_STAT_HOVA
// Sanny Builder library: REGISTER_FASTEST_TIME_ON_HARBOR_HOVER_RACE
int32
CRunningScript::CommandRegisterStatHova(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CStats::FastestTimesHarborHovercraftRace = Min(CStats::FastestTimesHarborHovercraftRace, ScriptParams[0]);
	return 0;
}

// 511 REGISTER_STAT_HOVB
// Sanny Builder library: REGISTER_FASTEST_TIME_ON_HAITI_HOVER_RACE
int32
CRunningScript::CommandRegisterStatHovb(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CStats::FastestTimesHaitiHovercraftRace = Min(CStats::FastestTimesHaitiHovercraftRace, ScriptParams[0]);
	return 0;
}

// 512 REGISTER_STAT_SLGS
// Sanny Builder library: REGISTER_CRIMEWAVE_VALUE_OF_GOODS_SAVED
int32
CRunningScript::CommandRegisterStatSlgs(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CStats::HighestValueSavedCrimewave = Max(CStats::HighestValueSavedCrimewave, ScriptParams[0]);
	return 0;
}

// 513 REGISTER_STAT_SLHL
// Sanny Builder library: REGISTER_CRIMEWAVE_LEVEL
int32
CRunningScript::CommandRegisterStatSlhl(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CStats::HighestLevelCrimewave = Max(CStats::HighestLevelCrimewave, ScriptParams[0]);
	return 0;
}

// 514 REGISTER_STAT_ARHL
// Sanny Builder library: REGISTER_AIR_AMBULANCE_LEVEL
int32
CRunningScript::CommandRegisterStatArhl(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CStats::HighestLevelAirRescue = Max(CStats::HighestLevelAirRescue, ScriptParams[0]);
	return 0;
}

// 515 REGISTER_STAT_HTHL
// Sanny Builder library: REGISTER_VICE_SIGHTS_LEVEL
int32
CRunningScript::CommandRegisterStatHthl(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CStats::HighestLevelHeliSightSeeing = Max(CStats::HighestLevelHeliSightSeeing, ScriptParams[0]);
	return 0;
}

// 516 REGISTER_STAT_HTSW
// Sanny Builder library: REGISTER_VICE_SIGHTS_NUMBER_OF_SIGHTS_VIEWED
int32
CRunningScript::CommandRegisterStatHtsw(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CStats::NumberOfSightsViewedInViceSights = Max(CStats::NumberOfSightsViewedInViceSights, ScriptParams[0]);
	return 0;
}

// 517 REGISTER_STAT_FHHL
// Sanny Builder library: REGISTER_FIRE_COPTER_LEVEL
int32
CRunningScript::CommandRegisterStatFhhl(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CStats::HighestLevelFireCopter = Max(CStats::HighestLevelFireCopter, ScriptParams[0]);
	return 0;
}

// 518 REGISTER_STAT_BPHL
// Sanny Builder library: REGISTER_BEACH_PATROL_LEVEL
int32
CRunningScript::CommandRegisterStatBphl(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CStats::HighestLevelBeachPatrol = Max(CStats::HighestLevelBeachPatrol, ScriptParams[0]);
	return 0;
}

// 519 REGISTER_STAT_ARFT
// Sanny Builder library: REGISTER_CRIMS_ON_WINGS_TIME
int32
CRunningScript::CommandRegisterStatArft(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CStats::FastestCrimsOnWings = Min(CStats::FastestCrimsOnWings, ScriptParams[0]);
	return 0;
}

// 51A REGISTER_STAT_PCJ1
// Sanny Builder library: REGISTER_PCJPLAY_TOWN_TIME
int32
CRunningScript::CommandRegisterStatPcj1(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CStats::FastestPlaygroundOnTheTown = Min(CStats::FastestPlaygroundOnTheTown, ScriptParams[0]);
	return 0;
}

// 51B REGISTER_STAT_PCJ2
// Sanny Builder library: REGISTER_PCJPLAY_POINT_TIME
int32
CRunningScript::CommandRegisterStatPcj2(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CStats::FastestPlaygroundOnThePoint = Min(CStats::FastestPlaygroundOnThePoint, ScriptParams[0]);
	return 0;
}

// 51C REGISTER_FASTEST_JET_SKI_TIME
// Sanny Builder library: REGISTER_WATERSPORTS_TIME_COURSE_TIME
int32
CRunningScript::CommandRegisterFastestJetSkiTime(int32 command)
{
	CollectParameters(&m_nIp, 2);
	CStats::RegisterFastestJetSkiTime(ScriptParams[0], ScriptParams[1]);
	return 0;
}

// 51D REGISTER_FASTEST_JET_SKI_LAP_TIME
// Sanny Builder library: REGISTER_WATERSPORTS_BEST_LAP_COURSE_TIME
int32
CRunningScript::CommandRegisterFastestJetSkiLapTime(int32 command)
{
	CollectParameters(&m_nIp, 2);
	CStats::RegisterFastestJetSkiLapTime(ScriptParams[0], ScriptParams[1]);
	return 0;
}

// 51E REGISTER_FASTEST_SANCHEZ_TIME
// Sanny Builder library: REGISTER_DTRIAL_TIME_COURSE_TIME
int32
CRunningScript::CommandRegisterFastestSanchezTime(int32 command)
{
	CollectParameters(&m_nIp, 2);
	CStats::RegisterFastestSanchezTime(ScriptParams[0], ScriptParams[1]);
	return 0;
}

// 51F REGISTER_FASTEST_SANCHEZ_LAP_TIME
// Sanny Builder library: REGISTER_DTRIAL_BEST_LAP_COURSE_TIME
int32
CRunningScript::CommandRegisterFastestSanchezLapTime(int32 command)
{
	CollectParameters(&m_nIp, 2);
	CStats::RegisterFastestSanchezLapTime(ScriptParams[0], ScriptParams[1]);
	return 0;
}

// 520 REGISTER_FASTEST_RACE_TIME
// Sanny Builder library: REGISTER_TURISMO_TIME_COURSE_TIME
int32
CRunningScript::CommandRegisterFastestRaceTime(int32 command)
{
	CollectParameters(&m_nIp, 2);
	CStats::RegisterFastestRaceTime(ScriptParams[0], ScriptParams[1]);
	return 0;
}

// 521 REGISTER_FASTEST_RACE_LAP_TIME
// Sanny Builder library: REGISTER_TURISMO_BEST_LAP_COURSE_TIME
int32
CRunningScript::CommandRegisterFastestRaceLapTime(int32 command)
{
	CollectParameters(&m_nIp, 2);
	CStats::RegisterFastestRaceLapTime(ScriptParams[0], ScriptParams[1]);
	return 0;
}

// 522 REGISTER_BEST_RACE_POSITION
// Sanny Builder library: REGISTER_TURISMO_BEST_POSITION_COURSE_TIME
int32
CRunningScript::CommandRegisterBestRacePosition(int32 command)
{
	CollectParameters(&m_nIp, 2);
	CStats::RegisterBestRacePosition(ScriptParams[0], ScriptParams[1]);
	return 0;
}

// 52B REGISTER_STAT_M_FT
// Sanny Builder library: REGISTER_MVRACE_TIME
int32
CRunningScript::CommandRegisterStatMFt(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CStats::FastestLandSeaAndAirAce = Min(CStats::FastestLandSeaAndAirAce, ScriptParams[0]);
	return 0;
}

// 52C REGISTER_STAT_H_FT
// Sanny Builder library: REGISTER_SKYWOLF_TIME
int32
CRunningScript::CommandRegisterStatHFt(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CStats::FastestSkywolf = Min(CStats::FastestSkywolf, ScriptParams[0]);
	return 0;
}

// 535 REGISTER_SANCHEZ_MAX_AIR
// Sanny Builder library: REGISTER_DTRIAL_FURTHEST_HOOP
int32
CRunningScript::CommandRegisterSanchezMaxAir(int32 command)
{
	CollectParameters(&m_nIp, 1);
	// one decimal
	CStats::SanchezMaximumAir = MaxF((int32)(GET_FLOAT_PARAM(0) * 10.0f) * 0.1f, CStats::SanchezMaximumAir);
	return 0;
}

// 536 REGISTER_BMX_MAX_AIR
// Sanny Builder library: REGISTER_BTRIAL_FURTHEST_HOOP
int32
CRunningScript::CommandRegisterBmxMaxAir(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CStats::BmxMaximumAir = MaxF((int32)(GET_FLOAT_PARAM(0) * 10.0f) * 0.1f, CStats::BmxMaximumAir); // one decimal
	return 0;
}

// 537 REGISTER_FASTEST_BMX_TIME
// Sanny Builder library: REGISTER_BTRIAL_TIME_COURSE_TIME
int32
CRunningScript::CommandRegisterFastestBmxTime(int32 command)
{
	CollectParameters(&m_nIp, 2);
	CStats::RegisterFastestBmxTime(ScriptParams[0], ScriptParams[1]);
	return 0;
}

// 538 REGISTER_FASTEST_BMX_LAP_TIME
// Sanny Builder library: REGISTER_BTRIAL_BEST_LAP_COURSE_TIME
int32
CRunningScript::CommandRegisterFastestBmxLapTime(int32 command)
{
	CollectParameters(&m_nIp, 2);
	CStats::RegisterFastestBmxLapTime(ScriptParams[0], ScriptParams[1]);
	return 0;
}

// 539 REGISTER_QUAD_MAX_AIR
// Sanny Builder library: REGISTER_QTTRIAL_FURTHEST_HOOP
int32
CRunningScript::CommandRegisterQuadMaxAir(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CStats::QuadMaximumAir = MaxF((int32)(GET_FLOAT_PARAM(0) * 10.0f) * 0.1f, CStats::QuadMaximumAir); // one decimal
	return 0;
}

// 53A REGISTER_FASTEST_QUAD_TIME
// Sanny Builder library: REGISTER_QTTRIAL_TIME_COURSE_TIME
int32
CRunningScript::CommandRegisterFastestQuadTime(int32 command)
{
	CollectParameters(&m_nIp, 2);
	CStats::RegisterFastestQuadTime(ScriptParams[0], ScriptParams[1]);
	return 0;
}

// 53B REGISTER_FASTEST_QUAD_LAP_TIME
// Sanny Builder library: REGISTER_QTTRIAL_BEST_LAP_COURSE_TIME
int32
CRunningScript::CommandRegisterFastestQuadLapTime(int32 command)
{
	CollectParameters(&m_nIp, 2);
	CStats::RegisterFastestQuadLapTime(ScriptParams[0], ScriptParams[1]);
	return 0;
}

// 53C REGISTER_STAT_BSST
// Sanny Builder library: REGISTER_SHRANGE_TIME
int32
CRunningScript::CommandRegisterStatBsst(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CStats::BestTimeShootingRange = Min(CStats::BestTimeShootingRange, ScriptParams[0]);
	return 0;
}

// 53D REGISTER_STAT_BSSA
// Sanny Builder library: REGISTER_SHRANGE_ACCURACY
int32
CRunningScript::CommandRegisterStatBssa(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CStats::BestAccuracyShootingRange = Max(CStats::BestAccuracyShootingRange, ScriptParams[0]);
	return 0;
}

// 53E REGISTER_STAT_BSSR
// Sanny Builder library: REGISTER_SHRANGE_SCORE
int32
CRunningScript::CommandRegisterStatBssr(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CStats::BestScoreShootingRange = Max(CStats::BestScoreShootingRange, ScriptParams[0]);
	return 0;
}

// 546 REGISTER_BUSINESS_JOB_COMPLETED
// name: Sanny Builder library
int32
CRunningScript::CommandRegisterEmpireJobCompleted(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CStats::BusinessJobsCompleted[ScriptParams[0] - 1]++;
	return 0;
}

// 54C SET_LEVEL_PASSED
// name: Sanny Builder library
int32
CRunningScript::CommandSetGameProgress(int32 command)
{
	CollectParameters(&m_nIp, 2);
	switch (ScriptParams[0]) {
	case 0:
		if (ScriptParams[1])
			CStats::IndustrialPassed = 1;
		else
			CStats::IndustrialPassed = 0;
		break;
	case 1:
		if (ScriptParams[1])
			CStats::CommercialPassed = 1;
		else
			CStats::CommercialPassed = 0;
		break;
	case 2:
		if (ScriptParams[1])
			CStats::SuburbanPassed = 1;
		else
			CStats::SuburbanPassed = 0;
		break;
	case 3:
		if (ScriptParams[1])
			CStats::ProgressMade = CStats::TotalProgressInGame;
		break;
	}
	return 0;
}

// 550 ADD_TO_STAT_E_CD
// Sanny Builder library: ADD_MONEY_SPENT_ON_EMPIRE_DEVELOPMENT
int32
CRunningScript::CommandAddToStatECd(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CStats::EmpireDevelopmentCosts += ScriptParams[0];
	return 0;
}

// 551 ADD_TO_STAT_E_CR
// Sanny Builder library: ADD_MONEY_SPENT_ON_EMPIRE_REPAIR
int32
CRunningScript::CommandAddToStatECr(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CStats::EmpireRepairCosts += ScriptParams[0];
	return 0;
}

// 552 REGISTER_STAT_E_BP
// Sanny Builder library: SET_LARGEST_EARNING_FROM_EMPIRE_BUILDING
int32
CRunningScript::CommandRegisterStatEBp(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CStats::BiggestPayday = Max(CStats::BiggestPayday, (uint32)ScriptParams[0]);
	return 0;
}

// 553 ADD_TO_STAT_E_TE
// Sanny Builder library: ADD_MONEY_EARNT_FROM_EMPIRE_BUILDING
int32
CRunningScript::CommandAddToStatETe(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CStats::TotalEmpireEarnings += ScriptParams[0];
	return 0;
}

// 554 SET_EMPIRE_PROPERTY_NUMBERS
// Sanny Builder library: SET_AMOUNTS_EMPIRE_SITES_OWNED_VANCE_CHOLO_SHARKS_BIKERS
int32
CRunningScript::CommandSetEmpirePropertyNumbers(int32 command)
{
	CollectParameters(&m_nIp, 4);
	CStats::EmpireSitesOwnedByVance = ScriptParams[0];
	CStats::EmpireSitesOwnedByCholos = ScriptParams[1];
	CStats::EmpireSitesOwnedBySharks = ScriptParams[2];
	CStats::EmpireSitesOwnedByBikers = ScriptParams[3];
	return 0;
}

// 55B REGISTER_STAT_CRA2
// Sanny Builder library: REGISTER_RUSH_DAMAGE_VALUE
int32
CRunningScript::CommandRegisterStatCra2(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CStats::MostDamageCausedOnRush = Max(CStats::MostDamageCausedOnRush, ScriptParams[0]);
	return 0;
}

// 55C REGISTER_STAT_ARF2
// Sanny Builder library: REGISTER_AIRRACE2_TIME
int32
CRunningScript::CommandRegisterStatArf2(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CStats::FastestCrimsOnWaterWings = Min(CStats::FastestCrimsOnWaterWings, ScriptParams[0]);
	return 0;
}

// 55D REGISTER_STAT_PCJ3
// Sanny Builder library: REGISTER_DOCK_PCJPLAY_TIME
int32
CRunningScript::CommandRegisterStatPcj3(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CStats::FastestPlaygroundOnTheDock = Min(CStats::FastestPlaygroundOnTheDock, ScriptParams[0]);
	return 0;
}

// 55E REGISTER_STAT_PCJ4
// Sanny Builder library: REGISTER_PARK_PCJPLAY_TIME
int32
CRunningScript::CommandRegisterStatPcj4(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CStats::FastestPlaygroundOnThePark = Min(CStats::FastestPlaygroundOnThePark, ScriptParams[0]);
	return 0;
}

// 55F REGISTER_STAT_MF2
// Sanny Builder library: REGISTER_MVRACE2_TIME
int32
CRunningScript::CommandRegisterStatMF2(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CStats::FastestHymanMemorialODT = Min(CStats::FastestHymanMemorialODT, ScriptParams[0]);
	return 0;
}

// 560 REGISTER_FASTEST_GOLF_LAP_TIME
// Sanny Builder library: REGISTER_GTRIAL_BEST_LAP
int32
CRunningScript::CommandRegisterFastestGolfLapTime(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CStats::RegisterFastestGolfLapTime(ScriptParams[0]);
	return 0;
}

// 561 REGISTER_GOLF_MAX_AIR
// Sanny Builder library: REGISTER_GTRIAL_FURTHEST_HOOP
int32
CRunningScript::CommandRegisterGolfMaxAir(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CStats::GolfMaximumAir = MaxF((int32)(GET_FLOAT_PARAM(0) * 10.0f) * 0.1f, CStats::GolfMaximumAir); // one decimal
	return 0;
}

// 562 REGISTER_FASTEST_GOLF_TIME
// Sanny Builder library: REGISTER_GTRIAL_TIME
int32
CRunningScript::CommandRegisterFastestGolfTime(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CStats::RegisterFastestGolfTime(ScriptParams[0]);
	return 0;
}
