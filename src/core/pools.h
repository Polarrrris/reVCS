// Pools
#pragma once
#include "ptrlist.h"
#include "ped.h"
#include "vehicle.h"
#include "heli.h"
#include "object.h"
template<class T, class U = T> class CPool {
public:
	U *m_entries;  // 0x0
	uint8 *m_flags;  // 0x4
	int32 m_size;  // 0x8
	int32 m_allocPtr; // 0xC
	CPool(int32 size, const char *name);
	int GetId(int i) const { return m_flags[i] & 0x7F; }
	bool GetIsFree(int i) const { return m_flags[i] >> 7; }
	void SetId(int i, int id) { m_flags[i] = (m_flags[i] & 0x80) | (id & 0x7F); }
	void SetIsFree(int i, bool isFree)
	{
		if (isFree)
			m_flags[i] |= 0x80;
		else
			m_flags[i] &= ~0x80;
	}
	int32 GetSize() const { return m_size; }
	T *New();
	void ResetFlags(); // name ours
	T *New(int32 handle);
	void SetNotFreeAt(int32 handle);
	void Delete(T *entry);
	T *GetSlot(int i)
	{
		if (i < 0 || i >= m_size)
			return nil;
		if (m_flags[i] & 0x80)
			return nil;
		return (T *)&m_entries[i];
	}
	T *GetAt(int handle);
	int32 GetIndex(T *entry);
	int32 GetJustIndex(T *entry) { return (U *)entry - m_entries; }
	// name from Vice City; a real function in the original (0x104430 for objects, 0x32F238 for vehicles)
	int32 GetJustIndex_NoFreeAssert(T *entry);
	// name ours, new in VCS: a second function with the same code (0x4789E0 for dummies, 0x4789C0 for objects)
	int32 GetEntryIndex(T *entry);
	int32 GetNoOfUsedSpaces() const;
	int32 GetNoOfFreeSpaces() const; // 0x21EFB0 for the vehicle pool
	uint32 GetMaxEntrySize() const { return sizeof(U); }
};
template<class T, class U> int32
CPool<T, U>::GetNoOfFreeSpaces() const
{
	return m_size - GetNoOfUsedSpaces();
}
template<class T, class U> CPool<T, U>::CPool(int32 size, const char *name)
{
	m_entries = (U *)new uint8[sizeof(U) * size];
	// the original leaves the old content of the memory; some flags of peds have no first value
	PC_ONLY(memset(m_entries, 0, sizeof(U) * size);)
	m_flags = new uint8[size];
	m_size = size;
	m_allocPtr = -1;
	for (int i = 0; i < size; i++) {
		SetIsFree(i, true);
		SetId(i, 0);
	}
}
template<class T, class U> void
CPool<T, U>::ResetFlags()
{
	for (int i = 0; i < m_size; i++) {
		SetIsFree(i, true);
		SetId(i, 0);
	}
}
template<class T, class U> T *
CPool<T, U>::New()
{
	bool wrapped = false;
	do {
		if (++m_allocPtr == m_size) {
			if (wrapped)
				return nil;
			wrapped = true;
			m_allocPtr = 0;
		}
	} while (!GetIsFree(m_allocPtr));
	SetIsFree(m_allocPtr, false);
	SetId(m_allocPtr, GetId(m_allocPtr) + 1);
	PC_ONLY(memset((void *)&m_entries[m_allocPtr], 0, sizeof(U));) // nothing of the object that was here before
	return (T *)&m_entries[m_allocPtr];
}
template<class T, class U> T *
CPool<T, U>::New(int32 handle)
{
	T *entry = (T *)&m_entries[handle >> 8];
	SetNotFreeAt(handle);
	PC_ONLY(memset((void *)entry, 0, sizeof(U));)
	return entry;
}
template<class T, class U> void
CPool<T, U>::SetNotFreeAt(int32 handle)
{
	int idx = handle >> 8;
	SetIsFree(idx, false);
	SetId(idx, handle & 0x7F);
	m_allocPtr = 0;
	while (!GetIsFree(m_allocPtr)) // no test of the size, unlike Vice City (0x2240C8)
		m_allocPtr++;
}
template<class T, class U> void
CPool<T, U>::Delete(T *entry)
{
	int i = GetJustIndex(entry);
	SetIsFree(i, true);
	if (i < m_allocPtr)
		m_allocPtr = i;
}
template<class T, class U> T *
CPool<T, U>::GetAt(int handle)
{
	int i = handle >> 8;
	if (i < 0 || i >= m_size || m_flags[i] != (handle & 0xFF))
		return nil;
	return (T *)&m_entries[i];
}
template<class T, class U> int32
CPool<T, U>::GetIndex(T *entry)
{
	int i = GetJustIndex(entry);
	if ((uint32)i < (uint32)m_size)
		return (i << 8) | m_flags[i];
	return -1;
}
template<class T, class U> int32
CPool<T, U>::GetJustIndex_NoFreeAssert(T *entry)
{
	return (U *)entry - m_entries;
}
template<class T, class U> int32
CPool<T, U>::GetEntryIndex(T *entry)
{
	return (U *)entry - m_entries;
}
template<class T, class U> int32
CPool<T, U>::GetNoOfUsedSpaces() const
{
	int n = 0;
	for (int i = 0; i < m_size; i++)
		if (!GetIsFree(i))
			n++;
	return n;
}

#include "audioscriptobject.h"
typedef CPool<CPtrNode> CCPtrNodePool;
typedef CPool<CPed, CPlayerPed> CPedPool; // 0xD20
// element size 0x8C0; CHeli is the largest vehicle we know (0x8B4, rounded 0x8C0)
typedef CPool<CVehicle, CHeli> CVehiclePool;
typedef CPool<CObject, CCutsceneObject> CObjectPool; // 0x220
class CEmpireObject; // empire.h; files that use the pool include that too
// new, 0x487AA8: 20 entries of 0x160 bytes ("Empire", 0x288190); script handles have the flag 0x800000 (0x17E838)
typedef CPool<CEmpireObject> CEmpirePool;
typedef CPool<cAudioScriptObject> CAudioScriptObjectPool;

class CPools {
public: // declared in this order at 0x487A8C
	static CCPtrNodePool *ms_pPtrNodePool;
	static CPool<CEntryInfoNode> *ms_pEntryInfoNodePool;
	static CPedPool *ms_pPedPool;
	static CVehiclePool *ms_pVehiclePool;
	static CPool<CBuilding> *ms_pBuildingPool;
	static CPool<CTreadable> *ms_pTreadablePool;
	static CObjectPool *ms_pObjectPool;
	static CEmpirePool *ms_pEmpirePool; // 0x487AA8
	static CPool<CDummy> *ms_pDummyPool;
	static CAudioScriptObjectPool *ms_pAudioScriptObjectPool;
	static CCPtrNodePool *GetPtrNodePool() { return ms_pPtrNodePool; }
	static CPedPool *GetPedPool() { return ms_pPedPool; }
	static CVehiclePool *GetVehiclePool() { return ms_pVehiclePool; }
	static CObjectPool *GetObjectPool() { return ms_pObjectPool; }
	static CPool<CBuilding> *GetBuildingPool() { return ms_pBuildingPool; }
	static CPool<CTreadable> *GetTreadablePool() { return ms_pTreadablePool; }
	static CPool<CDummy> *GetDummyPool() { return ms_pDummyPool; }
	static void Initialise();
	static void CheckPoolsEmpty();
	static int32 GetPedRef(CPed *ped);
	static CPed *GetPed(int32 handle);
	static int32 GetVehicleRef(CVehicle *vehicle);
	static CVehicle *GetVehicle(int32 handle);
	static int32 GetObjectRef(CObject *object);
	static CObject *GetObject(int32 handle);
	static void MakeSureSlotInObjectPoolIsEmpty(int32 slot);
	static CAudioScriptObjectPool *GetAudioScriptObjectPool() { return ms_pAudioScriptObjectPool; }
};
