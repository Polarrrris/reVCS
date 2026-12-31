// base::cStringT, the string class of the new code (LCS). Member names ours
#pragma once
#include "heap.h"
extern "C" int memcmp(const void *a, const void *b, size_t n);
namespace base {
template<class T> class cStringT {
public:
	uint32 m_length; // 0x0
	T *m_data; // 0x4, in the main heap, a multiple of 32 bytes
	static const T msEmptyString[1];
	cStringT()
	{
		m_length = 0;
		m_data = (T *)msEmptyString;
	}
	cStringT(const T *s, uint32 length) { Init(s, length); }
	cStringT(const T *s) { Init(s, strlen(s)); } // CommandAddEmpireHudTextElementWithNumbers
	cStringT(const cStringT &s) { Init(s.m_data, s.m_length); }
	cStringT(const T *a, uint32 lengthA, const T *b, uint32 lengthB); // 0x474188, joins two
	~cStringT()
	{
		if (m_data != msEmptyString)
			cMainMemoryManager::Instance()->Free(m_data);
	}
	void Init(const T *s, uint32 length); // 0x46F8C0, for the constructors; name ours
	void SetImpl(const T *s, uint32 length); // 0x46FE48
	void operator=(const cStringT &s) { SetImpl(s.m_data, s.m_length); }
	bool operator==(const cStringT &s) const
	{
		return m_length == s.m_length && memcmp(m_data, s.m_data, m_length) == 0;
	}
	bool operator!=(const cStringT &s) const { return !(*this == s); }
	T *begin() { return m_data; }
	T *end() { return m_data + m_length; }
	const T *begin() const { return m_data; }
	const T *end() const { return m_data + m_length; }
	void resize(uint32 length, T fill); // 0x46F958
	void operator=(const T *s) { SetImpl(s, s ? strlen(s) : 0); }
	void operator+=(const T *s); // 0x470D40
	void operator+=(const cStringT &s); // 0x477490
	static uint32 GetSize(uint32 length) { return (length + 33) & ~31; }
};
template<class T> inline cStringT<T>
operator+(const T *a, const cStringT<T> &b)
{
	return cStringT<T>(a, strlen(a), b.m_data, b.m_length);
}
template<class T> void
cStringT<T>::operator+=(const cStringT &s)
{
	uint32 length = m_length + s.m_length;
	if (m_data != msEmptyString) {
		if (cMainMemoryManager::Instance()->GetUsableSize(m_data) < length + 1)
			m_data = (T *)cMainMemoryManager::Instance()->Reallocate(m_data, (length + 32) & ~31, true);
	} else {
		m_data = (T *)cMainMemoryManager::Instance()->Allocate(GetSize(length));
		*m_data = 0;
	}
	memcpy(m_data + m_length, s.m_data, s.m_length + 1);
	m_length += s.m_length;
}
template<class T> void
cStringT<T>::resize(uint32 length, T fill)
{
	if (m_data != msEmptyString) {
		if (cMainMemoryManager::Instance()->GetUsableSize(m_data) < length + 1)
			m_data = (T *)cMainMemoryManager::Instance()->Reallocate(m_data, (length + 32) & ~31, true);
	} else {
		m_data = (T *)cMainMemoryManager::Instance()->Allocate(GetSize(length));
		*m_data = 0;
	}
	if (m_length < length)
		memset(m_data + m_length, fill, length - m_length);
	m_length = length;
	m_data[length] = 0;
}
template<class T> void
cStringT<T>::Init(const T *s, uint32 length)
{
	m_length = length;
	if (length == 0)
		m_data = (T *)msEmptyString;
	else {
		m_data = (T *)cMainMemoryManager::Instance()->Allocate(GetSize(length));
		memcpy(m_data, s, m_length);
		m_data[m_length] = 0;
	}
}

template<class T> void
cStringT<T>::SetImpl(const T *s, uint32 length)
{
	if (length != 0) {
		if (m_data != msEmptyString) {
			if (cMainMemoryManager::Instance()->GetUsableSize(m_data) < length + 1)
				m_data = (T *)cMainMemoryManager::Instance()->Reallocate(m_data, (length + 32) & ~31, true);
		} else {
			m_data = (T *)cMainMemoryManager::Instance()->Allocate(GetSize(length));
			m_data[0] = 0;
		}
		memcpy(m_data, s, length + 1); // the zero as well
		m_length = length;
	} else if (m_data != msEmptyString) {
		cMainMemoryManager::Instance()->Free(m_data);
		m_data = (T *)msEmptyString;
		m_length = 0;
	}
}

template<class T>
cStringT<T>::cStringT(const T *a, uint32 lengthA, const T *b, uint32 lengthB)
{
	uint32 length = lengthA + lengthB;
	m_length = length;
	if (length == 0)
		m_data = (T *)msEmptyString;
	else {
		m_data = (T *)cMainMemoryManager::Instance()->Allocate(GetSize(length));
		memcpy(m_data, a, lengthA);
		memcpy(m_data + lengthA, b, lengthB);
		m_data[m_length] = 0;
	}
}

template<class T> void
cStringT<T>::operator+=(const T *s)
{
	uint32 add = strlen(s);
	uint32 length = m_length + add;
	if (m_data != msEmptyString) {
		if (cMainMemoryManager::Instance()->GetUsableSize(m_data) < length + 1)
			m_data = (T *)cMainMemoryManager::Instance()->Reallocate(m_data, (length + 32) & ~31, true);
	} else {
		m_data = (T *)cMainMemoryManager::Instance()->Allocate(GetSize(length));
		m_data[0] = 0;
	}
	memcpy(m_data + m_length, s, add + 1); // the zero as well
	m_length += add;
}
template<class T> const T cStringT<T>::msEmptyString[1] = { 0 };
}
