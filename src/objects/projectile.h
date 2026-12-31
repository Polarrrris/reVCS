// CProjectile
#pragma once
#include "object.h"
class CProjectile : public CObject {
public: // size 0x1F4
	int32 m_bNoExplosion; // 0x1F0, third argument of the constructor (a bool), name ours
	CProjectile(int32 model, bool unk = false);
	virtual ~CProjectile();
	// vtable 0x14, name ours, 0x478A08; the only class with a function of its own here
	virtual bool IsProjectile() { return true; }
};
