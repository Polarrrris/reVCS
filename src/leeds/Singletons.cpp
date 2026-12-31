// CreateInstance of the classes that exist once (0x46FE00 to 0x475FA0). In the original a template in the header, made
// in the first file that uses it; here once for all classes that have a header. The PC program has the template in
// singleton.h
#include "singleton.h"
#include "animation.h"
#include "palette.h"
#include "empire.h"
#include "empirehud.h"
#include "hud.h"
#include "radar.h"
#include "cutscenemgr.h"
#include "multiplayer.h"
#ifndef LCS_PC
#include "netlua.h"
namespace base {
template<class T> void
cSingleton<T>::CreateInstance()
{
	mspInstance = new T;
	cResidentList::Instance()->Add(mspInstance);
}
template void cSingleton<CAnimManager>::CreateInstance(); // 0x46FE00
template void cSingleton<cColourPalette>::CreateInstance(); // 0x46FF70
template void cSingleton<cEmpireManager>::CreateInstance(); // 0x46FFB8
template void cSingleton<cEmpireHud>::CreateInstance();  // 0x470CB0
template void cSingleton<CHud>::CreateInstance();  // 0x470CF8
template void cSingleton<CRadar>::CreateInstance();  // 0x471A48
template void cSingleton<CCutsceneMgr>::CreateInstance(); // 0x472CF8
template void cSingleton<cLuaRunner>::CreateInstance(); // 0x473B68
template void cSingleton<cMultiplayer>::CreateInstance(); // 0x473BC0
}
#endif
