// The buildings of the empires (the player's businesses), new in VCS: manager 0x48F050, objects of ENTITY_TYPE_5 out of
// the pool "Empire". Empire.cpp (0x2E3568 to 0x2E564C, between Explosion and Streaming) and EmpireObject.cpp (0x17EE68
// to 0x17EFA4). All names ours except "Empire" (string in the code) and the names of the models
#pragma once
#include "singleton.h"
#include "stl.h"
#include "physical.h"
#include "rgba.h"
class CVector2D;
// from the names of the models: eb_prot, eb_loan, eb_pros, eb_drug, eb_smug, eb_rob
enum {
	EMPIRE_BUSINESS_NONE,
	EMPIRE_BUSINESS_PROTECTION,
	EMPIRE_BUSINESS_LOANS,
	EMPIRE_BUSINESS_PROSTITUTION,
	EMPIRE_BUSINESS_DRUGS,
	EMPIRE_BUSINESS_SMUGGLING,
	EMPIRE_BUSINESS_ROBBERY,
	NUM_EMPIRE_BUSINESSES
};
enum { EMPIRE_SITE_UNDER_ATTACK = 3, EMPIRE_SITE_NO_BUSINESS = 5 }; // sEmpireSite::m_state
enum { NUM_EMPIRE_SIZES = 3, NUM_EMPIRE_OWNERS = 9 };
class CEmpireObject : public CPhysical {
public: // size 0x160
	CEmpireObject(); // 0x17EE68
	virtual ~CEmpireObject(); // 0x17EEB8
	static void *operator new(size_t size); // 0x17EF10
	static void operator delete(void *p); // 0x17EF38
	virtual bool CanBeDeleted() { return false; } // vtable 0x70 (0x473DC0), name as in CObject
};
bool IsEntity5PointerValid(CEntity *entity); // 0x17EF60, name ours: pool of the empire buildings (0x487AA8)
struct sEmpireSite { // 0x50 bytes, one property on the map
	int32 m_owner; // 0x00, gang, -1: nobody; index of cEmpireManager::m_gang
	int32 m_business; // 0x04
	int32 m_size; // 0x08, 1 to 3
	int32 m_condition; // 0x0C, condition of the building, m_size + 1 at most (GetHealth)
	int32 m_state; // 0x10; 3: under attack, 5: no business
	int32 m_model; // 0x14, model that is wanted now, -1: none
	bool4 m_bLod; // 0x18, m_model is the one for the distance
	uint32 m_bDamaged; // 0x1C
	float m_heading; // 0x20, in radians
	CVector m_pos; // 0x30
	bool4 m_bBuildingIsLod; // 0x40
	CEmpireObject *m_pBuilding; // 0x44
	CEmpireObject *m_pConstruction; // 0x48, model "eb_cons_a", stands there too while there is no business
	sEmpireSite(); // 0x2E4B88
	~sEmpireSite(); // 0x2E4BD0
	float GetHealth(); // 0x2E4C20, 0 to 1
	CRGBA GetColour(); // 0x2E4CB8
	// 0x2E4D38, returns the square of the distance to the camera
	float UpdateModel(const int32 (*models)[2 * NUM_EMPIRE_SIZES], const int32 (*lodModels)[NUM_EMPIRE_SIZES]);
	void UpdateBuilding(); // 0x2E4EF0
	void RemoveBuilding(); // 0x2E5250
	void UpdateConstruction(int32 model); // 0x2E52A8
	void RemoveConstruction(); // 0x2E55D0
	CPhysical *GetBuilding(); // 0x2E5628: the object, if it has the model that is wanted
};
namespace _STL {
template<> struct __type_traits<sEmpireSite> {
	typedef __false_type is_trivial;
};
}
class cEmpireManager : public base::cSingleton<cEmpireManager> {
public: // size 0x150
	int32 m_numSites; // 0x0C
	_STL::vector<sEmpireSite> m_sites; // 0x10
	int32 m_models[NUM_EMPIRE_BUSINESSES][2 * NUM_EMPIRE_SIZES]; // 0x20, the second half: damaged
	int32 m_lodModels[NUM_EMPIRE_BUSINESSES][NUM_EMPIRE_SIZES]; // 0xC8
	// 0x11C, the construction site; the objects of all other models are drawn after the other entities (CRenderer)
	int32 m_modelIndices[1];
	CRGBA m_colours[NUM_EMPIRE_OWNERS]; // 0x120
	uint8 m_gang[NUM_EMPIRE_OWNERS]; // 0x144, gang of each owner, 9: the player
	cEmpireManager(); // 0x2E3568
	virtual ~cEmpireManager(); // 0x2E4278
	void RemoveAllBuildings(); // 0x2E43C8
	// 0x2E4428, Update: chooses and requests the models, puts up and removes the buildings; called by the scripts after
	// each change, after death and arrest and at the end of a failed mission
	void UpdateSites();
	int32 AddSite(const CVector &pos, float heading); // 0x2E45A8
	// 0x2E4A60, rotation as a quaternion about the z axis
	int32 AddSite(const CVector &pos, float x, float y, float z, float w);
	sEmpireSite *GetSite(int32 i); // 0x2E4AC8
	int32 FindSite(const CVector2D *pos); // 0x2E4AE0, -1: none
	// 0x120: the script writes colours there (command 486)
	void SetOwnerColour(int32 owner, const CRGBA &colour) { m_colours[owner] = colour; }
};
extern bool4 gbEmpiresEnabled; // 488060, name ours
