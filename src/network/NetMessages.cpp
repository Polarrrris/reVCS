// The messages of the network game (0x328978 to 0x328A1F, new in VCS, a remainder of the PSP version). Only the one
// that the pickups use
#include "netmessages.h"

const char *gNetMessageNames[66]; // 0x72A590, other files with messages of their own fill it too
// 0x6EE218
static cNetMessageType gNetMsgSyncPeerGroup("SYNC_PEER_GROUP", 61);
static cNetMessageType gNetMsgPlayRemoteSound("PLAYREMOTESOUND", 15);
static cNetMessageType gNetMsgSetTeamScore("SETTEAMSCORE", 6);
static cNetMessageType gNetMsgSendMpGameEvent("SENDMPGAMEEVENT", 7);
static cNetMessageType gNetMsgForcePedFromVehicle("FORCEPEDFROMVEHICLE", 8);
static cNetMessageType gNetMsgSetVehicleEmergencyBrakeState("SETVEHICLEEMERGENCYBRAKESTATE", 9);
static cNetMessageType gNetMsgSetCarLockedState("SETCARLOCKEDSTATE", 10);
cNetMessageType gNetMsgRepairCar("REPAIRCAR", 11);
static cNetMessageType gNetMsgDeleteVehicle("DELETEVEHICLE", 13);
static cNetMessageType gNetMsgSetTyresNoBurst("SETTYRESNOBURST", 12);
static cNetMessageType gNetMsgGameTime("GAMETIME", 19);
static cNetMessageType gNetMsgTargetPlayer("TARGETPLAYER", 20);
static cNetMessageType gNetMsgKickPlayer("KICKPLAYER", 4);
static cNetMessageType gNetMsgAckEntityCreate("ACK_ENTITY_CREATE", 60);
static cNetMessageType gNetMsgDebugBreak("DEBUGBREAK", 62);
cNetMessageType gNetMsgVehicleImpact("VEHICLEIMPACT", 58);
static cNetMessageType gNetMsgSetVehiclePosition("MSG_SET_VEHICLE_POSITION", 57);
static cNetMessageType gNetMsgBlowUpVehicle("MSG_BLOWUP_VEHICLE", 63);
static cNetMessageType gNetMsgSetVehicleHealth("SET_VEHICLE_HEATH", 56);
static cNetMessageType gNetMsgSpawnCarDebris("SPAWNCARDEBRIS", 55);
static cNetMessageType gNetMsgSetVehicleInfiniteMass("SETVEHICLEINFINITEMASS", 26);
static cNetMessageType gNetMsgCreateLuaObject("MSG_CREATELUAOBJECT", 64);
static cNetMessageType gNetMsgServerReadyToGo("MSG_SERVER_READY_TO_GO", 65);

void
SendNetVehicleMessage(const tNetVehicleMessage &, int32, const tNetTime &, bool)
{
}
