// The waypoints of the Lua scripts (0x3590A8 to 0x359B2F, new in VCS, a remainder of the PSP version). Only the
// constructor is written
#include "netmessages.h"
#include "netped.h"

cNetWaypoints::cNetWaypoints() : m_nextId(0), unk_24(1) {}

// messages of the network game, only registered; names ours
static cNetMessageType gNetMsgSetWaypoint("SETWAYPOINT", 52);
static cNetMessageType gNetMsgClearWaypoint("CLEARWAYPOINT", 53);
static cNetMessageType gNetMsgHitWaypoint("HITWAYPOINT", 54);
