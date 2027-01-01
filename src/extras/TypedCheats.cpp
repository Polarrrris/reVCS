// The cheats as words that are typed, like those of the PC version of Vice City: the same word for the same effect.
// "IFIWEREARICHMAN" is that of GTA III; the last two are ours, no other game has these cheats. The codes of the
// controller stay as they are (Pad.cpp)
#include "types.h"
#include "cutscenemgr.h"
#include "hud.h"
#include "text.h"
#include "world.h"
#include "display.h"
#include "typedcheats.h"
#include "../skel/sdlinput.h"

void WeaponCheat1(); // Pad.cpp, all of them
void WeaponCheat2();
void WeaponCheat3();
void MoneyCheat();
void ArmourCheat();
void HealthCheat(uint8 message);
void WantedLevelUpCheat();
void WantedLevelDownCheat();
void SunnyWeatherCheat();
void ExtraSunnyWeatherCheat();
void CloudyWeatherCheat();
void RainyWeatherCheat();
void FoggyWeatherCheat();
void RhinoCheat();
void TrashmasterCheat();
void FastWeatherCheat();
void BlowUpCarsCheat();
void MayhemCheat();
void EverybodyAttacksPlayerCheat();
void WeaponsForAllCheat();
void FastTimeCheat();
void SlowTimeCheat();
void StrongGripCheat();
void SuicideCheat();
void TrafficLightsCheat();
void MadCarsCheat();
void BlackCarsCheat();
void PickUpChicksCheat();
void FannyMagnetCheat();
void GlassCarsCheat();

static void
FullHealth()
{
	HealthCheat(true);
}

static void
UpsideDown()
{
	gTopsyTurvyCheat = !gTopsyTurvyCheat;
	CHud::Instance()->SetHelpMessage(TheText.Get("CHEAT1"), true, false, true);
}

static const struct {
	const char *word;
	void (*cheat)();
} gCheats[] = {
	{ "THUGSTOOLS", WeaponCheat1 },
	{ "PROFESSIONALTOOLS", WeaponCheat2 },
	{ "NUTTERTOOLS", WeaponCheat3 },
	{ "PRECIOUSPROTECTION", ArmourCheat },
	{ "ASPIRINE", FullHealth },
	{ "YOUWONTTAKEMEALIVE", WantedLevelUpCheat },
	{ "LEAVEMEALONE", WantedLevelDownCheat },
	{ "APLEASANTDAY", SunnyWeatherCheat },
	{ "ALOVELYDAY", ExtraSunnyWeatherCheat },
	{ "ABITDRIEG", CloudyWeatherCheat },
	{ "CATSANDDOGS", RainyWeatherCheat },
	{ "CANTSEEATHING", FoggyWeatherCheat },
	{ "PANZER", RhinoCheat },
	{ "RUBBISHCAR", TrashmasterCheat },
	{ "LIFEISPASSINGMEBY", FastWeatherCheat },
	{ "BIGBANG", BlowUpCarsCheat },
	{ "FIGHTFIGHTFIGHT", MayhemCheat },
	{ "NOBODYLIKESME", EverybodyAttacksPlayerCheat },
	{ "OURGODGIVENRIGHTTOBEARARMS", WeaponsForAllCheat },
	{ "ONSPEED", FastTimeCheat },
	{ "BOOOOOORING", SlowTimeCheat },
	{ "GRIPISEVERYTHING", StrongGripCheat },
	{ "ICANTTAKEITANYMORE", SuicideCheat },
	{ "GREENLIGHT", TrafficLightsCheat },
	{ "MIAMITRAFFIC", MadCarsCheat },
	{ "IWANTITPAINTEDBLACK", BlackCarsCheat },
	{ "HOPINGIRL", PickUpChicksCheat },
	{ "FANNYMAGNET", FannyMagnetCheat },
	{ "IFIWEREARICHMAN", MoneyCheat },
	{ "GLASSCARS", GlassCarsCheat },
	{ "UPSIDEDOWN", UpsideDown },
};

void
ProcessTypedCheats()
{
	static char typed[32]; // the last letters
	char letters[16];
	const int32 num = SkelInputLetters(letters, sizeof(letters));
	if (CCutsceneMgr::Instance()->IsRunning() || FindPlayerPed() == nil)
		return;
	for (int32 i = 0; i < num; i++) {
		memmove(typed, typed + 1, sizeof(typed) - 2);
		typed[sizeof(typed) - 2] = letters[i];
		for (const auto &c : gCheats)
			if (strcmp(typed + sizeof(typed) - 1 - strlen(c.word), c.word) == 0) {
				typed[sizeof(typed) - 2] = ' ';
				c.cheat();
				break;
			}
	}
}
