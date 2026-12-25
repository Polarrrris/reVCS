// Who fights against a ped; only the player lets one ped at a time in. New in VCS (0x1865D8 to 0x1869DC), names ours
#pragma once
class CEntity;
class cFightAttackers { public:	// vtable 0x48FC80
	virtual ~cFightAttackers() {}
	virtual void Add(CEntity *entity) = 0;	// 0x0C
	virtual bool Has(CEntity *entity) = 0;	// 0x10
	virtual void Force(CEntity *entity) = 0;	// 0x14, takes the first place
	virtual void Update() = 0;	// 0x18
	virtual void SetOwner(CEntity *owner) = 0;	// 0x1C
};
class cNoFightAttackers : public cFightAttackers { public:	// size 4, vtable 0x48FC30, of every ped but the player: anybody may fight
	cNoFightAttackers();	// 0x186970
	virtual ~cNoFightAttackers();	// 0x186988
	virtual void Add(CEntity *entity);	// 0x1869B8
	virtual bool Has(CEntity *entity);
	virtual void Force(CEntity *entity);
	virtual void Update();
	virtual void SetOwner(CEntity *owner);
};
class cPlayerFightAttackers : public cFightAttackers { public:	// size 0xC, vtable 0x48FC58
	enum { NUM_ATTACKERS = 1 };
	CEntity *m_attackers[NUM_ATTACKERS];	// 0x4
	CEntity *m_owner;	// 0x8
	cPlayerFightAttackers();	// 0x1865D8
	virtual ~cPlayerFightAttackers();	// 0x186610
	virtual void Add(CEntity *entity);	// 0x1866A8
	virtual bool Has(CEntity *entity);	// 0x186640
	virtual void Force(CEntity *entity);	// 0x186770
	virtual void Update();	// 0x1867F8
	virtual void SetOwner(CEntity *owner);	// 0x1868E0
	void Set(int32 i, CEntity *entity);	// 0x1868E8
	CEntity *Get(int32 i);	// 0x186960
};
