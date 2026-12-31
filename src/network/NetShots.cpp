// The messages of the network game about shots and hits (0x2BF588, new in VCS, a remainder of the PSP version). CWeapon
// and CPed::FightHitPed fill them in, the functions that would send and read them are not in the game any more. All
// names ours
#include "tostring.h"
#include "notext.h"
#include "formats.h"
#include "netmessages.h"
#include "stl.h"

// 0x51E1F0
cNetMessageType gNetMsgFightHitPed("FIGHTHITPED", 27);
cNetMessageType gNetMsgShotPed("SHOTPED", 28);
cNetMessageType gNetMsgFireInstantHit("FIREINSTANTHIT", 29);
cNetMessageType gNetMsgFireSniper("FIRESNIPER", 30);
cNetMessageType gNetMsgFireShotgun("FIRESHOTGUN", 31);
cNetMessageType gNetMsgFireProjectile("FIREPROJECTILE", 32);
cNetMessageType gNetMsgUseDetonator("USEDETONATOR", 33);
cNetMessageType gNetMsgFireAreaEffect("FIREAREAEFFECT", 34);
cNetMessageType gNetMsgShotPedFromCar("SHOTPEDFROMCAR", 35);
cNetMessageType gNetMsgFireInstantHitCar("FIREINSTANTHITCAR", 36);
cNetMessageType gNetMsgKillPlayerPed("KILLPLAYERPED", 37);
cNetMessageType gNetMsgShotVehicle("SHOTVEHICLE", 38);
cNetMessageType gNetMsgMelee("MELEE", 39);
cNetMessageType gNetMsgPlayerBeenHit("PLAYERBEENHIT", 40);
_STL::vector<int32> gNetShots; // 0x51E260, always empty, the type of its elements is not known
