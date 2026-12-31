// CWeaponModelInfo (0x333868-0x3339f0)
#include "formats.h"
#include "modelinfo.h"
#include "animblend.h"
#include "chunkclassinfo.h"

static CWeaponModelInfo sInstance; // for the address of the virtual table in relocatable chunks
static base::cRelocatableChunkClassInfo sClassInfo("CWeaponModelInfo", &sInstance, 0x28);

int32
CWeaponModelInfo::GetWeaponInfo()
{
	return m_weaponId;
}

void
CWeaponModelInfo::SetAnimFile(const char *file)
{
	if (strcasecmp(file, "null") == 0)
		return;
	m_animFileName = new char[strlen(file) + 1];
	strcpy(m_animFileName, file);
}

void
CWeaponModelInfo::ConvertAnimFileIndex()
{
	if (m_animFileIndex != -1) {
		int32 index = CAnimManager::Instance()->GetAnimationBlockIndex(m_animFileName);
		delete[] m_animFileName;
		m_animFileIndex = index;
	}
}
