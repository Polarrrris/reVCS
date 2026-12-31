// Messages of the network game (new in VCS, a remainder of the PSP version), only their registration (0x2DB328). In the
// original they stand in a file together with functions that nothing calls; those are not written here. Names ours
#include "netmessages.h"

static cNetMessageType gNetMsgEnableRoads("ENABLEROADS", 46);
static cNetMessageType gNetMsgDeleteVehiclesInArea("DELETE_VEHICLES_IN_AREA", 47);
