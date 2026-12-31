// The messages of the network game (0x328978 to 0x328CD7, new in VCS, a remainder of the PSP version). Only the one
// that the pickups use
#include "tostring.h"
#include "notext.h"
#include "formats.h"
#include "tinyxml.h"
#include "netmessages.h"

const char *cNetMessageType::ms_names[66]; // 0x72A590, other files with messages of their own fill it too
// 0x6EE218
static cNetMessageType gNetMsgSyncPeerGroup("SYNC_PEER_GROUP", 61);
cNetMessageType gNetMsgPlayRemoteSound("PLAYREMOTESOUND", 15);
cNetMessageType gNetMsgSetTeamScore("SETTEAMSCORE", 6);
cNetMessageType gNetMsgSendMpGameEvent("SENDMPGAMEEVENT", 7);
cNetMessageType gNetMsgForcePedFromVehicle("FORCEPEDFROMVEHICLE", 8);
cNetMessageType gNetMsgSetVehicleEmergencyBrakeState("SETVEHICLEEMERGENCYBRAKESTATE", 9);
cNetMessageType gNetMsgSetCarLockedState("SETCARLOCKEDSTATE", 10);
cNetMessageType gNetMsgRepairCar("REPAIRCAR", 11);
cNetMessageType gNetMsgDeleteVehicle("DELETEVEHICLE", 13);
cNetMessageType gNetMsgSetTyresNoBurst("SETTYRESNOBURST", 12);
static cNetMessageType gNetMsgGameTime("GAMETIME", 19);
static cNetMessageType gNetMsgTargetPlayer("TARGETPLAYER", 20);
static cNetMessageType gNetMsgKickPlayer("KICKPLAYER", 4);
cNetMessageType gNetMsgAckEntityCreate("ACK_ENTITY_CREATE", 60);
static cNetMessageType gNetMsgDebugBreak("DEBUGBREAK", 62);
cNetMessageType gNetMsgVehicleImpact("VEHICLEIMPACT", 58);
cNetMessageType gNetMsgSetVehiclePosition("MSG_SET_VEHICLE_POSITION", 57);
cNetMessageType gNetMsgBlowUpVehicle("MSG_BLOWUP_VEHICLE", 63);
cNetMessageType gNetMsgSetVehicleHealth("SET_VEHICLE_HEATH", 56);
static cNetMessageType gNetMsgSpawnCarDebris("SPAWNCARDEBRIS", 55);
static cNetMessageType gNetMsgSetVehicleInfiniteMass("SETVEHICLEINFINITEMASS", 26);
static cNetMessageType gNetMsgCreateLuaObject("MSG_CREATELUAOBJECT", 64);
static cNetMessageType gNetMsgServerReadyToGo("MSG_SERVER_READY_TO_GO", 65);

void
SendNetMessage(const tNetMpGameEventMessage &message, int32, const tNetTime &, bool)
{
	gNetGame.m_events->Push(message.GetEvent());
}

void
ProcessSetVehicleEmergencyBrakeState(const tNetVehicleValueMessage &, int32, const tNetTime &, bool)
{
}

void
ProcessSetCarLockedState(const tNetVehicleValueMessage &, int32, const tNetTime &, bool)
{
}

void
SendNetVehicleMessage(const tNetVehicleMessage &, int32, const tNetTime &, bool)
{
}

void
ProcessDeleteVehicle(const tNetVehicleMessage &, int32, const tNetTime &, bool)
{
}

void
ProcessSetTyresNoBurst(const tNetVehicleValueMessage &, int32, const tNetTime &, bool)
{
}

void
ProcessSetVehicleHealth(const tNetVehicleHealthMessage &, int32, const tNetTime &, bool)
{
}

void
ProcessSetVehiclePosition(const tNetVehiclePositionMessage &message, int32, const tNetTime &, bool)
{
	CVector pos = message.m_pos;
}

void
ProcessBlowUpVehicle(const tNetVehicleValueMessage &, int32, const tNetTime &, bool)
{
}
