// The messages of the network game (0x328978 to 0x328A1F, new in VCS, a remainder of the PSP version). Only the one
// that the pickups use
#include "netmessages.h"

const char *gNetMessageNames[66]; // 0x72A590, other files with messages of their own fill it too
// 0x6EE218
cNetMessageType gNetMsgSyncPeerGroup(61, "SYNC_PEER_GROUP");
cNetMessageType gNetMsgPlayRemoteSound(15, "PLAYREMOTESOUND");
cNetMessageType gNetMsgSetTeamScore(6, "SETTEAMSCORE");
cNetMessageType gNetMsgSendMpGameEvent(7, "SENDMPGAMEEVENT");
cNetMessageType gNetMsgForcePedFromVehicle(8, "FORCEPEDFROMVEHICLE");
cNetMessageType gNetMsgSetVehicleEmergencyBrakeState(9, "SETVEHICLEEMERGENCYBRAKESTATE");
cNetMessageType gNetMsgSetCarLockedState(10, "SETCARLOCKEDSTATE");
cNetMessageType gNetMsgRepairCar(11, "REPAIRCAR");
cNetMessageType gNetMsgDeleteVehicle(13, "DELETEVEHICLE");
cNetMessageType gNetMsgSetTyresNoBurst(12, "SETTYRESNOBURST");
cNetMessageType gNetMsgGameTime(19, "GAMETIME");
cNetMessageType gNetMsgTargetPlayer(20, "TARGETPLAYER");
cNetMessageType gNetMsgKickPlayer(4, "KICKPLAYER");
cNetMessageType gNetMsgAckEntityCreate(60, "ACK_ENTITY_CREATE");
cNetMessageType gNetMsgDebugBreak(62, "DEBUGBREAK");
cNetMessageType gNetMsgVehicleImpact(58, "VEHICLEIMPACT");
cNetMessageType gNetMsgSetVehiclePosition(57, "MSG_SET_VEHICLE_POSITION");
cNetMessageType gNetMsgBlowUpVehicle(63, "MSG_BLOWUP_VEHICLE");
cNetMessageType gNetMsgSetVehicleHealth(56, "SET_VEHICLE_HEATH");
cNetMessageType gNetMsgSpawnCarDebris(55, "SPAWNCARDEBRIS");
cNetMessageType gNetMsgSetVehicleInfiniteMass(26, "SETVEHICLEINFINITEMASS");
cNetMessageType gNetMsgCreateLuaObject(64, "MSG_CREATELUAOBJECT");
cNetMessageType gNetMsgServerReadyToGo(65, "MSG_SERVER_READY_TO_GO");

void
SendNetVehicleMessage(const tNetVehicleMessage &, int32, const tNetTime &, bool)
{
}
