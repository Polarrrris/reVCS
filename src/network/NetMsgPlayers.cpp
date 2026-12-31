// Messages of the network game (new in VCS, a remainder of the PSP version), only their registration (0x2DFC10). In the
// original they stand in a file together with functions that nothing calls; those are not written here. Names ours
#include "netmessages.h"

static cNetMessageType gNetMsgPlayerControl("PLAYERCONTROL", 41);
static cNetMessageType gNetMsgSetPosition("SETPOSITION", 42);
static cNetMessageType gNetMsgSetHeading("SETHEADING", 43);
