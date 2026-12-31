// Messages of the network game (new in VCS, a remainder of the PSP version), only their registration (0x128D38). In the
// original they stand in a file together with functions that nothing calls; those are not written here. Names ours
#include "netmessages.h"

static cNetMessageType gNetMsgSetPlayerBlipVisibleState("SETPLAYERBLIPVISIBLESTATE", 48);
static cNetMessageType gNetMsgPlayerRespawn("PLAYER_RESPAWN", 49);
