// CPlaceName, CCurrentVehicle and CUserDisplay, one after the other in the executable. Names after Vice City
#include "onscreentimer.h"
#include "hud.h"
#include "text.h"
#include "zones.h"
#include "world.h"
#include "ped.h"
#include "vehicle.h"
#include "modelinfo.h"
#include "playerinfo.h"
class CGameLogic {
public:
	static CVehicle *pShortCutTaxi;
}; // a header of its own is being written elsewhere

#define PLAYERINFO CWorld::Players[CWorld::PlayerInFocus]

CPlaceName::CPlaceName() { Init(); }

void
CPlaceName::Init()
{
	m_pZone = nil;
	m_pZone2 = nil;
	m_nAdditionalTimer = 0;
}

void
CPlaceName::Process()
{
	CVector pos;
	pos = PLAYERINFO.GetPos();
	CZone *navigZone = gpTheZones->FindSmallestNavigationZoneForPosition(&pos, false, true);
	CZone *defaultZone = gpTheZones->FindSmallestNavigationZoneForPosition(&pos, true, false);
	if (navigZone == nil)
		m_pZone = nil;
	if (defaultZone == nil)
		m_pZone2 = nil;
	if (navigZone != m_pZone) {
		m_pZone = navigZone;
		m_nAdditionalTimer = 250;
	} else if (defaultZone != m_pZone2 && navigZone == nil) {
		m_pZone2 = defaultZone;
		m_nAdditionalTimer = 250;
	} else if (navigZone == nil && defaultZone == nil) {
		m_nAdditionalTimer = 0;
		m_pZone = nil;
		m_pZone2 = nil;
	} else if (m_nAdditionalTimer != 0)
		m_nAdditionalTimer--;
	Display();
}

void
CPlaceName::ProcessAfterFrontEndShutDown()
{
	CHud::Instance()->m_ZoneState = 0;
	CHud::Instance()->m_pLastZoneName = nil;
	m_nAdditionalTimer = 250;
}

void
CPlaceName::Display()
{
	uint16 *text;
	if (CHud::Instance()->GetScriptZoneName()) { // a name that the script has set
		CHud::Instance()->SetZoneName((uint16 *)CHud::Instance()->GetScriptZoneName());
		return;
	}
	if (m_pZone != nil)
		text = m_pZone->GetTranslatedName();
	else if (m_pZone2 != nil)
		text = m_pZone2->GetTranslatedName();
	CHud::Instance()->SetZoneName(text);
}

CCurrentVehicle::CCurrentVehicle() { Init(); }

void
CCurrentVehicle::Init()
{
	m_pCurrentVehicle = nil;
}

void
CCurrentVehicle::Process()
{
	CPlayerInfo *info = &PLAYERINFO;
	if (info->m_pPed->InVehicle())
		m_pCurrentVehicle = info->m_pPed->m_pMyVehicle;
	else
		m_pCurrentVehicle = nil;
	Display();
}

void
CCurrentVehicle::Display()
{
	if (m_pCurrentVehicle != nil && m_pCurrentVehicle != CGameLogic::pShortCutTaxi) {
		const char *name =
			((CVehicleModelInfo *)CModelInfo::GetModelInfo(m_pCurrentVehicle->GetModelIndex()))->m_gameName;
		uint16 *text = TheText.Get(name);
		CHud::Instance()->SetVehicleName(text);
	} else
		CHud::Instance()->SetVehicleName(nil);
}

void
CUserDisplay::Init()
{
	PlaceName.Init();
	OnscnTimer.Init();
	Pager.Init();
	CurrentVehicle.Init();
}

void
CUserDisplay::Process()
{
	PlaceName.Process();
	OnscnTimer.Process();
	Pager.Process();
	CurrentVehicle.Process();
}

// Data that is declared elsewhere; values from the original executable (pc/data.py)
CPlaceName CUserDisplay::PlaceName; // 0x42AA38
COnscreenTimer CUserDisplay::OnscnTimer; // 0x42AA48
CPager CUserDisplay::Pager; // 0x664F28
CCurrentVehicle CUserDisplay::CurrentVehicle; // 0x3D9898
