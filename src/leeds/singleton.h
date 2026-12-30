// Objects that exist once (new in LCS). They are kept in a list (cResidentList, 0x330030: singletons of the world, the
// drawing and the user tracks)
#pragma once
#include "types.h"
namespace base {
class cResident {
public:
	uint32 unk_0;
	cResident *next;
	virtual ~cResident() {}
}; // name ours
	// functions: names ours
template<class T> class cSingleton : public cResident {
public:
	virtual ~cSingleton() { mspInstance = nil; }
	static T *mspInstance;
	static void CreateInstance();
	static T *Instance()
	{
		if (mspInstance == nil)
			CreateInstance();
		return mspInstance;
	}
};
}
struct sResidentQueue { // name ours
	uint32 unk_0;
	base::cResident *first, *last;
	sResidentQueue()
	{
		first = nil;
		last = nil;
	}
	void Add(base::cResident *p)
	{
		p->next = first;
		if (first == nil)
			last = p;
		first = p;
	}
};
class cResidentList {
public: // 0x10 bytes
	uint32 unk_0;
	sResidentQueue list;
	static cResidentList *mspInstance; // 0x3D8990
	static cResidentList *Instance(); // 330030
	void Add(base::cResident *p); // 330070, the tables call it OS_HasVibrator
};
// the PS2 program has these for every class; the files that do it in their own way have a specialisation, declared here
PC_ONLY(class cPreferences; class cUmdReadQueue; class cDeviceManager; class CMattRenderer; class cUserTracks;
	class cWorldStream; namespace base {
		template<class T> T *cSingleton<T>::mspInstance = nil;
		template<class T> void cSingleton<T>::CreateInstance()
		{
			mspInstance = new T;
			cResidentList::Instance()->Add(mspInstance);
		}
		template<> void cSingleton<cPreferences>::CreateInstance();
		template<> cUmdReadQueue *cSingleton<cUmdReadQueue>::mspInstance;
		template<> void cSingleton<cUmdReadQueue>::CreateInstance();
		template<> cDeviceManager *cSingleton<cDeviceManager>::mspInstance;
		template<> void cSingleton<cDeviceManager>::CreateInstance();
		template<> CMattRenderer *cSingleton<CMattRenderer>::mspInstance;
		template<> void cSingleton<CMattRenderer>::CreateInstance();
		template<> cUserTracks *cSingleton<cUserTracks>::mspInstance;
		template<> void cSingleton<cUserTracks>::CreateInstance();
		template<> cWorldStream *cSingleton<cWorldStream>::mspInstance;
		template<> void cSingleton<cWorldStream>::CreateInstance();
	})
