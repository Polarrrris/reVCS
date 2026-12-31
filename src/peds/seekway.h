// CSeekWay: is the straight way between two targets of a ped free, see SeekWay.cpp. Names ours
#pragma once
#include "seektarget.h"

class CSeekWay : public sSeekWayHit {
public: // size 0x80 ok, the straight way between two targets
	CSeekTarget *m_from; // 0x50
	CSeekTarget *m_to; // 0x54
	float m_distance; // 0x58
	CVector m_dir;  // 0x60, in the plane
	float m_radius;  // 0x70
	uint32 bUpdateDir : 1; // 0x74
	uint32 bUpdateHit : 1;
	uint32 bUnk74_2 : 1; // both ends are given
	uint32 bUnk74_3 : 1; // the radius is given

	CSeekWay()
	{
		m_from = NULL;
		m_to = NULL;
		m_radius = 0.0f;
		bUnk74_2 = false;
		bUnk74_3 = false;
		SetMoved();
	}
	void SetRadius(float radius)
	{
		m_radius = radius;
		bUnk74_3 = true;
	}
	CSeekWay(float radius)
	{
		m_from = NULL;
		m_to = NULL;
		m_radius = radius;
		bUnk74_2 = false;
		bUnk74_3 = true;
		SetMoved();
	}
	// the order of the inline functions matters: one that is defined later is called
	void SetTo(CSeekTarget *to)
	{
		if (m_to != to) {
			SetMoved();
			m_to = to;
		}
		bUnk74_2 = false;
	}
	void SetEnds(CSeekTarget *from, CSeekTarget *to)
	{
		SetFrom(from);
		SetTo(to);
		bUnk74_2 = true;
	}
	void GoToNext()
	{
		SetFrom(m_to);
		SetTo(m_to->GetNext());
	}
	void SetFrom(CSeekTarget *from)
	{
		if (m_from != from) {
			SetMoved();
			m_from = from;
		}
		bUnk74_2 = false;
	} // 0x472790
	void SetMoved()
	{
		bUpdateDir = true;
		bUpdateHit = true;
	} // 0x4727F0
	sSeekWayHit *GetHit() { return GetHit(m_radius); }
	sSeekWayHit *GetHit(float width); // 0x396BC0
	float GetDistance(); // 0x396E00
	const CVector &GetDir(); // 0x396E60
	void UpdateDir(); // 0x3977A8
	// the kinds of targets
	bool TestShortcut(bool test, CSeekWay *shortcut); // 0x3978C8
	bool ProcessChanged(CPedSeek *seek); // 0x397A38
	void CopyResults(CSeekWay *other); // 0x397C40
	void RemoveTo(CPedSeek *seek); // 0x397D08
	bool RemoveUntil(CPedSeek *seek, CSeekTarget *target); // 0x397DF0
	bool IsSamePlace(CPedSeek *seek, CSeekTarget *target); // 0x397E58
	CSeekTarget *InsertNode(uint16 node); // 0x397F90, these three do nothing
	CSeekTarget *InsertPoint(const CVector &pos); // 0x397F98
	CSeekTarget *InsertEntity(CEntity *entity); // 0x397FA0
	bool AddSecondEntity(CPedSeek *seek); // 0x398018
	bool AddTargetAtHit(CPedSeek *seek); // 0x398108
	bool AddNodes(CPedSeek *seek, bool evenBlocked, int32 *goOn, float nearDot, float farDot); // 0x3987F0
	bool FindWayTo(CPedSeek *seek); // 0x398C28
	bool ProcessNew(CPedSeek *seek); // 0x398D68
	bool RemoveLoops(CPedSeek *seek); // 0x398DF0
	bool ProcessTargets(CPedSeek *seek); // 0x398F30
	void SetFromAndNext(CSeekTarget *from); // 0x398FA0
	void PassTo(CPedSeek *seek); // 0x399268
	CVector GetSide(); // 0x3991E0
};
