// Messages of the network game (new in VCS, a remainder of the PSP version), only their registration (0x1E8060). In the
// original they stand in a file together with functions that nothing calls; those are not written here. Names ours
#include "netmessages.h"

static cNetMessageType gNetMsgSetFixedCamera("SETFIXEDCAMERA", 21);
static cNetMessageType gNetMsgRestoreCamera("RESTORECAMERA", 22);
