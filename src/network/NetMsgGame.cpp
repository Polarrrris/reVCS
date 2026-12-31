// Messages of the network game (new in VCS, a remainder of the PSP version), only their registration (0x3CD8D0). In the
// original they stand in a file together with functions that nothing calls; those are not written here. Names ours
#include "netmessages.h"

static cNetMessageType gNetMsgPlayerKill("PLAYERKILL", 3);
static cNetMessageType gNetMsgGameState("GAMESTATE", 14);
static cNetMessageType gNetMsgHeartbeat("HEARTBEAT", 16);
static cNetMessageType gNetMsgTransfer("TRANSFER", 17);
