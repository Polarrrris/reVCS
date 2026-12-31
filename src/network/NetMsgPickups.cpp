// Messages of the network game (new in VCS, a remainder of the PSP version), only their registration (0x30C230). In the
// original they stand in a file together with functions that nothing calls; those are not written here. Names ours
#include "netmessages.h"

static cNetMessageType gNetMsgPickupCollected("PICKUPCOLLECTED", 23);
static cNetMessageType gNetMsgPickupRequest("PICKUPREQUEST", 24);
static cNetMessageType gNetMsgPowerupCollected("POWERUPCOLLECTED", 25);
