// MultiplayerCars.cpp: which cars a multiplayer game may use (left over from the PSP version)
#include "modelindices.h"
#include "vehicle.h"
#include "stats.h"

// 3d02dc..3d02e8
bool gMultiplayerCheat1 = false, gMultiplayerCheat2 = false, gMultiplayerCheat3 = false, gMultiplayerCheat4 = false;
bool gDeveloperFlag = false; // 0x48A624

// 0 at the start, 1 to 3 after each island, 4 with 100 %
int32
GetLevelOfCompleteness()
{
	int32 level = 0;
	if (CStats::IndustrialPassed || gMultiplayerCheat1)
		level = 1;
	if (CStats::CommercialPassed || gMultiplayerCheat2)
		level = 2;
	if (CStats::SuburbanPassed || gMultiplayerCheat3)
		level = 3;
	if (CStats::GetPercentageProgress() >= 100.0f || gMultiplayerCheat4 || gDeveloperFlag)
		level = 4;
	return level;
}

bool
IsCarAllowedInMultiplayer(uint32 model, bool special)
{
	if (model < 170)
		return false;
	if (model > gpModelIndices->MI_LAST_MULTIPLAYER_CAR)
		return false;
	if (special) {
		switch (model) {
		case MI_POLICE:
		case MI_TAXI:
			if (GetLevelOfCompleteness() >= 0)
				return true;
			break;
		case 174:
		case MI_CABBIE:
		case MI_FBICAR:
		case MI_AMBULAN:
			if (GetLevelOfCompleteness() >= 1)
				return true;
			break;
		case 184:
		case MI_ENFORCER:
			if (GetLevelOfCompleteness() >= 3)
				return true;
			break;
		}
	}
	switch (model) { // the names of most of these models are not known yet
	case 175:
	case 182:
	case 200:
	case 202:
	case 205:
	case MI_STALLION:
	case 210:
	case MI_PCJ600:
	case 232:
	case 239:
	case 252:
	case 254:
	case 273:
		if (GetLevelOfCompleteness() >= 0)
			return true;
		break;
	case 176:
	case 180:
	case 186:
	case 190:
	case 209:
	case 224:
	case 229:
	case 230:
	case 235:
	case 256:
	case 259:
	case 265:
	case 267:
		if (GetLevelOfCompleteness() >= 1)
			return true;
		break;
	case 171:
	case MI_POLICEBIKE:
	case 195:
	case MI_VICECHEE:
	case 231:
	case 269:
	case 270:
	case 274:
	case 276:
		if (GetLevelOfCompleteness() >= 2)
			return true;
		break;
	case 187:
	case 196:
	case 245:
	case 253:
	case 255:
	case 266:
	case 271:
		if (GetLevelOfCompleteness() >= 3)
			return true;
		break;
	case 177:
	case 192:
	case 197:
	case 199:
	case 201:
	case 211:
	case 223:
	case 236:
	case 238:
	case 243:
	case 272:
		if (GetLevelOfCompleteness() >= 4)
			return true;
		break;
	}
	return false;
}
