#include "handling.h"

// VCS keeps the finished handling data in the level file and a pointer to it in the model info of each vehicle.
// The code of the manager (conversion of units, access by number, ModifyHandlingValue) no longer exists; the pointer is
// set by LoadResourceImage and never read.
class CTempColModels;
CTempColModels *gpTempColModels = nil;
cHandlingDataMgr *pmod_HandlingManager; // 0x48A118
