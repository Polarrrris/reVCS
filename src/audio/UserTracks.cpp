// cUserTracks (0x473E30, 0x473EA0): only the object is left in VCS, see usertracks.h
#include "usertracks.h"

namespace base {
template<> cUserTracks *cSingleton<cUserTracks>::mspInstance = nil;	// 48fcb0
template<> void cSingleton<cUserTracks>::CreateInstance()
{
	mspInstance = new cUserTracks;
	cResidentList::Instance()->Add(mspInstance);
}
}
