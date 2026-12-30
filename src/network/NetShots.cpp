// The messages of the network game about shots and hits (0x2BF588, new in VCS, a remainder of the PSP version). CWeapon
// and CPed::FightHitPed fill them in, the functions that would send and read them are not in the game any more. All
// names ours
#include "netmessages.h"
#include "stl.h"

// 0x51E1F0
cNetMessageType gNetMsgFightHitPed(27, "FIGHTHITPED");
cNetMessageType gNetMsgShotPed(28, "SHOTPED");
cNetMessageType gNetMsgFireInstantHit(29, "FIREINSTANTHIT");
cNetMessageType gNetMsgFireSniper(30, "FIRESNIPER");
cNetMessageType gNetMsgFireShotgun(31, "FIRESHOTGUN");
cNetMessageType gNetMsgFireProjectile(32, "FIREPROJECTILE");
cNetMessageType gNetMsgUseDetonator(33, "USEDETONATOR");
cNetMessageType gNetMsgFireAreaEffect(34, "FIREAREAEFFECT");
cNetMessageType gNetMsgShotPedFromCar(35, "SHOTPEDFROMCAR");
cNetMessageType gNetMsgFireInstantHitCar(36, "FIREINSTANTHITCAR");
cNetMessageType gNetMsgKillPlayerPed(37, "KILLPLAYERPED");
cNetMessageType gNetMsgShotVehicle(38, "SHOTVEHICLE");
cNetMessageType gNetMsgMelee(39, "MELEE");
cNetMessageType gNetMsgPlayerBeenHit(40, "PLAYERBEENHIT");
_STL::vector<int32> gNetShots; // 0x51E260, always empty, the type of its elements is not known
