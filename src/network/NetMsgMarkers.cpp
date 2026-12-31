// Messages of the network game (new in VCS, a remainder of the PSP version), only their registration (0x331660). In the
// original they stand in a file together with functions that nothing calls; those are not written here. Names ours
#include "netmessages.h"

static cNetMessageType gNetMsgSet3dMarker("SET_3D_MARKER", 44);
static cNetMessageType gNetMsgRemove3dMarker("REMOVE_3D_MARKER", 45);
