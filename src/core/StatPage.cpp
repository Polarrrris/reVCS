#include "stats.h"
#include "statlines.h"
#define INT_MAX 0x7FFFFFFF
#include "timer.h"
#include "game.h"
#include "world.h"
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
			case 0: BuildStatLineTextLeftRight("FST_MFR", "FEA_FM0", 0); break;
			case 1: BuildStatLineTextLeftRight("FST_MFR", "FEA_FM1", 0); break;
			case 2: BuildStatLineTextLeftRight("FST_MFR", "FEA_FM2", 0); break;
			case 3: BuildStatLineTextLeftRight("FST_MFR", "FEA_FM3", 0); break;
			case 4: BuildStatLineTextLeftRight("FST_MFR", "FEA_FM4", 0); break;
			case 5: BuildStatLineTextLeftRight("FST_MFR", "FEA_FM5", 0); break;
			case 6: BuildStatLineTextLeftRight("FST_MFR", "FEA_FM6", 0); break;
			case 7: BuildStatLineTextLeftRight("FST_MFR", "FEA_FM7", 0); break;
			case 8:
			default: BuildStatLineTextLeftRight("FST_MFR", "FEA_FM8", 0); break;
			}
			return 0;
		}
		counter++;
		if (counter == line) {
			switch (CStats::FindLeastFavoriteRadioStation()) {
			case 0: BuildStatLineTextLeftRight("FST_LFR", "FEA_FM0", 0); break;
			case 1: BuildStatLineTextLeftRight("FST_LFR", "FEA_FM1", 0); break;
			case 2: BuildStatLineTextLeftRight("FST_LFR", "FEA_FM2", 0); break;
			case 3: BuildStatLineTextLeftRight("FST_LFR", "FEA_FM3", 0); break;
			case 4: BuildStatLineTextLeftRight("FST_LFR", "FEA_FM4", 0); break;
			case 5: BuildStatLineTextLeftRight("FST_LFR", "FEA_FM5", 0); break;
			case 6: BuildStatLineTextLeftRight("FST_LFR", "FEA_FM6", 0); break;
			case 7: BuildStatLineTextLeftRight("FST_LFR", "FEA_FM7", 0); break;
			case 8:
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
