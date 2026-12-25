// Statistics. Order of the declarations = order in CStats::Init. Every variable is proven by Init, SaveStats and LoadStats; the names that LCS does not
// have come from the text key of the statistics page (CMenuManager::ConstructStatLine), unk_KEY where the meaning of the key is not certain
#pragma once
#include "types.h"
#include "stlstring.h"
class CStats { public:
	enum { NUM_PEDTYPES = 23, TOTAL_HIGHEST_SCORES = 1, TOTAL_RACES = 9, TOTAL_SANCHEZ_TRACKS = 12, TOTAL_BMX_TRACKS = 8, TOTAL_QUAD_TRACKS = 4, TOTAL_JETSKI_TRACKS = 8,
		TOTAL_BUSINESS_TYPES = 6, NUM_RADIOS = 9, NUM_COSTUMES = 16 };
	static int32 PeopleKilledByOthers;
	static int32 PeopleKilledByPlayer;
	static int32 CarsExploded;
	static int32 BoatsExploded;
	static int32 RoundsFiredByPlayer;
	static int32 PedsKilledOfThisType[NUM_PEDTYPES];
	static int32 HelisDestroyed;
	static float ProgressMade;
	static int32 KgsOfExplosivesUsed;
	static int32 BulletsThatHit;
	static int32 TyresPopped;
	static int32 HeadsPopped;
	static int32 WantedStarsAttained;
	static int32 WantedStarsEvaded;
	static int32 TimesArrested;
	static int32 TimesDied;
	static int32 DaysPassed;
	static int32 SafeHouseVisits;
	static int32 Sprayings;
	static float MaximumJumpDistance;
	static float MaximumJumpHeight;
	static int32 MaximumJumpFlips;
	static int32 MaximumJumpSpins;
	static int32 BestStuntJump;
	static int32 NumberOfUniqueJumpsFound;
	static int32 TotalNumberOfUniqueJumps;
	static int32 MissionsGiven;
	static int32 MissionsPassed;
	static int32 PassengersDroppedOffWithTaxi;
	static int32 MoneyMadeWithTaxi;
	static float DistanceTravelledOnFoot;
	static float DistanceTravelledSwimming;	// DISTSWI
	static float DistanceTravelledByCar;
	static float DistanceTravelledByBike;
	static float DistanceTravelledByBoat;
	static float DistanceTravelledByPlane;	// with helicopters
	static int32 LivesSavedWithAmbulance;
	static int32 HighestLevelVigilanteMission;
	static int32 CriminalsCaught;
	static int32 HighestLevelAmbulanceMission;
	static int32 HighestLevelFireMission;
	static int32 FiresExtinguished;
	static int32 PhotosTaken;
	static int32 NumberKillFrenziesPassed;
	static int32 TotalNumberKillFrenzies;
	static int32 NeckSnaps;	// NUM_NS, counted by the melee event of 0x1212A0
	static int32 TimesDrowned;
	static int32 SeagullsKilled;
	static float WeaponBudget;
	static int32 LongestWheelie;
	static int32 LongestStoppie;
	static int32 Longest2Wheel;
	static float LongestWheelieDist;
	static float LongestStoppieDist;
	static float Longest2WheelDist;
	static float LongestFacePlantDist;
	static float AutoPaintingBudget;
	static int32 PropertyDestroyed;
	static float HighestChaseValue;
	static int32 CheatedCount;
	static int32 HighestScores[TOTAL_HIGHEST_SCORES];	// STHC_04
	static int32 BestStreetRacePositions[TOTAL_RACES];	// ST_BPOS, ST_R_01 and so on
	static int32 FastestStreetRaceLapTimes[TOTAL_RACES];	// ST_FLAP
	static int32 FastestStreetRaceTimes[TOTAL_RACES];	// ST_FTIM
	static int32 FastestSanchezLapTimes[TOTAL_SANCHEZ_TRACKS];	// ST_SATT
	static int32 FastestSanchezTimes[TOTAL_SANCHEZ_TRACKS];
	static int32 FastestBmxLapTimes[TOTAL_BMX_TRACKS];	// ST_BMXT
	static int32 FastestBmxTimes[TOTAL_BMX_TRACKS];
	static int32 FastestQuadLapTimes[TOTAL_QUAD_TRACKS];	// ST_QBTT
	static int32 FastestQuadTimes[TOTAL_QUAD_TRACKS];
	static int32 FastestJetSkiLapTimes[TOTAL_JETSKI_TRACKS];	// TT_JSKI
	static int32 FastestJetSkiTimes[TOTAL_JETSKI_TRACKS];
	static uint8 PropertiesOwned[TOTAL_BUSINESS_TYPES];	// PROP_T0 and so on: number of sites for each kind of business
	static int32 BusinessJobsCompleted[TOTAL_BUSINESS_TYPES];	// JOBS_CP
	static int32 FastestGolfLapTime;	// TT_GOLF
	static int32 FastestGolfTime;
	static uint32 AttacksWon;	// ATT_SUC: won / (won + lost)
	static uint32 AttacksLost;
	static uint32 DefencesWon;	// DEF_SUC
	static uint32 DefencesLost;
	static uint32 unk_ST_E_CD;	// money of the empire
	static uint32 unk_ST_E_CR;
	static uint32 unk_ST_E_BP;
	static uint32 unk_ST_E_TE;
	static uint8 unk_ST_E_OV;	// four percentages of the empire
	static uint8 unk_ST_E_OC;
	static uint8 unk_ST_E_OS;
	static uint8 unk_ST_E_OB;
	static int32 KillsSinceLastCheckpoint;
	static int32 TotalLegitimateKills;
	static char LastMissionPassedName[8];
	static int32 IndustrialPassed;
	static int32 CommercialPassed;
	static int32 SuburbanPassed;
	static int32 NoMoreHurricanes;
	static int32 ShowChaseStatOnScreen;
	static uint16 UnlockedCostumes;
	static uint16 BalloonsBurst;	// BAL_BUR
	static uint16 TotalNumberOfBalloons;
	static int32 NumberOfExportedCars;
	static int32 TotalNumberOfCarsForExport;
	static float SanchezMaxAir;	// ST_MAIR
	static float BmxMaxAir;
	static float QuadMaxAir;
	static float GolfMaxAir;
	static int32 unk_TMSOUT;
	static int32 unk_FEST_SH;
	static int32 unk_ST_SLGS;	// money
	static int32 unk_ST_SLHL;
	static int32 unk_ST_CRA;	// money
	static int32 unk_ST_CRA2;	// money
	static int32 unk_BMX_MAL;	// the ones with INT_MAX are times
	static int32 unk_ST_HOVA;
	static int32 unk_ST_HOVB;
	static int32 unk_ST_ARHL;	// highest levels
	static int32 unk_ST_HTHL;
	static int32 unk_ST_HTSW;
	static int32 unk_ST_FHHL;
	static int32 unk_ST_BPHL;
	static int32 unk_ST_ARFT;
	static int32 unk_ST_ARF2;
	static int32 unk_ST_PCJ1;
	static int32 unk_ST_PCJ2;
	static int32 unk_ST_PCJ3;
	static int32 unk_ST_PCJ4;
	static int32 unk_ST_M_FT;
	static int32 unk_ST_M_F2;
	static int32 unk_ST_H_FT;
	static int32 unk_ST_BSDR;
	static float unk_ST_HDDR;
	static int32 unk_ST_BSST;
	static int32 unk_ST_BSSR;
	static int32 unk_ST_BSSA;	// percentage
	static float FavoriteRadioStationList[NUM_RADIOS];
	static float TotalProgressInGame;

	static void Init();
	static void RegisterHighestScore(int32 index, int32 score);
	static void RegisterBestRacePosition(int32 index, int32 position);
	static void RegisterFastestRaceLapTime(int32 index, int32 time);
	static void RegisterFastestRaceTime(int32 index, int32 time);
	static void RegisterFastestSanchezLapTime(int32 index, int32 time);
	static void RegisterFastestSanchezTime(int32 index, int32 time);
	static void RegisterFastestBmxLapTime(int32 index, int32 time);
	static void RegisterFastestBmxTime(int32 index, int32 time);
	static void RegisterFastestQuadLapTime(int32 index, int32 time);
	static void RegisterFastestQuadTime(int32 index, int32 time);
	static void RegisterFastestGolfLapTime(int32 time);
	static void RegisterFastestGolfTime(int32 time);
	static void RegisterFastestJetSkiLapTime(int32 index, int32 time);
	static void RegisterFastestJetSkiTime(int32 index, int32 time);
	static bool PopulateFavoriteRadioStationList();
	static float GetFavoriteRadioStationList(int32 station);
	static int32 FindMostFavoriteRadioStation();
	static int32 FindLeastFavoriteRadioStation();
	static void AnotherLifeSavedWithAmbulance();
	static void AnotherCriminalCaught();
	static void AnotherFireExtinguished();
	static void RegisterLevelVigilanteMission(int32 level);
	static void RegisterLevelAmbulanceMission(int32 level);
	static void RegisterLevelFireMission(int32 level);
	static _STL::string FindCriminalRatingString();
	static const char *FindChaseString(float mediaLevel);
	static void AnotherKillFrenzyPassed();
	static void SetTotalNumberKillFrenzies(int32 total);
	static void AnotherNeckSnap();
	static void MoneySpentOnWeapons(int32 money);
	static void AddUnlockedCostume(uint8 costume);
	static void RemoveUnlockedCostume(uint8 costume);
	static void CheckPointReachedSuccessfully();
	static void CheckPointReachedUnsuccessfully();
	static int32 FindCriminalRatingNumber();
	static float GetPercentageProgress();
	static void SaveStats(uint8 *buf, uint32 *size);
	static void LoadStats(uint8 *buf, uint32 size);
	static int32 ConvertToMins(int32 seconds);
	static int32 ConvertToSecs(int32 seconds);
};
