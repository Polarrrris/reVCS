#include "stats.h"
#include "text.h"
#include "stlstring.h"
#include "statlines.h"
#include "preferences.h"
#include "empire.h"

// Each line of the statistics page. When the requested line is reached it is built and the function returns 0
#define STAT_LINE(name, type, ctype, value, indent) \
	if (counter == line) { \
		ctype stat = value; \
		BuildStatLine(name, &stat, type, nil, 0, indent); \
		return 0; \
	} \
	counter++
#define STAT_LINE_OF(name, ctype, value, total) \
	if (counter == line) { \
		ctype stat = value; \
		ctype stat2 = total; \
		BuildStatLine(name, &stat, STAT_INT, &stat2, 0, 0); \
		return 0; \
	} \
	counter++
#define STAT_LINE_TIME(name, value, value2, indent) \
	if (counter == line) { \
		int32 stat = value; \
		int32 stat2 = value2; \
		BuildStatLine(name, &stat, STAT_INT, &stat2, 1, indent); \
		return 0; \
	} \
	counter++
#define STAT_LINE_TEXT(name, indent) \
	if (counter == line) { \
		BuildStatLine(name, nil, STAT_INT, nil, 0, indent); \
		return 0; \
	} \
	counter++
#define STAT_LINE_RIGHT(name) \
	if (counter == line) { \
		gUString[0] = 0; \
		UnicodeStrcpy(gUString2, TheText.Get(name)); \
		return 0; \
	} \
	counter++
#define METERS_TO_MILES 0.00059880241f
extern bool4 gbEmpiresEnabled; // 488060, name ours

#define INT_MAX 0x7FFFFFFF
#define CopyToBuf(buf, data) (memcpy(buf, &data, sizeof(data)), buf += sizeof(data))
#define CopyFromBuf(buf, data) (memcpy(&data, buf, sizeof(data)), buf += sizeof(data))
#include "dmaudio.h"
#include "game.h"
#include "pad.h"
#include "world.h"

int32 CStats::PeopleKilledByOthers;
int32 CStats::PeopleKilledByPlayer;
int32 CStats::CarsExploded;
int32 CStats::BoatsExploded;
int32 CStats::RoundsFiredByPlayer;
int32 CStats::PedsKilledOfThisType[NUM_PEDTYPES];
int32 CStats::HelisDestroyed;
float CStats::ProgressMade;
int32 CStats::KgsOfExplosivesUsed;
int32 CStats::BulletsThatHit;
int32 CStats::TyresPopped;
int32 CStats::HeadsPopped;
int32 CStats::WantedStarsAttained;
int32 CStats::WantedStarsEvaded;
int32 CStats::TimesArrested;
int32 CStats::TimesDied;
int32 CStats::DaysPassed;
int32 CStats::SafeHouseVisits;
int32 CStats::Sprayings;
float CStats::MaximumJumpDistance;
float CStats::MaximumJumpHeight;
int32 CStats::MaximumJumpFlips;
int32 CStats::MaximumJumpSpins;
int32 CStats::BestStuntJump;
int32 CStats::NumberOfUniqueJumpsFound;
int32 CStats::TotalNumberOfUniqueJumps;
int32 CStats::MissionsGiven;
int32 CStats::MissionsPassed;
int32 CStats::PassengersDroppedOffWithTaxi;
int32 CStats::MoneyMadeWithTaxi;
float CStats::DistanceTravelledOnFoot;
float CStats::DistanceTravelledSwimming;
float CStats::DistanceTravelledByCar;
float CStats::DistanceTravelledByBike;
float CStats::DistanceTravelledByBoat;
float CStats::DistanceTravelledByPlane;
int32 CStats::LivesSavedWithAmbulance;
int32 CStats::HighestLevelVigilanteMission;
int32 CStats::CriminalsCaught;
int32 CStats::HighestLevelAmbulanceMission;
int32 CStats::HighestLevelFireMission;
int32 CStats::FiresExtinguished;
int32 CStats::PhotosTaken;
int32 CStats::NumberKillFrenziesPassed;
int32 CStats::TotalNumberKillFrenzies;
int32 CStats::NecksSnapped;
int32 CStats::TimesDrowned;
int32 CStats::SeagullsKilled;
float CStats::WeaponBudget;
int32 CStats::LongestWheelie;
int32 CStats::LongestStoppie;
int32 CStats::Longest2Wheel;
float CStats::LongestWheelieDist;
float CStats::LongestStoppieDist;
float CStats::Longest2WheelDist;
float CStats::LongestFacePlantDist;
float CStats::AutoPaintingBudget;
int32 CStats::PropertyDestroyed;
float CStats::HighestChaseValue;
int32 CStats::CheatedCount;
int32 CStats::HighestScores[TOTAL_HIGHEST_SCORES];
int32 CStats::BestStreetRacePositions[TOTAL_RACES];
int32 CStats::FastestStreetRaceLapTimes[TOTAL_RACES];
int32 CStats::FastestStreetRaceTimes[TOTAL_RACES];
int32 CStats::FastestSanchezLapTimes[TOTAL_SANCHEZ_TRACKS];
int32 CStats::FastestSanchezTimes[TOTAL_SANCHEZ_TRACKS];
int32 CStats::FastestBmxLapTimes[TOTAL_BMX_TRACKS];
int32 CStats::FastestBmxTimes[TOTAL_BMX_TRACKS];
int32 CStats::FastestQuadLapTimes[TOTAL_QUAD_TRACKS];
int32 CStats::FastestQuadTimes[TOTAL_QUAD_TRACKS];
int32 CStats::FastestWaterSportsLapTimes[TOTAL_JETSKI_TRACKS];
int32 CStats::FastestWaterSportsTimes[TOTAL_JETSKI_TRACKS];
uint8 CStats::PropertiesOwned[TOTAL_BUSINESS_TYPES];
int32 CStats::BusinessJobsCompleted[TOTAL_BUSINESS_TYPES];
int32 CStats::FastestGolfLapTime;
int32 CStats::FastestGolfTime;
uint32 CStats::AttacksWon;
uint32 CStats::AttacksLost;
uint32 CStats::TotalSuccessfulDefences;
uint32 CStats::DefencesLost;
uint32 CStats::EmpireDevelopmentCosts;
uint32 CStats::EmpireRepairCosts;
uint32 CStats::BiggestPayday;
uint32 CStats::TotalEmpireEarnings;
uint8 CStats::EmpireSitesOwnedByVance;
uint8 CStats::EmpireSitesOwnedByCholos;
uint8 CStats::EmpireSitesOwnedBySharks;
uint8 CStats::EmpireSitesOwnedByBikers;
int32 CStats::KillsSinceLastCheckpoint;
int32 CStats::TotalLegitimateKills;
char CStats::LastMissionPassedName[8];
int32 CStats::IndustrialPassed;
int32 CStats::CommercialPassed;
int32 CStats::SuburbanPassed;
int32 CStats::NoMoreHurricanes;
int32 CStats::ShowChaseStatOnScreen;
uint16 CStats::UnlockedCostumes;
uint16 CStats::BalloonsBurst;
uint16 CStats::TotalNumberOfBalloons;
int32 CStats::NumberOfExportedCars;
int32 CStats::TotalNumberOfCarsForExport;
float CStats::SanchezMaximumAir;
float CStats::BmxMaximumAir;
float CStats::QuadMaximumAir;
float CStats::GolfMaximumAir;
int32 CStats::NumberOfClothingChanges;
int32 CStats::TotalShopliftersApprehended;
int32 CStats::HighestValueSavedCrimewave;
int32 CStats::HighestLevelCrimewave;
int32 CStats::MostDamageCausedOnCrash;
int32 CStats::MostDamageCausedOnRush;
int32 CStats::FastestTimeForMashinUpTheMall;
int32 CStats::FastestTimesHarborHovercraftRace;
int32 CStats::FastestTimesHaitiHovercraftRace;
int32 CStats::HighestLevelAirRescue;
int32 CStats::HighestLevelHeliSightSeeing;
int32 CStats::NumberOfSightsViewedInViceSights;
int32 CStats::HighestLevelFireCopter;
int32 CStats::HighestLevelBeachPatrol;
int32 CStats::FastestCrimsOnWings;
int32 CStats::FastestCrimsOnWaterWings;
int32 CStats::FastestPlaygroundOnTheTown;
int32 CStats::FastestPlaygroundOnThePoint;
int32 CStats::FastestPlaygroundOnTheDock;
int32 CStats::FastestPlaygroundOnThePark;
int32 CStats::FastestLandSeaAndAirAce;
int32 CStats::FastestHymanMemorialODT;
int32 CStats::FastestSkywolf;
int32 CStats::BestScoreDrivingRange;
float CStats::FurthestDriveOnRange;
int32 CStats::BestTimeShootingRange;
int32 CStats::BestScoreShootingRange;
int32 CStats::BestAccuracyShootingRange;
float CStats::FavoriteRadioStationList[NUM_RADIOS];
float CStats::TotalProgressInGame;

void
CStats::Init()
{
	int i;

	PeopleKilledByOthers = 0;
	PeopleKilledByPlayer = 0;
	CarsExploded = 0;
	BoatsExploded = 0;
	RoundsFiredByPlayer = 0;
	for (i = 0; i < NUM_PEDTYPES; i++)
		PedsKilledOfThisType[i] = 0;
	HelisDestroyed = 0;
	ProgressMade = 0.0f;
	KgsOfExplosivesUsed = 0;
	BulletsThatHit = 0;
	TyresPopped = 0;
	HeadsPopped = 0;
	WantedStarsAttained = 0;
	WantedStarsEvaded = 0;
	TimesArrested = 0;
	TimesDied = 0;
	DaysPassed = 0;
	SafeHouseVisits = 0;
	Sprayings = 0;
	MaximumJumpDistance = 0.0f;
	MaximumJumpHeight = 0.0f;
	MaximumJumpFlips = 0;
	MaximumJumpSpins = 0;
	BestStuntJump = 0;
	NumberOfUniqueJumpsFound = 0;
	TotalNumberOfUniqueJumps = 0;
	MissionsGiven = 0;
	MissionsPassed = 0;
	PassengersDroppedOffWithTaxi = 0;
	MoneyMadeWithTaxi = 0;
	DistanceTravelledOnFoot = 0.0f;
	DistanceTravelledSwimming = 0.0f;
	DistanceTravelledByCar = 0.0f;
	DistanceTravelledByBike = 0.0f;
	DistanceTravelledByBoat = 0.0f;
	DistanceTravelledByPlane = 0.0f;
	LivesSavedWithAmbulance = 0;
	HighestLevelVigilanteMission = 0;
	CriminalsCaught = 0;
	HighestLevelAmbulanceMission = 0;
	HighestLevelFireMission = 0;
	FiresExtinguished = 0;
	PhotosTaken = 0;
	NumberKillFrenziesPassed = 0;
	TotalNumberKillFrenzies = 0;
	NecksSnapped = 0;
	TimesDrowned = 0;
	SeagullsKilled = 0;
	WeaponBudget = 0.0f;
	LongestWheelie = 0;
	LongestStoppie = 0;
	Longest2Wheel = 0;
	LongestWheelieDist = 0.0f;
	LongestStoppieDist = 0.0f;
	Longest2WheelDist = 0.0f;
	LongestFacePlantDist = 0.0f;
	AutoPaintingBudget = 0.0f;
	PropertyDestroyed = 0;
	HighestChaseValue = 0.0f;
	CheatedCount = 0;
	for (i = 0; i < TOTAL_HIGHEST_SCORES; i++)
		HighestScores[i] = 0;
	for (i = 0; i < TOTAL_RACES; i++)
		BestStreetRacePositions[i] = INT_MAX;
	for (i = 0; i < TOTAL_RACES; i++)
		FastestStreetRaceLapTimes[i] = 0;
	for (i = 0; i < TOTAL_RACES; i++)
		FastestStreetRaceTimes[i] = 0;
	for (i = 0; i < TOTAL_SANCHEZ_TRACKS; i++)
		FastestSanchezLapTimes[i] = 0;
	for (i = 0; i < TOTAL_SANCHEZ_TRACKS; i++)
		FastestSanchezTimes[i] = 0;
	for (i = 0; i < TOTAL_BMX_TRACKS; i++)
		FastestBmxLapTimes[i] = 0;
	for (i = 0; i < TOTAL_BMX_TRACKS; i++)
		FastestBmxTimes[i] = 0;
	for (i = 0; i < TOTAL_QUAD_TRACKS; i++)
		FastestQuadLapTimes[i] = 0;
	for (i = 0; i < TOTAL_QUAD_TRACKS; i++)
		FastestQuadTimes[i] = 0;
	for (i = 0; i < TOTAL_JETSKI_TRACKS; i++)
		FastestWaterSportsLapTimes[i] = 0;
	for (i = 0; i < TOTAL_JETSKI_TRACKS; i++)
		FastestWaterSportsTimes[i] = 0;
	for (i = 0; i < TOTAL_BUSINESS_TYPES; i++)
		PropertiesOwned[i] = 0;
	for (i = 0; i < TOTAL_BUSINESS_TYPES; i++)
		BusinessJobsCompleted[i] = 0;
	FastestGolfLapTime = 0;
	FastestGolfTime = 0;
	AttacksWon = 0;
	AttacksLost = 0;
	TotalSuccessfulDefences = 0;
	DefencesLost = 0;
	EmpireDevelopmentCosts = 0;
	EmpireRepairCosts = 0;
	BiggestPayday = 0;
	TotalEmpireEarnings = 0;
	EmpireSitesOwnedByVance = 0;
	EmpireSitesOwnedByCholos = 0;
	EmpireSitesOwnedBySharks = 0;
	EmpireSitesOwnedByBikers = 0;
	KillsSinceLastCheckpoint = 0;
	TotalLegitimateKills = 0;
	for (i = 0; i < 8; i++)
		LastMissionPassedName[i] = 0;
	IndustrialPassed = 0;
	CommercialPassed = 0;
	SuburbanPassed = 0;
	NoMoreHurricanes = 0;
	ShowChaseStatOnScreen = 0;
	PopulateFavoriteRadioStationList();
	UnlockedCostumes = 0;
	BalloonsBurst = 0;
	TotalNumberOfBalloons = 0;
	NumberOfExportedCars = 0;
	TotalNumberOfCarsForExport = 0;
	SanchezMaximumAir = 0.0f;
	BmxMaximumAir = 0.0f;
	QuadMaximumAir = 0.0f;
	GolfMaximumAir = 0.0f;
	NumberOfClothingChanges = 0;
	TotalShopliftersApprehended = 0;
	HighestValueSavedCrimewave = 0;
	HighestLevelCrimewave = 0;
	MostDamageCausedOnCrash = 0;
	MostDamageCausedOnRush = 0;
	FastestTimeForMashinUpTheMall = INT_MAX;
	FastestTimesHarborHovercraftRace = INT_MAX;
	FastestTimesHaitiHovercraftRace = INT_MAX;
	HighestLevelAirRescue = 0;
	HighestLevelHeliSightSeeing = 0;
	NumberOfSightsViewedInViceSights = 0;
	HighestLevelFireCopter = 0;
	HighestLevelBeachPatrol = 0;
	FastestCrimsOnWings = INT_MAX;
	FastestCrimsOnWaterWings = INT_MAX;
	FastestPlaygroundOnTheTown = INT_MAX;
	FastestPlaygroundOnThePoint = INT_MAX;
	FastestPlaygroundOnTheDock = INT_MAX;
	FastestPlaygroundOnThePark = INT_MAX;
	FastestLandSeaAndAirAce = INT_MAX;
	FastestHymanMemorialODT = INT_MAX;
	FastestSkywolf = INT_MAX;
	BestScoreDrivingRange = 0;
	FurthestDriveOnRange = 0.0f;
	BestTimeShootingRange = INT_MAX;
	BestScoreShootingRange = 0;
	BestAccuracyShootingRange = 0;
}

void
CStats::RegisterHighestScore(int32 index, int32 score)
{
	HighestScores[index] = Max(HighestScores[index], score);
}

void
CStats::RegisterBestRacePosition(int32 index, int32 position)
{
	BestStreetRacePositions[index] = Min(BestStreetRacePositions[index], position);
}

void
CStats::RegisterFastestRaceLapTime(int32 index, int32 time)
{
	if (FastestStreetRaceLapTimes[index] == 0)
		FastestStreetRaceLapTimes[index] = time;
	else
		FastestStreetRaceLapTimes[index] = Min(FastestStreetRaceLapTimes[index], time);
}

void
CStats::RegisterFastestRaceTime(int32 index, int32 time)
{
	if (FastestStreetRaceTimes[index] == 0)
		FastestStreetRaceTimes[index] = time;
	else
		FastestStreetRaceTimes[index] = Min(FastestStreetRaceTimes[index], time);
}

void
CStats::RegisterFastestSanchezLapTime(int32 index, int32 time)
{
	if (FastestSanchezLapTimes[index] == 0)
		FastestSanchezLapTimes[index] = time;
	else
		FastestSanchezLapTimes[index] = Min(FastestSanchezLapTimes[index], time);
}

void
CStats::RegisterFastestSanchezTime(int32 index, int32 time)
{
	if (FastestSanchezTimes[index] == 0)
		FastestSanchezTimes[index] = time;
	else
		FastestSanchezTimes[index] = Min(FastestSanchezTimes[index], time);
}

void
CStats::RegisterFastestBmxLapTime(int32 index, int32 time)
{
	if (FastestBmxLapTimes[index] == 0)
		FastestBmxLapTimes[index] = time;
	else
		FastestBmxLapTimes[index] = Min(FastestBmxLapTimes[index], time);
}

void
CStats::RegisterFastestBmxTime(int32 index, int32 time)
{
	if (FastestBmxTimes[index] == 0)
		FastestBmxTimes[index] = time;
	else
		FastestBmxTimes[index] = Min(FastestBmxTimes[index], time);
}

void
CStats::RegisterFastestQuadLapTime(int32 index, int32 time)
{
	if (FastestQuadLapTimes[index] == 0)
		FastestQuadLapTimes[index] = time;
	else
		FastestQuadLapTimes[index] = Min(FastestQuadLapTimes[index], time);
}

void
CStats::RegisterFastestQuadTime(int32 index, int32 time)
{
	if (FastestQuadTimes[index] == 0)
		FastestQuadTimes[index] = time;
	else
		FastestQuadTimes[index] = Min(FastestQuadTimes[index], time);
}

void
CStats::RegisterFastestGolfLapTime(int32 time)
{
	if (FastestGolfLapTime == 0)
		FastestGolfLapTime = time;
	else
		FastestGolfLapTime = Min(FastestGolfLapTime, time);
}

void
CStats::RegisterFastestGolfTime(int32 time)
{
	if (FastestGolfTime == 0)
		FastestGolfTime = time;
	else
		FastestGolfTime = Min(FastestGolfTime, time);
}

void
CStats::RegisterFastestJetSkiLapTime(int32 index, int32 time)
{
	if (FastestWaterSportsLapTimes[index] == 0)
		FastestWaterSportsLapTimes[index] = time;
	else
		FastestWaterSportsLapTimes[index] = Min(FastestWaterSportsLapTimes[index], time);
}

void
CStats::RegisterFastestJetSkiTime(int32 index, int32 time)
{
	if (FastestWaterSportsTimes[index] == 0)
		FastestWaterSportsTimes[index] = time;
	else
		FastestWaterSportsTimes[index] = Min(FastestWaterSportsTimes[index], time);
}

bool
CStats::PopulateFavoriteRadioStationList()
{
	bool silent = true;
	float *times = DMAudio.GetListenTimeArray();
	for (int i = 0; i < NUM_RADIOS; i++) {
		FavoriteRadioStationList[i] = times[i];
		if (FavoriteRadioStationList[i] != 0.0f)
			silent = false;
	}
	return silent;
}

float
CStats::GetFavoriteRadioStationList(int32 station)
{
	return FavoriteRadioStationList[station];
}

int32
CStats::FindMostFavoriteRadioStation()
{
	int32 best = 0;
	float time = FavoriteRadioStationList[0];
	for (int i = 1; i < NUM_RADIOS; i++)
		if (time < FavoriteRadioStationList[i]) {
			time = FavoriteRadioStationList[i];
			best = i;
		}
	return best;
}

int32
CStats::FindLeastFavoriteRadioStation()
{
	int32 worst = 0;
	float time = FavoriteRadioStationList[0];
	for (int i = 1; i < NUM_RADIOS; i++)
		if (time > FavoriteRadioStationList[i]) {
			time = FavoriteRadioStationList[i];
			worst = i;
		}
	return worst;
}

void
CStats::AnotherLifeSavedWithAmbulance()
{
	LivesSavedWithAmbulance++;
}
void
CStats::AnotherCriminalCaught()
{
	CriminalsCaught++;
}
void
CStats::AnotherFireExtinguished()
{
	FiresExtinguished++;
}
void
CStats::RegisterLevelVigilanteMission(int32 level)
{
	HighestLevelVigilanteMission = Max(HighestLevelVigilanteMission, level);
}
void
CStats::RegisterLevelAmbulanceMission(int32 level)
{
	HighestLevelAmbulanceMission = Max(HighestLevelAmbulanceMission, level);
}
void
CStats::RegisterLevelFireMission(int32 level)
{
	HighestLevelFireMission = Max(HighestLevelFireMission, level);
}

_STL::string
CStats::FindCriminalRatingString()
{
	int32 rating = FindCriminalRatingNumber();

	if (rating < 0) {
		if (rating > -500)
			return "RATNG53";
		if (rating > -2000)
			return "RATNG54";
		if (rating > -4000)
			return "RATNG55";
		if (rating > -6000)
			return "RATNG56";
		return "RATNG57";
	}
	if (rating < 20)
		return "RATNG1";
	if (rating < 50)
		return "RATNG2";
	if (rating < 75)
		return "RATNG3";
	if (rating < 100)
		return "RATNG4";
	if (rating < 120)
		return "RATNG5";
	if (rating < 150)
		return "RATNG6";
	if (rating < 200)
		return "RATNG7";
	if (rating < 240)
		return "RATNG8";
	if (rating < 270)
		return "RATNG9";
	if (rating < 300)
		return "RATNG10";
	if (rating < 335)
		return "RATNG11";
	if (rating < 370)
		return "RATNG12";
	if (rating < 400)
		return "RATNG13";
	if (rating < 450)
		return "RATNG14";
	if (rating < 500)
		return "RATNG15";
	if (rating < 550)
		return "RATNG16";
	if (rating < 600)
		return "RATNG17";
	if (rating < 610)
		return "RATNG18";
	if (rating < 650)
		return "RATNG19";
	if (rating < 700)
		return "RATNG20";
	if (rating < 850)
		return "RATNG21";
	if (rating < 1000)
		return "RATNG22";
	if (rating < 1005)
		return "RATNG23";
	if (rating < 1150)
		return "RATNG24";
	if (rating < 1300) {
		if (TimesArrested > 0)
			return "RATNG25";
		return "RATNG24";
	}
	if (rating < 1500)
		return "RATNG26";
	if (rating < 1700)
		return "RATNG27";
	if (rating < 2000)
		return "RATNG28";
	if (rating < 2100)
		return "RATNG29";
	if (rating < 2300)
		return "RATNG30";
	if (rating < 2500)
		return "RATNG31";
	if (rating < 2750)
		return "RATNG32";
	if (rating < 3000)
		return "RATNG33";
	if (rating < 3500)
		return "RATNG34";
	if (rating < 4000)
		return "RATNG35";
	if (rating < 5000)
		return "RATNG36";
	if (rating < 7500)
		return "RATNG37";
	if (rating < 10000)
		return "RATNG38";
	if (rating < 20000)
		return "RATNG39";
	if (rating < 30000)
		return "RATNG40";
	if (rating < 40000)
		return "RATNG41";
	if (rating < 50000)
		return "RATNG42";
	if (rating < 65000)
		return "RATNG43";
	if (rating < 80000)
		return "RATNG44";
	if (rating < 100000)
		return "RATNG45";
	if (rating < 150000)
		return "RATNG46";
	if (rating < 200000)
		return "RATNG47";
	if (rating < 300000)
		return "RATNG48";
	if (rating < 375000)
		return "RATNG49";
	if (rating < 500000)
		return "RATNG50";
	if (rating < 1000000)
		return "RATNG51";
	if (FindPlayerInfo()->m_nVisibleMoney > 10000000)
		return "RATNG52";
	return "RATNG51";
}

const char *
CStats::FindChaseString(float mediaLevel)
{
	if (mediaLevel < 20.0f)
		return "CHASE1";
	if (mediaLevel < 50.0f)
		return "CHASE2";
	if (mediaLevel < 75.0f)
		return "CHASE3";
	if (mediaLevel < 100.0f)
		return "CHASE4";
	if (mediaLevel < 150.0f)
		return "CHASE5";
	if (mediaLevel < 200.0f)
		return "CHASE6";
	if (mediaLevel < 250.0f)
		return "CHASE7";
	if (mediaLevel < 300.0f)
		return "CHASE8";
	if (mediaLevel < 350.0f)
		return "CHASE9";
	if (mediaLevel < 400.0f)
		return "CHASE10";
	if (mediaLevel < 500.0f)
		return "CHASE11";
	if (mediaLevel < 600.0f)
		return "CHASE12";
	if (mediaLevel < 700.0f)
		return "CHASE13";
	if (mediaLevel < 800.0f)
		return "CHASE14";
	if (mediaLevel < 900.0f)
		return "CHASE15";
	if (mediaLevel < 1000.0f)
		return "CHASE16";
	if (mediaLevel < 1200.0f)
		return "CHASE17";
	if (mediaLevel < 1400.0f)
		return "CHASE18";
	if (mediaLevel < 1600.0f)
		return "CHASE19";
	if (mediaLevel < 1800.0f)
		return "CHASE20";
	return "CHASE21";
}

void
CStats::AnotherKillFrenzyPassed()
{
	NumberKillFrenziesPassed++;
}
void
CStats::SetTotalNumberKillFrenzies(int32 total)
{
	TotalNumberKillFrenzies = total;
}
void
CStats::AnotherNeckSnap()
{
	NecksSnapped++;
}
void
CStats::MoneySpentOnWeapons(int32 money)
{
	WeaponBudget += money;
}

void
CStats::AddUnlockedCostume(uint8 costume)
{
	if (costume < NUM_COSTUMES && !(UnlockedCostumes >> costume & 1))
		UnlockedCostumes |= 1 << costume;
}

void
CStats::RemoveUnlockedCostume(uint8 costume)
{
	if (costume < NUM_COSTUMES && UnlockedCostumes & 1 << costume)
		UnlockedCostumes &= ~(1 << costume);
}

void
CStats::CheckPointReachedSuccessfully()
{
	TotalLegitimateKills += KillsSinceLastCheckpoint;
	KillsSinceLastCheckpoint = 0;
}

void
CStats::CheckPointReachedUnsuccessfully()
{
	KillsSinceLastCheckpoint = 0;
}

int32
CStats::FindCriminalRatingNumber()
{
	int32 rating;

	rating = TotalLegitimateKills - 3 * TimesArrested - 3 * TimesDied + 30 * HelisDestroyed + LivesSavedWithAmbulance +
		CriminalsCaught + 10 * HighestLevelAmbulanceMission + 10 * HighestLevelFireMission + FiresExtinguished +
		FindPlayerInfo()->m_nMoney / 5000;
	if (CPad::bHasPlayerCheated || CheatedCount > 0) {
		rating -= CheatedCount;
		if (rating <= -10000)
			rating = -10000;
	} else if (rating <= 0)
		rating = 0;

	if (RoundsFiredByPlayer > 100)
		rating += (float)BulletsThatHit / (float)RoundsFiredByPlayer * 500.0f;
	if (TotalProgressInGame)
		rating += ProgressMade / TotalProgressInGame * 1000.0f;
	return rating;
}

float
CStats::GetPercentageProgress()
{
	float percentage = TotalProgressInGame == 0.0f ? 0.0f : 100.0f * ProgressMade / TotalProgressInGame;
	percentage = Min(100.0f, percentage);
	return percentage;
}

static int32 gLastPoliceDay = -1; // 487ab4, name ours
static int32 gPoliceSpending = 0; // 487ab8, name ours

// returns 0 when the line was built, otherwise the number of lines
int32
CMenuManager::ConstructStatLine(int32 line)
{
	char name[16];
	char result[16];
	int32 counter = 0;
	int32 hours, minutes;
	int32 mostKilledGang, mostKilled;
	bool shown, airShown;

	float percentage = CStats::GetPercentageProgress();
	if (percentage == (int32)percentage) {
		STAT_LINE("PER_COM", STAT_PERCENT, int32, percentage, 0);
	} else {
		STAT_LINE("PER_COM", STAT_PERCENT_FLOAT, float, percentage, 0);
	}
	STAT_LINE("NMISON", STAT_INT, int32, CStats::MissionsGiven, 0);

	minutes = CTimer::m_snTimeInMilliseconds / 60000;
	hours = minutes / 60;
	minutes = minutes % 60;
	STAT_LINE_TIME("ST_TIME", hours, minutes, 0);
	minutes = (CTimer::m_snTimeInMilliseconds + CTimer::m_snTotalTimePlayedInMilliseconds) / 60000;
	hours = minutes / 60;
	minutes = minutes % 60;
	STAT_LINE_TIME("ST_OVTI", hours, minutes, 0);

	STAT_LINE("DAYSPS", STAT_INT, int32, CStats::DaysPassed, 0);
	STAT_LINE("NUMSHV", STAT_INT, int32, CStats::SafeHouseVisits, 0);
	if (gbEmpiresEnabled) {
		STAT_LINE_TEXT("EMP_STA", 0);
		if (CStats::EmpireDevelopmentCosts > 0) {
			STAT_LINE("ST_E_CD", STAT_MONEY, float, CStats::EmpireDevelopmentCosts, 4);
		}
		if (CStats::EmpireRepairCosts > 0) {
			STAT_LINE("ST_E_CR", STAT_MONEY, float, CStats::EmpireRepairCosts, 4);
		}
		if (CStats::BiggestPayday > 0) {
			STAT_LINE("ST_E_BP", STAT_MONEY, float, CStats::BiggestPayday, 4);
		}
		if (CStats::TotalEmpireEarnings > 0) {
			STAT_LINE("ST_E_TE", STAT_MONEY, float, CStats::TotalEmpireEarnings, 4);
		}
		int32 owned;
		int32 total = cEmpireManager::Instance()->m_numSites;
		if (CStats::EmpireSitesOwnedByVance > 0) {
			if (counter == line) {
				owned = CStats::EmpireSitesOwnedByVance;
				BuildStatLine("ST_E_OW", &owned, STAT_INT, &total, 0, 4);
				return 0;
			}
			counter++;
			STAT_LINE("ST_E_OV", STAT_PERCENT, int32, CStats::EmpireSitesOwnedByVance * 100 / total, 4);
		}
		if (CStats::EmpireSitesOwnedByCholos > 0) {
			STAT_LINE("ST_E_OC", STAT_PERCENT, int32, CStats::EmpireSitesOwnedByCholos * 100 / total, 4);
		}
		if (CStats::EmpireSitesOwnedBySharks > 0) {
			STAT_LINE("ST_E_OS", STAT_PERCENT, int32, CStats::EmpireSitesOwnedBySharks * 100 / total, 4);
		}
		if (CStats::EmpireSitesOwnedByBikers > 0) {
			STAT_LINE("ST_E_OB", STAT_PERCENT, int32, CStats::EmpireSitesOwnedByBikers * 100 / total, 4);
		}
		if (CStats::AttacksWon + CStats::AttacksLost > 0) {
			STAT_LINE("ATT_SUC", STAT_PERCENT, int32,
				CStats::AttacksWon * 100 / (CStats::AttacksWon + CStats::AttacksLost), 4);
		}
		if (CStats::TotalSuccessfulDefences + CStats::DefencesLost > 0) {
			STAT_LINE("DEF_SUC", STAT_PERCENT, int32,
				CStats::TotalSuccessfulDefences * 100 / (CStats::TotalSuccessfulDefences + CStats::DefencesLost), 4);
		}
		for (int i = 0; i < CStats::TOTAL_BUSINESS_TYPES; i++) {
			sprintf(name, "PROP_T%i", i + 2);
			if (CStats::PropertiesOwned[i] == 0)
				sprintf(result, "RESP_1");
			else
				sprintf(result, "RES_%i_%i", i + 2, CStats::PropertiesOwned[i]);
			STAT_LINE_TEXT(name, 4);
			if (counter == line) {
				BuildStatLineTextLeftRight("CUR_RES", result, 8);
				return 0;
			}
			counter++;
			STAT_LINE("JOBS_CP", STAT_INT, int32, CStats::BusinessJobsCompleted[i], 8);
		}
	}
	STAT_LINE_OF("FEST_RP", int32, CStats::NumberKillFrenziesPassed, CStats::TotalNumberKillFrenzies);
	if (CStats::BalloonsBurst > 0) {
		STAT_LINE_OF("BAL_BUR", int32, CStats::BalloonsBurst, CStats::TotalNumberOfBalloons);
	}
	if (CGame::nastyGame) {
		STAT_LINE("PE_WAST", STAT_INT, int32, CStats::PeopleKilledByPlayer, 0);
		STAT_LINE("NUM_NS", STAT_INT, int32, CStats::NecksSnapped, 0);
		STAT_LINE("PE_WSOT", STAT_INT, int32, CStats::PeopleKilledByOthers, 0);
	}
	STAT_LINE("CAR_EXP", STAT_INT, int32, CStats::CarsExploded, 0);
	STAT_LINE("BOA_EXP", STAT_INT, int32, CStats::BoatsExploded, 0);
	STAT_LINE("HEL_DST", STAT_INT, int32, CStats::HelisDestroyed, 0);
	STAT_LINE("TYREPOP", STAT_INT, int32, CStats::TyresPopped, 0);
	STAT_LINE("ST_STAR", STAT_INT, int32, CStats::WantedStarsAttained, 0);
	STAT_LINE("ST_STGN", STAT_INT, int32, CStats::WantedStarsEvaded, 0);
	STAT_LINE("TM_BUST", STAT_INT, int32, CStats::TimesArrested, 0);
	STAT_LINE("TM_DED", STAT_INT, int32, CStats::TimesDied, 0);
	STAT_LINE("ST_HEAD", STAT_INT, int32, CStats::HeadsPopped, 0);

	// daily police spending: a new random value every day
	if (gLastPoliceDay != CStats::DaysPassed) {
		gLastPoliceDay = CStats::DaysPassed;
		gPoliceSpending = ((CTimer::m_snTimeInMilliseconds & 0xFF) + 80) * 255.44f;
	}
	STAT_LINE("DAYPLC", STAT_MONEY, float, gPoliceSpending, 0);

	mostKilledGang = 0;
	mostKilled = 0;
	for (int i = PEDTYPE_GANG1; i <= PEDTYPE_GANG9; i++)
		if ((i == PEDTYPE_GANG2 || i == PEDTYPE_GANG3 || i == PEDTYPE_GANG6) &&
			CStats::PedsKilledOfThisType[i] > mostKilled) {
			mostKilled = CStats::PedsKilledOfThisType[i];
			mostKilledGang = i;
		}
	if (mostKilledGang > 0) {
		if (counter == line) {
			switch (mostKilledGang) {
			case PEDTYPE_GANG1: BuildStatLineTextLeftRight("ST_GANG", "ST_GNG1", 0); break;
			case PEDTYPE_GANG2: BuildStatLineTextLeftRight("ST_GANG", "ST_GNG2", 0); break;
			case PEDTYPE_GANG3: BuildStatLineTextLeftRight("ST_GANG", "ST_GNG3", 0); break;
			case PEDTYPE_GANG4: BuildStatLineTextLeftRight("ST_GANG", "ST_GNG4", 0); break;
			case PEDTYPE_GANG5: BuildStatLineTextLeftRight("ST_GANG", "ST_GNG5", 0); break;
			case PEDTYPE_GANG6: BuildStatLineTextLeftRight("ST_GANG", "ST_GNG6", 0); break;
			case PEDTYPE_GANG7: BuildStatLineTextLeftRight("ST_GANG", "ST_GNG7", 0); break;
			case PEDTYPE_GANG8: BuildStatLineTextLeftRight("ST_GANG", "ST_GNG8", 0); break;
			case PEDTYPE_GANG9: BuildStatLineTextLeftRight("ST_GANG", "ST_GNG9", 0); break;
			}
			return 0;
		}
		counter++;
	}

	STAT_LINE("GNG_WST", STAT_INT, int32,
		CStats::PedsKilledOfThisType[PEDTYPE_GANG2] + CStats::PedsKilledOfThisType[PEDTYPE_GANG3] +
			CStats::PedsKilledOfThisType[PEDTYPE_GANG6],
		0);
	STAT_LINE("DED_CRI", STAT_INT, int32, CStats::PedsKilledOfThisType[PEDTYPE_CRIMINAL], 0);
	STAT_LINE("KGS_EXP", STAT_INT, int32, CStats::KgsOfExplosivesUsed, 0);
	STAT_LINE("BUL_FIR", STAT_INT, int32, CStats::RoundsFiredByPlayer, 0);
	STAT_LINE("BUL_HIT", STAT_INT, int32, CStats::BulletsThatHit, 0);
	STAT_LINE("ACCURA", STAT_PERCENT, int32,
		CStats::RoundsFiredByPlayer == 0 ? 0 : (CStats::BulletsThatHit * 100.0f / CStats::RoundsFiredByPlayer), 0);
	switch (cLanguage::Instance()->language) {
	case cLanguage::AMERICAN:
		STAT_LINE("FEST_DF", STAT_FLOAT, float, CStats::DistanceTravelledOnFoot *METERS_TO_MILES, 0);
		STAT_LINE("DISTSWI", STAT_FLOAT, float, CStats::DistanceTravelledSwimming *METERS_TO_MILES, 0);
		STAT_LINE("FEST_DC", STAT_FLOAT, float, CStats::DistanceTravelledByCar *METERS_TO_MILES, 0);
		STAT_LINE("DISTBIK", STAT_FLOAT, float, CStats::DistanceTravelledByBike *METERS_TO_MILES, 0);
		STAT_LINE("DISTBOA", STAT_FLOAT, float, CStats::DistanceTravelledByBoat *METERS_TO_MILES, 0);
		STAT_LINE("DISTHEL", STAT_FLOAT, float, CStats::DistanceTravelledByPlane *METERS_TO_MILES, 0);
		STAT_LINE("TOT_DIS", STAT_FLOAT, float,
			(CStats::DistanceTravelledOnFoot + CStats::DistanceTravelledSwimming + CStats::DistanceTravelledByCar +
				CStats::DistanceTravelledByBoat + CStats::DistanceTravelledByPlane + CStats::DistanceTravelledByBike) *
				METERS_TO_MILES,
			0);
		break;
	case cLanguage::FRENCH:
	case cLanguage::GERMAN:
	case cLanguage::ITALIAN:
	case cLanguage::SPANISH:
		STAT_LINE("FESTDFM", STAT_FLOAT, float, (int32)CStats::DistanceTravelledOnFoot, 0);
		STAT_LINE("DISTSWM", STAT_FLOAT, float, (int32)CStats::DistanceTravelledSwimming, 0);
		STAT_LINE("FESTDCM", STAT_FLOAT, float, (int32)CStats::DistanceTravelledByCar, 0);
		STAT_LINE("DISTBIM", STAT_FLOAT, float, (int32)CStats::DistanceTravelledByBike, 0);
		STAT_LINE("DISTBOM", STAT_FLOAT, float, (int32)CStats::DistanceTravelledByBoat, 0);
		STAT_LINE("DISTHEM", STAT_FLOAT, float, (int32)CStats::DistanceTravelledByPlane, 0);
		STAT_LINE("TOTDISM", STAT_FLOAT, float,
			(int32)(CStats::DistanceTravelledOnFoot + CStats::DistanceTravelledSwimming +
				CStats::DistanceTravelledByCar + CStats::DistanceTravelledByBoat + CStats::DistanceTravelledByPlane +
				CStats::DistanceTravelledByBike),
			0);
		break;
	}

	STAT_LINE("MXCARDM", STAT_FLOAT, float, (int32)CStats::MaximumJumpDistance, 0);
	STAT_LINE("MXCARJM", STAT_FLOAT, float, (int32)CStats::MaximumJumpHeight, 0);
	STAT_LINE("MXFLIP", STAT_INT, int32, CStats::MaximumJumpFlips, 0);
	STAT_LINE("MXJUMP", STAT_DEGREES, int32, CStats::MaximumJumpSpins, 0);
	STAT_LINE_TEXT("BSTSTU", 0);
	switch (CStats::BestStuntJump) {
	case 1: STAT_LINE_RIGHT("INSTUN"); break;
	case 2: STAT_LINE_RIGHT("FLINST"); break;
	case 3: STAT_LINE_RIGHT("PRINST"); break;
	case 4: STAT_LINE_RIGHT("DBINST"); break;
	case 5: STAT_LINE_RIGHT("DBFINS"); break;
	case 6: STAT_LINE_RIGHT("DBPINS"); break;
	case 7: STAT_LINE_RIGHT("TRINST"); break;
	case 8: STAT_LINE_RIGHT("FLTRST"); break;
	case 9: STAT_LINE_RIGHT("PRTRST"); break;
	case 10: STAT_LINE_RIGHT("QUINST"); break;
	case 11: STAT_LINE_RIGHT("FQUINS"); break;
	case 12: STAT_LINE_RIGHT("PQUINS"); break;
	default: STAT_LINE_RIGHT("NOSTUC"); break;
	}

	STAT_LINE_OF("NOUNIF", int32, CStats::NumberOfUniqueJumpsFound, CStats::TotalNumberOfUniqueJumps);
	STAT_LINE("ST_WHEE", STAT_INT, int32, CStats::LongestWheelie, 0);
	STAT_LINE("ST_WHED", STAT_FLOAT, float, CStats::LongestWheelieDist, 0);
	STAT_LINE("ST_STOP", STAT_INT, int32, CStats::LongestStoppie, 0);
	STAT_LINE("ST_STOD", STAT_FLOAT, float, CStats::LongestStoppieDist, 0);
	STAT_LINE("ST_FAPD", STAT_FLOAT, float, CStats::LongestFacePlantDist, 0);
	STAT_LINE("ST_2WHE", STAT_INT, int32, CStats::Longest2Wheel, 0);
	STAT_LINE("ST_2WHD", STAT_FLOAT, float, CStats::Longest2WheelDist, 0);
	if (CStats::CriminalsCaught > 0) {
		STAT_LINE("FEST_CC", STAT_INT, int32, CStats::CriminalsCaught, 0);
	}
	if (CStats::HighestLevelVigilanteMission > 0) {
		STAT_LINE("FEST_HV", STAT_INT, int32, CStats::HighestLevelVigilanteMission, 0);
	}
	if (CStats::PassengersDroppedOffWithTaxi > 0) {
		STAT_LINE("PASDRO", STAT_INT, int32, CStats::PassengersDroppedOffWithTaxi, 0);
	}
	if (CStats::MoneyMadeWithTaxi > 0) {
		STAT_LINE("MONTAX", STAT_MONEY, float, CStats::MoneyMadeWithTaxi, 0);
	}
	if (CStats::LivesSavedWithAmbulance > 0) {
		STAT_LINE("FEST_LS", STAT_INT, int32, CStats::LivesSavedWithAmbulance, 0);
	}
	if (CStats::HighestLevelAmbulanceMission > 0) {
		STAT_LINE("FEST_HA", STAT_INT, int32, CStats::HighestLevelAmbulanceMission, 0);
	}
	if (CStats::FiresExtinguished > 0) {
		STAT_LINE("FEST_FE", STAT_INT, int32, CStats::FiresExtinguished, 0);
	}
	if (CStats::HighestLevelFireMission > 0) {
		STAT_LINE("FIRELVL", STAT_INT, int32, CStats::HighestLevelFireMission, 0);
	}
	if (CStats::NumberOfExportedCars > 0) {
		STAT_LINE_OF("CARSEXP", int32, CStats::NumberOfExportedCars, CStats::TotalNumberOfCarsForExport);
	}
	if (CStats::MostDamageCausedOnCrash > 0) {
		STAT_LINE("ST_CRA", STAT_MONEY, float, CStats::MostDamageCausedOnCrash, 0);
	}
	if (CStats::MostDamageCausedOnRush > 0) {
		STAT_LINE("ST_CRA2", STAT_MONEY, float, CStats::MostDamageCausedOnRush, 0);
	}
	if (CStats::FastestTimeForMashinUpTheMall < INT_MAX) {
		STAT_LINE_TIME("BMX_MAL", CStats::ConvertToMins(CStats::FastestTimeForMashinUpTheMall),
			CStats::ConvertToSecs(CStats::FastestTimeForMashinUpTheMall), 0);
	}
	if (CStats::FastestTimesHarborHovercraftRace < INT_MAX) {
		STAT_LINE_TIME("ST_HOVA", CStats::ConvertToMins(CStats::FastestTimesHarborHovercraftRace),
			CStats::ConvertToSecs(CStats::FastestTimesHarborHovercraftRace), 0);
	}
	if (CStats::FastestTimesHaitiHovercraftRace < INT_MAX) {
		STAT_LINE_TIME("ST_HOVB", CStats::ConvertToMins(CStats::FastestTimesHaitiHovercraftRace),
			CStats::ConvertToSecs(CStats::FastestTimesHaitiHovercraftRace), 0);
	}
	if (CStats::TotalShopliftersApprehended > 0) {
		STAT_LINE("FEST_SH", STAT_INT, int32, CStats::TotalShopliftersApprehended, 0);
	}
	if (CStats::HighestValueSavedCrimewave > 0) {
		STAT_LINE("ST_SLGS", STAT_MONEY, float, CStats::HighestValueSavedCrimewave, 0);
	}
	if (CStats::HighestLevelCrimewave > 0) {
		STAT_LINE("ST_SLHL", STAT_INT, int32, CStats::HighestLevelCrimewave, 0);
	}
	if (CStats::HighestLevelAirRescue > 0) {
		STAT_LINE("ST_ARHL", STAT_INT, int32, CStats::HighestLevelAirRescue, 0);
	}
	if (CStats::HighestLevelHeliSightSeeing > 0) {
		STAT_LINE("ST_HTHL", STAT_INT, int32, CStats::HighestLevelHeliSightSeeing, 0);
	}
	if (CStats::NumberOfSightsViewedInViceSights > 0) {
		STAT_LINE("ST_HTSW", STAT_INT, int32, CStats::NumberOfSightsViewedInViceSights, 0);
	}
	if (CStats::HighestLevelFireCopter > 0) {
		STAT_LINE("ST_FHHL", STAT_INT, int32, CStats::HighestLevelFireCopter, 0);
	}
	if (CStats::HighestLevelBeachPatrol > 0) {
		STAT_LINE("ST_BPHL", STAT_INT, int32, CStats::HighestLevelBeachPatrol, 0);
	}
	if (CStats::FastestCrimsOnWings < INT_MAX) {
		STAT_LINE_TIME("ST_ARFT", CStats::ConvertToMins(CStats::FastestCrimsOnWings),
			CStats::ConvertToSecs(CStats::FastestCrimsOnWings), 0);
	}
	if (CStats::FastestCrimsOnWaterWings < INT_MAX) {
		STAT_LINE_TIME("ST_ARF2", CStats::ConvertToMins(CStats::FastestCrimsOnWaterWings),
			CStats::ConvertToSecs(CStats::FastestCrimsOnWaterWings), 0);
	}
	if (CStats::FastestPlaygroundOnTheTown < INT_MAX) {
		STAT_LINE_TIME("ST_PCJ1", CStats::ConvertToMins(CStats::FastestPlaygroundOnTheTown),
			CStats::ConvertToSecs(CStats::FastestPlaygroundOnTheTown), 0);
	}
	if (CStats::FastestPlaygroundOnThePoint < INT_MAX) {
		STAT_LINE_TIME("ST_PCJ2", CStats::ConvertToMins(CStats::FastestPlaygroundOnThePoint),
			CStats::ConvertToSecs(CStats::FastestPlaygroundOnThePoint), 0);
	}
	if (CStats::FastestPlaygroundOnTheDock < INT_MAX) {
		STAT_LINE_TIME("ST_PCJ3", CStats::ConvertToMins(CStats::FastestPlaygroundOnTheDock),
			CStats::ConvertToSecs(CStats::FastestPlaygroundOnTheDock), 0);
	}
	if (CStats::FastestPlaygroundOnThePark < INT_MAX) {
		STAT_LINE_TIME("ST_PCJ4", CStats::ConvertToMins(CStats::FastestPlaygroundOnThePark),
			CStats::ConvertToSecs(CStats::FastestPlaygroundOnThePark), 0);
	}
	if (CStats::FastestLandSeaAndAirAce < INT_MAX) {
		STAT_LINE_TIME("ST_M_FT", CStats::ConvertToMins(CStats::FastestLandSeaAndAirAce),
			CStats::ConvertToSecs(CStats::FastestLandSeaAndAirAce), 0);
	}
	if (CStats::FastestHymanMemorialODT < INT_MAX) {
		STAT_LINE_TIME("ST_M_F2", CStats::ConvertToMins(CStats::FastestHymanMemorialODT),
			CStats::ConvertToSecs(CStats::FastestHymanMemorialODT), 0);
	}
	if (CStats::FastestSkywolf < INT_MAX) {
		STAT_LINE_TIME(
			"ST_H_FT", CStats::ConvertToMins(CStats::FastestSkywolf), CStats::ConvertToSecs(CStats::FastestSkywolf), 0);
	}
	if (CStats::BestScoreDrivingRange > 0) {
		STAT_LINE("ST_BSDR", STAT_INT, int32, CStats::BestScoreDrivingRange, 0);
		STAT_LINE("ST_HDDR", STAT_FLOAT, float, CStats::FurthestDriveOnRange, 0);
	}
	if (CStats::BestScoreShootingRange > 0) {
		STAT_LINE("ST_BSSR", STAT_INT, int32, CStats::BestScoreShootingRange, 0);
		STAT_LINE_TIME("ST_BSST", CStats::ConvertToMins(CStats::BestTimeShootingRange),
			CStats::ConvertToSecs(CStats::BestTimeShootingRange), 0);
		STAT_LINE("ST_BSSA", STAT_PERCENT, int32, CStats::BestAccuracyShootingRange, 0);
	}

	for (int i = 0; i < CStats::TOTAL_RACES; i++) {
		if (CStats::BestStreetRacePositions[i] != INT_MAX) {
			char race[32];
			sprintf(race, "ST_R_%02d", i + 1);
			STAT_LINE_TEXT(race, 0);
			STAT_LINE("ST_BPOS", STAT_INT, int32, CStats::BestStreetRacePositions[i], 2);
			STAT_LINE_TIME("ST_FTIM", CStats::ConvertToMins(CStats::FastestStreetRaceTimes[i]),
				CStats::ConvertToSecs(CStats::FastestStreetRaceTimes[i]), 2);
			STAT_LINE_TIME("ST_FLAP", CStats::ConvertToMins(CStats::FastestStreetRaceLapTimes[i]),
				CStats::ConvertToSecs(CStats::FastestStreetRaceLapTimes[i]), 2);
		}
	}

	shown = false;
	for (int i = 0; i < CStats::TOTAL_JETSKI_TRACKS; i++) {
		if (CStats::FastestWaterSportsLapTimes[i] != 0) {
			if (!shown) {
				STAT_LINE_TEXT("TT_JSKI", 0);
				shown = true;
			}
			sprintf(name, "ST_C_%02d", i + 1);
			STAT_LINE_TEXT(name, 2);
			STAT_LINE_TIME("ST_FTIM", CStats::ConvertToMins(CStats::FastestWaterSportsTimes[i]),
				CStats::ConvertToSecs(CStats::FastestWaterSportsTimes[i]), 4);
			STAT_LINE_TIME("ST_FLAP", CStats::ConvertToMins(CStats::FastestWaterSportsLapTimes[i]),
				CStats::ConvertToSecs(CStats::FastestWaterSportsLapTimes[i]), 4);
		}
	}

	shown = false;
	airShown = false;
	for (int i = 0; i < CStats::TOTAL_SANCHEZ_TRACKS; i++) {
		if (CStats::FastestSanchezLapTimes[i] != 0) {
			if (!shown) {
				STAT_LINE_TEXT("ST_SATT", 0);
				shown = true;
				airShown = true;
			}
			sprintf(name, "ST_C_%02d", i + 1);
			STAT_LINE_TEXT(name, 2);
			STAT_LINE_TIME("ST_FTIM", CStats::ConvertToMins(CStats::FastestSanchezTimes[i]),
				CStats::ConvertToSecs(CStats::FastestSanchezTimes[i]), 4);
			STAT_LINE_TIME("ST_FLAP", CStats::ConvertToMins(CStats::FastestSanchezLapTimes[i]),
				CStats::ConvertToSecs(CStats::FastestSanchezLapTimes[i]), 4);
		}
	}
	if (CStats::SanchezMaximumAir > 0.0f && airShown) {
		STAT_LINE("ST_MAIR", STAT_FLOAT, float, CStats::SanchezMaximumAir, 2);
	}

	shown = false;
	airShown = false;
	for (int i = 0; i < CStats::TOTAL_BMX_TRACKS; i++) {
		if (CStats::FastestBmxLapTimes[i] != 0) {
			if (!shown) {
				STAT_LINE_TEXT("ST_BMXT", 0);
				shown = true;
				airShown = true;
			}
			sprintf(name, "ST_C_%02d", i + 1);
			STAT_LINE_TEXT(name, 2);
			STAT_LINE_TIME("ST_FTIM", CStats::ConvertToMins(CStats::FastestBmxTimes[i]),
				CStats::ConvertToSecs(CStats::FastestBmxTimes[i]), 4);
			STAT_LINE_TIME("ST_FLAP", CStats::ConvertToMins(CStats::FastestBmxLapTimes[i]),
				CStats::ConvertToSecs(CStats::FastestBmxLapTimes[i]), 4);
		}
	}
	if (CStats::BmxMaximumAir > 0.0f && airShown) {
		STAT_LINE("ST_MAIR", STAT_FLOAT, float, CStats::BmxMaximumAir, 2);
	}

	shown = false;
	airShown = false;
	for (int i = 0; i < CStats::TOTAL_QUAD_TRACKS; i++) {
		if (CStats::FastestQuadLapTimes[i] != 0) {
			if (!shown) {
				STAT_LINE_TEXT("ST_QBTT", 0);
				shown = true;
				airShown = true;
			}
			sprintf(name, "ST_C_%02d", i + 1);
			STAT_LINE_TEXT(name, 2);
			STAT_LINE_TIME("ST_FTIM", CStats::ConvertToMins(CStats::FastestQuadTimes[i]),
				CStats::ConvertToSecs(CStats::FastestQuadTimes[i]), 4);
			STAT_LINE_TIME("ST_FLAP", CStats::ConvertToMins(CStats::FastestQuadLapTimes[i]),
				CStats::ConvertToSecs(CStats::FastestQuadLapTimes[i]), 4);
		}
	}
	if (CStats::QuadMaximumAir > 0.0f && airShown) {
		STAT_LINE("ST_MAIR", STAT_FLOAT, float, CStats::QuadMaximumAir, 2);
	}

	airShown = false;
	if (CStats::FastestGolfLapTime != 0) {
		STAT_LINE_TEXT("TT_GOLF", 0);
		airShown = true;
		STAT_LINE_TIME("ST_FTIM", CStats::ConvertToMins(CStats::FastestGolfTime),
			CStats::ConvertToSecs(CStats::FastestGolfTime), 4);
		STAT_LINE_TIME("ST_FLAP", CStats::ConvertToMins(CStats::FastestGolfLapTime),
			CStats::ConvertToSecs(CStats::FastestGolfLapTime), 4);
	}
	if (CStats::QuadMaximumAir > 0.0f && airShown) { // the original checks the quad here
		STAT_LINE("ST_MAIR", STAT_FLOAT, float, CStats::GolfMaximumAir, 2);
	}

	if (CStats::PhotosTaken > 0) {
		STAT_LINE("ST_PHOT", STAT_INT, int32, CStats::PhotosTaken, 0);
	}
	if (CStats::HighestScores[0] != 0) {
		STAT_LINE("STHC_04", STAT_INT, int32, CStats::HighestScores[0], 0);
	}
	STAT_LINE("ST_DRWN", STAT_INT, int32, CStats::TimesDrowned, 0);
	if (CStats::SeagullsKilled > 0) {
		STAT_LINE("SEAGULL", STAT_INT, int32, CStats::SeagullsKilled, 0);
	}

	if (!CStats::PopulateFavoriteRadioStationList()) {
		if (counter == line) {
			switch (CStats::FindMostFavoriteRadioStation()) {
			case RADIO_FLASH_FM: BuildStatLineTextLeftRight("FST_MFR", "FEA_FM0", 0); break;
			case RADIO_VROCK: BuildStatLineTextLeftRight("FST_MFR", "FEA_FM1", 0); break;
			case RADIO_PARADISE_FM: BuildStatLineTextLeftRight("FST_MFR", "FEA_FM2", 0); break;
			case RADIO_VCPR: BuildStatLineTextLeftRight("FST_MFR", "FEA_FM3", 0); break;
			case RADIO_VCFL: BuildStatLineTextLeftRight("FST_MFR", "FEA_FM4", 0); break;
			case RADIO_WAVE_103: BuildStatLineTextLeftRight("FST_MFR", "FEA_FM5", 0); break;
			case RADIO_FRESH_105: BuildStatLineTextLeftRight("FST_MFR", "FEA_FM6", 0); break;
			case RADIO_ESPANTOSO: BuildStatLineTextLeftRight("FST_MFR", "FEA_FM7", 0); break;
			case RADIO_EMOTION:
			default: BuildStatLineTextLeftRight("FST_MFR", "FEA_FM8", 0); break;
			}
			return 0;
		}
		counter++;
		if (counter == line) {
			switch (CStats::FindLeastFavoriteRadioStation()) {
			case RADIO_FLASH_FM: BuildStatLineTextLeftRight("FST_LFR", "FEA_FM0", 0); break;
			case RADIO_VROCK: BuildStatLineTextLeftRight("FST_LFR", "FEA_FM1", 0); break;
			case RADIO_PARADISE_FM: BuildStatLineTextLeftRight("FST_LFR", "FEA_FM2", 0); break;
			case RADIO_VCPR: BuildStatLineTextLeftRight("FST_LFR", "FEA_FM3", 0); break;
			case RADIO_VCFL: BuildStatLineTextLeftRight("FST_LFR", "FEA_FM4", 0); break;
			case RADIO_WAVE_103: BuildStatLineTextLeftRight("FST_LFR", "FEA_FM5", 0); break;
			case RADIO_FRESH_105: BuildStatLineTextLeftRight("FST_LFR", "FEA_FM6", 0); break;
			case RADIO_ESPANTOSO: BuildStatLineTextLeftRight("FST_LFR", "FEA_FM7", 0); break;
			case RADIO_EMOTION:
			default: BuildStatLineTextLeftRight("FST_LFR", "FEA_FM8", 0); break;
			}
			return 0;
		}
		counter++;
	}

	STAT_LINE("SPRAYIN", STAT_INT, int32, CStats::Sprayings, 0);
	STAT_LINE("ST_WEAP", STAT_MONEY, float, CStats::WeaponBudget, 0);
	STAT_LINE("ST_AUTO", STAT_MONEY, float, CStats::AutoPaintingBudget, 0);
	STAT_LINE("ST_DAMA", STAT_MONEY, float, CStats::PropertyDestroyed, 0);
	if (counter == line) {
		BuildStatLineTextLeftRight("CHASE", CStats::FindChaseString(CStats::HighestChaseValue), 0);
		return 0;
	}
	counter++;
	STAT_LINE("TMSOUT", STAT_INT, int32, CStats::NumberOfClothingChanges, 0);

	shown = false;
	for (int i = 0; i < CStats::NUM_COSTUMES; i++) {
		if (CStats::UnlockedCostumes >> i & 1) {
			if (!shown) {
				STAT_LINE_TEXT("OUTFITS", 0);
				shown = true;
			}
			sprintf(name, "OUT_F%i", i + 1);
			STAT_LINE_TEXT(name, 4);
		}
	}
	return counter;
}

void
CMenuManager::BuildStatLine(const char *text, void *stat, int32 type, void *stat2, int32 isTime, int32 spaces)
{
	if (text == nil)
		return;

	gStatString[0] = '\0';
	if (isTime == 1) {
		int32 minutes = *(int32 *)stat;
		int32 seconds = *(int32 *)stat2;
		if (seconds < 10)
			sprintf(gStatString, " %d:0%d", minutes, seconds);
		else
			sprintf(gStatString, " %d:%d", minutes, seconds);
	} else if (stat2) {
		switch (type) {
		case STAT_INT: {
			int32 value = *(int32 *)stat;
			int32 value2 = *(int32 *)stat2;
			sprintf(gStatString, "  %d %s %d", value, UnicodeToAnsi(TheText.Get("FEST_OO")), value2);
			break;
		}
		case STAT_FLOAT: {
			float value = *(float *)stat;
			float value2 = *(float *)stat2;
			sprintf(gStatString, "  %.2f %s %.2f", value, UnicodeToAnsi(TheText.Get("FEST_OO")), value2);
			break;
		}
		case STAT_PERCENT: {
			int32 value = *(int32 *)stat;
			int32 value2 = *(int32 *)stat2;
			sprintf(gStatString, "  %d%% %s %d%%", value, UnicodeToAnsi(TheText.Get("FEST_OO")), value2);
			break;
		}
		case STAT_PERCENT_FLOAT: {
			float value = *(float *)stat;
			float value2 = *(float *)stat2;
			sprintf(gStatString, "  %.1f%% %s %.1f%%", value, UnicodeToAnsi(TheText.Get("FEST_OO")), value2);
			break;
		}
		case STAT_DEGREES: {
			int32 value = *(int32 *)stat;
			int32 value2 = *(int32 *)stat2;
			sprintf(gStatString, "  %d\xb0 %s %d\xb0", value, UnicodeToAnsi(TheText.Get("FEST_OO")), value2);
			break;
		}
		case STAT_MONEY: {
			float value = *(float *)stat;
			float value2 = *(float *)stat2;
			if (cLanguage::Instance()->language == cLanguage::SPANISH)
				sprintf(gStatString, "  %.2f $ %s %.2f $", value, UnicodeToAscii(TheText.Get("FEST_OO")), value2);
			else
				sprintf(gStatString, "  $%.2f %s $%.2f", value, UnicodeToAscii(TheText.Get("FEST_OO")), value2);
			break;
		}
		}
	} else if (stat) {
		switch (type) {
		case STAT_INT: sprintf(gStatString, "%d", *(int32 *)stat); break;
		case STAT_FLOAT: sprintf(gStatString, "%.2f", *(float *)stat); break;
		case STAT_PERCENT: sprintf(gStatString, "%d%%", *(int32 *)stat); break;
		case STAT_PERCENT_FLOAT: sprintf(gStatString, "%.1f%%", *(float *)stat); break;
		case STAT_DEGREES: sprintf(gStatString, "%d\xb0", *(int32 *)stat); break;
		case STAT_MONEY: {
			float value = *(float *)stat;
			if (cLanguage::Instance()->language == cLanguage::SPANISH)
				sprintf(gStatString, "%.2f $", value);
			else
				sprintf(gStatString, "$%.2f", value);
			break;
		}
		}
	}

	if (spaces > 0 && spaces < 256) {
		uint16 indent[256];
		uint16 space[2];
		indent[0] = 0;
		AsciiToUnicode(" ", space);
		for (int i = 1; i < spaces; i++)
			UnicodeStrcat(indent, space);
		UnicodeStrcpy(gUString, indent);
		UnicodeStrcat(gUString, TheText.Get(text));
		FilterOutColorMarkersFromString(gUString);
		AsciiToUnicode(gStatString, gUString2);
	} else {
		UnicodeStrcpy(gUString, TheText.Get(text));
		FilterOutColorMarkersFromString(gUString);
		AsciiToUnicode(gStatString, gUString2);
	}
}

void
CMenuManager::BuildStatLineTextLeftRight(const char *left, const char *right, int32 spaces)
{
	if (left == nil || right == nil)
		return;

	gUString2[0] = 0;
	UnicodeStrcpy(gUString2, TheText.Get(right));

	if (spaces > 0 && spaces < 256) {
		uint16 indent[256];
		uint16 space[2];
		indent[0] = 0;
		AsciiToUnicode(" ", space);
		for (int i = 1; i < spaces; i++)
			UnicodeStrcat(indent, space);
		UnicodeStrcpy(gUString, indent);
		UnicodeStrcat(gUString, TheText.Get(left));
		FilterOutColorMarkersFromString(gUString);
	} else {
		UnicodeStrcpy(gUString, TheText.Get(left));
		FilterOutColorMarkersFromString(gUString);
	}
}

void
CStats::SaveStats(uint8 *buffer, uint32 *size)
{
	uint8 *buf;
	CheckPointReachedSuccessfully();
	uint32 total = 922;
	for (int i = 0; i < NUM_RADIOS; i++)
		total += sizeof(FavoriteRadioStationList[i]);
	*size = total;
	buf = buffer;

	CopyToBuf(buf, PeopleKilledByPlayer);
	CopyToBuf(buf, PeopleKilledByOthers);
	CopyToBuf(buf, CarsExploded);
	CopyToBuf(buf, BoatsExploded);
	CopyToBuf(buf, TyresPopped);
	CopyToBuf(buf, RoundsFiredByPlayer);
	CopyToBuf(buf, PedsKilledOfThisType);
	CopyToBuf(buf, HelisDestroyed);
	CopyToBuf(buf, ProgressMade);
	CopyToBuf(buf, TotalProgressInGame);
	CopyToBuf(buf, KgsOfExplosivesUsed);
	CopyToBuf(buf, BulletsThatHit);
	CopyToBuf(buf, HeadsPopped);
	CopyToBuf(buf, WantedStarsAttained);
	CopyToBuf(buf, WantedStarsEvaded);
	CopyToBuf(buf, TimesArrested);
	CopyToBuf(buf, TimesDied);
	CopyToBuf(buf, DaysPassed);
	CopyToBuf(buf, SafeHouseVisits);
	CopyToBuf(buf, Sprayings);
	CopyToBuf(buf, MaximumJumpDistance);
	CopyToBuf(buf, MaximumJumpHeight);
	CopyToBuf(buf, MaximumJumpFlips);
	CopyToBuf(buf, MaximumJumpSpins);
	CopyToBuf(buf, BestStuntJump);
	CopyToBuf(buf, NumberOfUniqueJumpsFound);
	CopyToBuf(buf, TotalNumberOfUniqueJumps);
	CopyToBuf(buf, MissionsGiven);
	CopyToBuf(buf, PassengersDroppedOffWithTaxi);
	CopyToBuf(buf, MoneyMadeWithTaxi);
	CopyToBuf(buf, IndustrialPassed);
	CopyToBuf(buf, CommercialPassed);
	CopyToBuf(buf, SuburbanPassed);
	CopyToBuf(buf, NoMoreHurricanes);
	CopyToBuf(buf, DistanceTravelledOnFoot);
	CopyToBuf(buf, DistanceTravelledSwimming);
	CopyToBuf(buf, DistanceTravelledByCar);
	CopyToBuf(buf, DistanceTravelledByBike);
	CopyToBuf(buf, DistanceTravelledByBoat);
	CopyToBuf(buf, DistanceTravelledByPlane);
	CopyToBuf(buf, LivesSavedWithAmbulance);
	CopyToBuf(buf, CriminalsCaught);
	CopyToBuf(buf, FiresExtinguished);
	CopyToBuf(buf, HighestLevelVigilanteMission);
	CopyToBuf(buf, HighestLevelAmbulanceMission);
	CopyToBuf(buf, HighestLevelFireMission);
	CopyToBuf(buf, PhotosTaken);
	CopyToBuf(buf, NumberKillFrenziesPassed);
	CopyToBuf(buf, TotalNumberKillFrenzies);
	CopyToBuf(buf, NecksSnapped);
	CopyToBuf(buf, TimesDrowned);
	CopyToBuf(buf, SeagullsKilled);
	CopyToBuf(buf, WeaponBudget);
	CopyToBuf(buf, LongestWheelie);
	CopyToBuf(buf, LongestStoppie);
	CopyToBuf(buf, Longest2Wheel);
	CopyToBuf(buf, LongestWheelieDist);
	CopyToBuf(buf, LongestStoppieDist);
	CopyToBuf(buf, Longest2WheelDist);
	CopyToBuf(buf, LongestFacePlantDist);
	CopyToBuf(buf, AutoPaintingBudget);
	CopyToBuf(buf, PropertyDestroyed);
	CopyToBuf(buf, UnlockedCostumes);
	CopyToBuf(buf, HighestChaseValue);
	CopyToBuf(buf, HighestScores);
	CopyToBuf(buf, KillsSinceLastCheckpoint);
	CopyToBuf(buf, TotalLegitimateKills);
	CopyToBuf(buf, LastMissionPassedName);
	CopyToBuf(buf, CheatedCount);
	CopyToBuf(buf, SanchezMaximumAir);
	CopyToBuf(buf, BmxMaximumAir);
	CopyToBuf(buf, QuadMaximumAir);
	CopyToBuf(buf, GolfMaximumAir);
	CopyToBuf(buf, NumberOfClothingChanges);
	CopyToBuf(buf, BestStreetRacePositions);
	CopyToBuf(buf, FastestStreetRaceLapTimes);
	CopyToBuf(buf, FastestStreetRaceTimes);
	CopyToBuf(buf, FastestSanchezLapTimes);
	CopyToBuf(buf, FastestSanchezTimes);
	CopyToBuf(buf, FastestBmxLapTimes);
	CopyToBuf(buf, FastestBmxTimes);
	CopyToBuf(buf, FastestQuadLapTimes);
	CopyToBuf(buf, FastestQuadTimes);
	CopyToBuf(buf, FastestGolfLapTime);
	CopyToBuf(buf, FastestGolfTime);
	CopyToBuf(buf, FastestWaterSportsLapTimes);
	CopyToBuf(buf, FastestWaterSportsTimes);
	CopyToBuf(buf, BusinessJobsCompleted);
	CopyToBuf(buf, AttacksWon);
	CopyToBuf(buf, AttacksLost);
	CopyToBuf(buf, TotalSuccessfulDefences);
	CopyToBuf(buf, DefencesLost);
	CopyToBuf(buf, EmpireDevelopmentCosts);
	CopyToBuf(buf, EmpireRepairCosts);
	CopyToBuf(buf, BiggestPayday);
	CopyToBuf(buf, TotalEmpireEarnings);
	CopyToBuf(buf, TotalShopliftersApprehended);
	CopyToBuf(buf, HighestValueSavedCrimewave);
	CopyToBuf(buf, HighestLevelCrimewave);
	CopyToBuf(buf, MostDamageCausedOnCrash);
	CopyToBuf(buf, MostDamageCausedOnRush);
	CopyToBuf(buf, FastestTimeForMashinUpTheMall);
	CopyToBuf(buf, FastestTimesHarborHovercraftRace);
	CopyToBuf(buf, FastestTimesHaitiHovercraftRace);
	CopyToBuf(buf, HighestLevelAirRescue);
	CopyToBuf(buf, HighestLevelHeliSightSeeing);
	CopyToBuf(buf, NumberOfSightsViewedInViceSights);
	CopyToBuf(buf, HighestLevelFireCopter);
	CopyToBuf(buf, HighestLevelBeachPatrol);
	CopyToBuf(buf, FastestCrimsOnWings);
	CopyToBuf(buf, FastestCrimsOnWaterWings);
	CopyToBuf(buf, FastestPlaygroundOnTheTown);
	CopyToBuf(buf, FastestPlaygroundOnThePoint);
	CopyToBuf(buf, FastestPlaygroundOnTheDock);
	CopyToBuf(buf, FastestPlaygroundOnThePark);
	CopyToBuf(buf, FastestLandSeaAndAirAce);
	CopyToBuf(buf, FastestHymanMemorialODT);
	CopyToBuf(buf, FastestSkywolf);
	CopyToBuf(buf, BestScoreDrivingRange);
	CopyToBuf(buf, FurthestDriveOnRange);
	CopyToBuf(buf, BestTimeShootingRange);
	CopyToBuf(buf, BestScoreShootingRange);
	CopyToBuf(buf, BestAccuracyShootingRange);
	PopulateFavoriteRadioStationList();
	for (int i = 0; i < NUM_RADIOS; i++)
		CopyToBuf(buf, FavoriteRadioStationList[i]);
}

void
CStats::LoadStats(uint8 *buf, uint32 size)
{
	CopyFromBuf(buf, PeopleKilledByPlayer);
	CopyFromBuf(buf, PeopleKilledByOthers);
	CopyFromBuf(buf, CarsExploded);
	CopyFromBuf(buf, BoatsExploded);
	CopyFromBuf(buf, TyresPopped);
	CopyFromBuf(buf, RoundsFiredByPlayer);
	CopyFromBuf(buf, PedsKilledOfThisType);
	CopyFromBuf(buf, HelisDestroyed);
	CopyFromBuf(buf, ProgressMade);
	CopyFromBuf(buf, TotalProgressInGame);
	CopyFromBuf(buf, KgsOfExplosivesUsed);
	CopyFromBuf(buf, BulletsThatHit);
	CopyFromBuf(buf, HeadsPopped);
	CopyFromBuf(buf, WantedStarsAttained);
	CopyFromBuf(buf, WantedStarsEvaded);
	CopyFromBuf(buf, TimesArrested);
	CopyFromBuf(buf, TimesDied);
	CopyFromBuf(buf, DaysPassed);
	CopyFromBuf(buf, SafeHouseVisits);
	CopyFromBuf(buf, Sprayings);
	CopyFromBuf(buf, MaximumJumpDistance);
	CopyFromBuf(buf, MaximumJumpHeight);
	CopyFromBuf(buf, MaximumJumpFlips);
	CopyFromBuf(buf, MaximumJumpSpins);
	CopyFromBuf(buf, BestStuntJump);
	CopyFromBuf(buf, NumberOfUniqueJumpsFound);
	CopyFromBuf(buf, TotalNumberOfUniqueJumps);
	CopyFromBuf(buf, MissionsGiven);
	CopyFromBuf(buf, PassengersDroppedOffWithTaxi);
	CopyFromBuf(buf, MoneyMadeWithTaxi);
	CopyFromBuf(buf, IndustrialPassed);
	CopyFromBuf(buf, CommercialPassed);
	CopyFromBuf(buf, SuburbanPassed);
	CopyFromBuf(buf, NoMoreHurricanes);
	CopyFromBuf(buf, DistanceTravelledOnFoot);
	CopyFromBuf(buf, DistanceTravelledSwimming);
	CopyFromBuf(buf, DistanceTravelledByCar);
	CopyFromBuf(buf, DistanceTravelledByBike);
	CopyFromBuf(buf, DistanceTravelledByBoat);
	CopyFromBuf(buf, DistanceTravelledByPlane);
	CopyFromBuf(buf, LivesSavedWithAmbulance);
	CopyFromBuf(buf, CriminalsCaught);
	CopyFromBuf(buf, FiresExtinguished);
	CopyFromBuf(buf, HighestLevelVigilanteMission);
	CopyFromBuf(buf, HighestLevelAmbulanceMission);
	CopyFromBuf(buf, HighestLevelFireMission);
	CopyFromBuf(buf, PhotosTaken);
	CopyFromBuf(buf, NumberKillFrenziesPassed);
	CopyFromBuf(buf, TotalNumberKillFrenzies);
	CopyFromBuf(buf, NecksSnapped);
	CopyFromBuf(buf, TimesDrowned);
	CopyFromBuf(buf, SeagullsKilled);
	CopyFromBuf(buf, WeaponBudget);
	CopyFromBuf(buf, LongestWheelie);
	CopyFromBuf(buf, LongestStoppie);
	CopyFromBuf(buf, Longest2Wheel);
	CopyFromBuf(buf, LongestWheelieDist);
	CopyFromBuf(buf, LongestStoppieDist);
	CopyFromBuf(buf, Longest2WheelDist);
	CopyFromBuf(buf, LongestFacePlantDist);
	CopyFromBuf(buf, AutoPaintingBudget);
	CopyFromBuf(buf, PropertyDestroyed);
	CopyFromBuf(buf, UnlockedCostumes);
	CopyFromBuf(buf, HighestChaseValue);
	CopyFromBuf(buf, HighestScores);
	CopyFromBuf(buf, KillsSinceLastCheckpoint);
	CopyFromBuf(buf, TotalLegitimateKills);
	CopyFromBuf(buf, LastMissionPassedName);
	CopyFromBuf(buf, CheatedCount);
	CopyFromBuf(buf, SanchezMaximumAir);
	CopyFromBuf(buf, BmxMaximumAir);
	CopyFromBuf(buf, QuadMaximumAir);
	CopyFromBuf(buf, GolfMaximumAir);
	CopyFromBuf(buf, NumberOfClothingChanges);
	CopyFromBuf(buf, BestStreetRacePositions);
	CopyFromBuf(buf, FastestStreetRaceLapTimes);
	CopyFromBuf(buf, FastestStreetRaceTimes);
	CopyFromBuf(buf, FastestSanchezLapTimes);
	CopyFromBuf(buf, FastestSanchezTimes);
	CopyFromBuf(buf, FastestBmxLapTimes);
	CopyFromBuf(buf, FastestBmxTimes);
	CopyFromBuf(buf, FastestQuadLapTimes);
	CopyFromBuf(buf, FastestQuadTimes);
	CopyFromBuf(buf, FastestGolfLapTime);
	CopyFromBuf(buf, FastestGolfTime);
	CopyFromBuf(buf, FastestWaterSportsLapTimes);
	CopyFromBuf(buf, FastestWaterSportsTimes);
	CopyFromBuf(buf, BusinessJobsCompleted);
	CopyFromBuf(buf, AttacksWon);
	CopyFromBuf(buf, AttacksLost);
	CopyFromBuf(buf, TotalSuccessfulDefences);
	CopyFromBuf(buf, DefencesLost);
	CopyFromBuf(buf, EmpireDevelopmentCosts);
	CopyFromBuf(buf, EmpireRepairCosts);
	CopyFromBuf(buf, BiggestPayday);
	CopyFromBuf(buf, TotalEmpireEarnings);
	CopyFromBuf(buf, TotalShopliftersApprehended);
	CopyFromBuf(buf, HighestValueSavedCrimewave);
	CopyFromBuf(buf, HighestLevelCrimewave);
	CopyFromBuf(buf, MostDamageCausedOnCrash);
	CopyFromBuf(buf, MostDamageCausedOnRush);
	CopyFromBuf(buf, FastestTimeForMashinUpTheMall);
	CopyFromBuf(buf, FastestTimesHarborHovercraftRace);
	CopyFromBuf(buf, FastestTimesHaitiHovercraftRace);
	CopyFromBuf(buf, HighestLevelAirRescue);
	CopyFromBuf(buf, HighestLevelHeliSightSeeing);
	CopyFromBuf(buf, NumberOfSightsViewedInViceSights);
	CopyFromBuf(buf, HighestLevelFireCopter);
	CopyFromBuf(buf, HighestLevelBeachPatrol);
	CopyFromBuf(buf, FastestCrimsOnWings);
	CopyFromBuf(buf, FastestCrimsOnWaterWings);
	CopyFromBuf(buf, FastestPlaygroundOnTheTown);
	CopyFromBuf(buf, FastestPlaygroundOnThePoint);
	CopyFromBuf(buf, FastestPlaygroundOnTheDock);
	CopyFromBuf(buf, FastestPlaygroundOnThePark);
	CopyFromBuf(buf, FastestLandSeaAndAirAce);
	CopyFromBuf(buf, FastestHymanMemorialODT);
	CopyFromBuf(buf, FastestSkywolf);
	CopyFromBuf(buf, BestScoreDrivingRange);
	CopyFromBuf(buf, FurthestDriveOnRange);
	CopyFromBuf(buf, BestTimeShootingRange);
	CopyFromBuf(buf, BestScoreShootingRange);
	CopyFromBuf(buf, BestAccuracyShootingRange);
	for (int i = 0; i < NUM_RADIOS; i++)
		CopyFromBuf(buf, FavoriteRadioStationList[i]);
}

int32
CStats::ConvertToMins(int32 seconds)
{
	int32 minutes = 0;
	while (seconds >= 60) {
		seconds -= 60;
		minutes++;
	}
	return minutes;
}

int32
CStats::ConvertToSecs(int32 seconds)
{
	while (seconds >= 60)
		seconds -= 60;
	return seconds > -1 ? seconds : -seconds; // Abs() gives other code
}
