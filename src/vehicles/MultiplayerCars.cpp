// MultiplayerCars.cpp: which cars a multiplayer game may use (left over from the PSP version)
#include "formats.h"
#include "modelindices.h"
#include "vehicle.h"
#include "stats.h"

int32 GetLevelOfCompleteness();

bool
IsCarAllowedInMultiplayer(uint32 model, bool special)
{
	if (model < MI_6ATV)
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
		case MI_BAGGAGE:
		case MI_CABBIE:
		case MI_FBICAR:
		case MI_AMBULAN:
			if (GetLevelOfCompleteness() >= 1)
				return true;
			break;
		case MI_CADDY:
		case MI_ENFORCER:
			if (GetLevelOfCompleteness() >= 3)
				return true;
			break;
		}
	}
	switch (model) { // the names of most of these models are not known yet
	case MI_BANSHEE:
	case MI_BURRITO:
	case MI_LANDSTAL:
	case MI_MOP50:
	case MI_SANCHEZ:
	case MI_STALLION:
	case MI_PONY:
	case MI_PCJ600:
	case MI_FREEWAY:
	case MI_VOODOO:
	case MI_STREETFI:
	case MI_STINGER:
	case MI_SABRETB:
		if (GetLevelOfCompleteness() >= 0)
			return true;
		break;
	case MI_PEREN:
	case MI_BOBCAT:
	case MI_PIMP:
	case MI_ELECTRAG:
	case MI_PATRIOT:
	case MI_RUMPO:
	case MI_FAGGIO:
	case MI_QUAD:
	case MI_BOXVIL:
	case MI_PHEONIX:
	case MI_MESA:
	case MI_CHOLLO:
	case MI_CUBAN:
		if (GetLevelOfCompleteness() >= 1)
			return true;
		break;
	case MI_ADMIRAL:
	case MI_ELECTRAP:
	case MI_GLENDALE:
	case MI_VICECHEE:
	case MI_ANGEL:
	case MI_GANGBUR:
	case MI_INFERNUS:
	case MI_SENTXS:
	case MI_WASHING:
		if (GetLevelOfCompleteness() >= 2)
			return true;
		break;
	case MI_DELUXO:
	case MI_GREENWOO:
	case MI_SANDKING:
	case MI_VIRGO:
	case MI_BFINJECT:
	case MI_COMET:
	case MI_REGINA:
		if (GetLevelOfCompleteness() >= 3)
			return true;
		break;
	case MI_BLISTAC:
	case MI_ESPERANT:
	case MI_HERMES:
	case MI_IDAHO:
	case MI_MANANA:
	case MI_SENTINEL:
	case MI_MOONBEAM:
	case MI_BENSON:
	case MI_MULE:
	case MI_YANKEE:
	case MI_SABRE:
		if (GetLevelOfCompleteness() >= 4)
			return true;
		break;
	}
	return false;
}

const char *IGnames[] /* 0x48A048 */ = { "plr", "plr2", "plr3", "plr4", "plr5", "plr6", "plr7", "plr8", "plr9", "plr10",
	"plr11", "plr12", "plr13", "plr14", "plr15", "plr16", "" };
const char *CSnames[] /* 0x48A090 */ = { "csplr", "csplr2", "csplr3", "csplr4", "csplr5", "csplr6", "csplr7", "csplr8",
	"csplr9", "csplr10", "csplr11", "csplr12", "csplr13", "csplr14", "csplr15", "csplr16", "" };
