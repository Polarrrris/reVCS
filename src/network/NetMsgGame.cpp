// Messages of the network game (new in VCS, a remainder of the PSP version), only their registration (0x3CD8D0).
// Nothing is left of the functions that sent and received them. Names ours
#include "tostring.h"
#include "notext.h"
#include "formats.h"
#include "tinyxml.h"
#include "netmessages.h"

static cNetMessageType gNetMsgPlayerKill("PLAYERKILL", 3);
cNetMessageType gNetMsgGameState("GAMESTATE", 14);
static cNetMessageType gNetMsgHeartbeat("HEARTBEAT", 16);
static cNetMessageType gNetMsgTransfer("TRANSFER", 17);
