// The buildings of the empires on the map (new in VCS): 30 sites, for each the model of its business, size and
// condition, one building for the distance and the construction site while there is no business. No name of the
// original is known
#include "formats.h"
#include "empire.h"
#include "modelinfo.h"
#include "streaming.h"
#include "world.h"
#include "camera.h"

bool4 gbEmpiresEnabled = BOOL4(false); // 488060

static const char *EmpireModelNames[NUM_EMPIRE_BUSINESSES][2 * NUM_EMPIRE_SIZES] = {
	// 488068
	{ "", "", "", "", "", "" },
	{ "eb_prot_1_a", "eb_prot_2_a", "eb_prot_3_a", "eb_prot_1_b", "eb_prot_2_b", "eb_prot_3_b" },
	{ "eb_loan_1_a", "eb_loan_2_a", "eb_loan_3_a", "eb_loan_1_b", "eb_loan_2_b", "eb_loan_3_b" },
	{ "eb_pros_1_a", "eb_pros_2_a", "eb_pros_3_a", "eb_pros_1_b", "eb_pros_2_b", "eb_pros_3_b" },
	{ "eb_drug_1_a", "eb_drug_2_a", "eb_drug_3_a", "eb_drug_1_b", "eb_drug_2_b", "eb_drug_3_b" },
	{ "eb_smug_1_a", "eb_smug_2_a", "eb_smug_3_a", "eb_smug_1_b", "eb_smug_2_b", "eb_smug_3_b" },
	{ "eb_rob_1_a", "eb_rob_2_a", "eb_rob_3_a", "eb_rob_1_b", "eb_rob_2_b", "eb_rob_3_b" },
};
char gConstructionSiteModel[] = "eb_cons_a"; // 0x488110, name ours
static const char *EmpireLodModelNames[NUM_EMPIRE_BUSINESSES][NUM_EMPIRE_SIZES] = {
	// 488120
	{ "", "", "" },
	{ "eb_prot_1_c", "eb_prot_2_c", "eb_prot_3_c" },
	{ "eb_loan_1_c", "eb_loan_2_c", "eb_loan_3_c" },
	{ "eb_pros_1_c", "eb_pros_2_c", "eb_pros_3_c" },
	{ "eb_drug_1_c", "eb_drug_2_c", "eb_drug_3_c" },
	{ "eb_smug_1_c", "eb_smug_2_c", "eb_smug_3_c" },
	{ "eb_rob_1_c", "eb_rob_2_c", "eb_rob_3_c" },
};

// 2e3568
cEmpireManager::cEmpireManager() : m_numSites(0)
{
	for (int32 i = 0; i < NUM_EMPIRE_BUSINESSES; i++) {
		for (int32 j = 0; j < 2 * NUM_EMPIRE_SIZES; j++) {
			m_models[i][j] = -1;
			if (i > 0 && CModelInfo::GetModelInfo(EmpireModelNames[i][j], &m_models[i][j])) {
				// the damaged building has the collision of the other one
				if (j >= NUM_EMPIRE_SIZES && j < 2 * NUM_EMPIRE_SIZES)
					CModelInfo::GetModelInfo(m_models[i][j])
						->SetColModel(CModelInfo::GetModelInfo(m_models[i][j - NUM_EMPIRE_SIZES])->GetColModel());
			}
		}
	}
	for (int32 i = 0; i < NUM_EMPIRE_BUSINESSES; i++) {
		for (int32 j = 0; j < NUM_EMPIRE_SIZES; j++) {
			m_lodModels[i][j] = -1;
			if (i > 0 && CModelInfo::GetModelInfo(EmpireLodModelNames[i][j], &m_lodModels[i][j]))
				CStreaming::RequestModel(m_lodModels[i][j], STREAMFLAGS_DEPENDENCY | STREAMFLAGS_DONT_REMOVE, "Empire");
		}
	}
	m_modelIndices[0] = -1;
	CModelInfo::GetModelInfo(gConstructionSiteModel, &m_modelIndices[0]);

	AddSite(CVector(-933.378f, -1102.33f, 13.828f), 0.0f, 0.0f, -1.0f, 7.54979e-08f);
	AddSite(CVector(-1208.717f, -649.096f, 10.711f), 0.0f, 0.0f, -0.74865276f, 0.6629624f);
	AddSite(CVector(-928.958f, -686.543f, 10.203f), 0.0f, 0.0f, -0.99904823f, -0.0436193f);
	AddSite(CVector(-964.1091f, -539.9916f, 9.94972f), 0.0f, 0.0f, 0.66473484f, -0.7470794f);
	AddSite(CVector(-1151.629f, -271.011f, 10.317f), 0.0f, 0.0f, -0.026672715f, 0.9996442f);
	AddSite(CVector(-886.722f, -221.042f, 10.033f), 0.0f, 0.0f, -0.6972686f, 0.7168099f);
	AddSite(CVector(-1201.893f, -103.447f, 10.406f), 0.0f, 0.0f, -0.70710677f, 0.70710677f);
	AddSite(CVector(-962.183f, 194.504f, 8.703f), -0.103236236f);
	AddSite(CVector(-704.53986f, 616.39984f, 10.050712f), 0.0f, 0.0f, -0.6665662f, 0.74544585f);
	AddSite(CVector(-420.46335f, 868.5092f, 10.031246f), 0.0f, 0.0f, 0.8323686f, -0.55422246f);
	AddSite(CVector(-973.636f, 1036.165f, 10.045f), 0.0f, 0.0f, 0.70710677f, 0.70710677f);
	AddSite(CVector(-657.551f, 1091.237f, 10.061f), 0.0f, 0.0f, 0.70710677f, -0.70710677f);
	AddSite(CVector(-648.043f, 1491.709f, 10.921f), 0.0f, 0.0f, 0.70710677f, -0.70710677f);
	AddSite(CVector(-397.808f, 1400.653f, 10.031002f), 0.0f, 0.0f, -0.70710677f, 0.70710677f);
	AddSite(CVector(481.36618f, 1308.9282f, 16.556904f), -0.1375145f);
	AddSite(CVector(256.23114f, 1079.427f, 13.6053705f), 0.0f, 0.0f, -0.8418146f, 0.5397667f);
	AddSite(CVector(288.56015f, 899.85095f, 10.299273f), 0.0f, 0.0f, -0.65360755f, 0.7568336f);
	AddSite(CVector(499.56616f, 627.3086f, 10.022356f), 0.0f, 0.0f, 0.70710677f, 0.70710677f);
	AddSite(CVector(410.41766f, 386.9382f, 10.61027f), 0.0f, 0.0f, -0.5911673f, 0.80654895f);
	AddSite(CVector(373.4987f, 209.88283f, 10.023271f), 0.0f, 0.0f, -0.6806487f, 0.73261f);
	AddSite(CVector(283.807f, -100.27542f, 10.301615f), 0.0f, 0.0f, -0.5331859f, 0.8459981f);
	AddSite(CVector(299.34595f, -294.5813f, 10.936626f), 0.0f, 0.0f, -0.7069383f, 0.7072752f);
	AddSite(CVector(463.86102f, 30.3729f, 10.066585f), 0.0f, 0.0f, -0.7069383f, 0.7072752f);
	AddSite(CVector(345.53162f, -431.5744f, 9.116376f), 0.0f, 0.0f, -0.36967877f, 0.92915964f);
	AddSite(CVector(273.63977f, -899.60944f, 9.164425f), 0.0f, 0.0f, 0.84880257f, -0.52870995f);
	AddSite(CVector(203.81607f, -685.91223f, 9.465624f), -0.2101f);
	AddSite(CVector(-36.812054f, -977.5374f, 10.22464f), 0.0f, 0.0f, 0.0f, 1.0f);
	AddSite(CVector(56.627453f, -1108.9247f, 9.423301f), 0.0f, 0.0f, -0.70710677f, 0.70710677f);
	AddSite(CVector(-65.17493f, -1380.8033f, 9.421162f), 0.0f, 0.0f, -0.6755902f, 0.7372773f);
	AddSite(CVector(201.7105f, -1210.1691f, 9.401939f), 4.612f);

	for (int32 i = 0; i < NUM_EMPIRE_OWNERS; i++) {
		m_colours[i] = CRGBA(255, 255, 255, 255);
		m_gang[i] = 0;
	}
	gbEmpiresEnabled = false;
}

// 2e4278
cEmpireManager::~cEmpireManager() { RemoveAllBuildings(); }

// 2e43c8
void
cEmpireManager::RemoveAllBuildings()
{
	for (int32 i = 0; i < m_numSites; i++)
		m_sites[i].RemoveBuilding();
}

// 2e4428
void
cEmpireManager::UpdateSites()
{
	int32 waiting[16];
	int32 numWaiting = 0;
	int32 nearest = -1;
	float nearestDist = 1000000.0f;

	for (int32 i = 0; i < m_numSites; i++) {
		float dist = m_sites[i].UpdateModel(m_models, m_lodModels);
		m_sites[i].UpdateBuilding();
		m_sites[i].UpdateConstruction(m_modelIndices[0]);
		if (m_sites[i].m_model >= 0 && !CStreaming::HasModelLoaded(m_sites[i].m_model)) {
			if (dist < nearestDist) {
				nearestDist = dist;
				nearest = m_sites[i].m_model;
			}
			if (numWaiting < 16)
				waiting[numWaiting++] = m_sites[i].m_model;
		}
	}

	if (nearest >= 0)
		CStreaming::RequestModel(nearest, STREAMFLAGS_PRIORITY | STREAMFLAGS_DEPENDENCY, "Empire");
	for (int32 i = 0; i < numWaiting; i++)
		//! @bug waiting[i] != nearest was meant
		if (!waiting[i] == nearest)
			CStreaming::RemoveModel(waiting[i]);
}

// 2e45a8
int32
cEmpireManager::AddSite(const CVector &pos, float heading)
{
	sEmpireSite site;
	CVector *sitePos = &site.m_pos;
	*sitePos = CVector(pos);
	site.m_heading = heading;
	if (pos.x == 0.0f && pos.y == 0.0f)
		site.m_business = -1;
	m_sites.push_back(site);
	return m_numSites++;
}

// 2e4a60
int32
cEmpireManager::AddSite(const CVector &pos, float x, float y, float z, float w)
{
	return AddSite(pos, 2.0f * Acos(w));
}

// 2e4ac8
sEmpireSite *
cEmpireManager::GetSite(int32 i)
{
	//! @bug reads outside of the table for a job that was started without a site
	PC_ONLY(static sEmpireSite none; if (i < 0 || i >= m_numSites) return &none;)
	return &m_sites[i];
}

// 2e4ae0
int32
cEmpireManager::FindSite(const CVector2D *pos)
{
	for (int32 i = 0; i < m_numSites; i++) {
		CVector2D sitePos(GetSite(i)->m_pos);
		if (sitePos == *pos)
			return i;
	}
	return -1;
}

// 2e4b88
sEmpireSite::sEmpireSite()
	: m_owner(-1), m_business(EMPIRE_BUSINESS_NONE), m_size(1), m_condition(-1), m_state(-1), m_model(-1),
	  m_bDamaged(false), m_heading(0.0f), m_pos(0.0f, 0.0f, 0.0f), m_pBuilding(nil), m_pConstruction(nil)
{
}

// 2e4bd0
sEmpireSite::~sEmpireSite()
{
	RemoveBuilding();
	RemoveConstruction();
}

// 2e4c20
float
sEmpireSite::GetHealth()
{
	switch (m_size) {
	case 1: return m_condition / 2.0f;
	case 2: return m_condition / 3.0f;
	case 3: return m_condition / 4.0f;
	}
	return 0.0f;
}

// 2e4cb8
CRGBA
sEmpireSite::GetColour()
{
	if (m_owner == -1)
		return CRGBA(140, 255, 140, 255);
	return cEmpireManager::Instance()->m_colours[m_owner];
}

// 2e4d38
float
sEmpireSite::UpdateModel(const int32 (*models)[2 * NUM_EMPIRE_SIZES], const int32 (*lodModels)[NUM_EMPIRE_SIZES])
{
	CVector camPos = TheCamera.GetPosition();
	if (m_pos.x == 0.0f && m_pos.y == 0.0f)
		return 1000000.0f;

	CVector dist = camPos - m_pos;
	dist.z = 0.0f;
	float distSqr = dist.MagnitudeSqr();
	if (distSqr > SQR(400.0f)) {
		if (m_model >= 0 && !CStreaming::HasModelLoaded(m_model))
			CStreaming::RemoveModel(m_model);
		m_model = -1;
		return distSqr;
	}
	if (m_size > 0 && m_business >= 0) {
		int32 i = m_size - 1;
		if (Abs(dist.x) > 200.0f || Abs(camPos.y - m_pos.y) > 200.0f) {
			m_model = lodModels[m_business][i];
			m_bLod = true;
		} else {
			if (m_bDamaged)
				i = m_size + NUM_EMPIRE_SIZES - 1;
			m_model = models[m_business][i];
			m_bLod = false;
		}
	}
	return distSqr;
}

// 2e4ef0
void
sEmpireSite::UpdateBuilding()
{
	if (m_model < 0) {
		RemoveBuilding();
		return;
	}
	if (m_pBuilding && m_pBuilding->GetModelIndex() != m_model &&
		(!m_bBuildingIsLod || CStreaming::HasModelLoaded(m_model)))
		RemoveBuilding();

	if (CStreaming::HasModelLoaded(m_model)) {
		if (m_pBuilding == nil) {
			m_pBuilding = new CEmpireObject;
			if (m_pBuilding) {
				m_bBuildingIsLod = m_bLod;
				m_pBuilding->SetModelIndex(m_model);
				m_pBuilding->SetPosition(m_pos);
				m_pBuilding->SetOrientation(0.0f, 0.0f, m_heading);
				if (m_pBuilding->m_attachment)
					m_pBuilding->UpdateRW();
				m_pBuilding->UpdateRslNode();
				m_pBuilding->SetIsStatic(true);
				m_pBuilding->m_phy_flagA08 = true;
				((CSimpleModelInfo *)CModelInfo::GetModelInfo(m_model))->m_flags |= 0x8000;
				CWorld::Add(m_pBuilding);
			}
		}
	} else if (m_bLod)
		CStreaming::RequestModel(
			m_model, STREAMFLAGS_PRIORITY | STREAMFLAGS_DEPENDENCY | STREAMFLAGS_DONT_REMOVE, "Empire");
}

// 2e5250
void
sEmpireSite::RemoveBuilding()
{
	if (m_pBuilding) {
		CWorld::Remove(m_pBuilding);
		delete m_pBuilding;
		m_pBuilding = nil;
	}
}

// 2e52a8
void
sEmpireSite::UpdateConstruction(int32 model)
{
	if (model < 0)
		return;
	if (m_state != EMPIRE_SITE_NO_BUSINESS || m_model == -1) {
		RemoveConstruction();
		return;
	}
	CStreaming::RequestModel(model, STREAMFLAGS_PRIORITY | STREAMFLAGS_DEPENDENCY, "Empire");
	if (CStreaming::HasModelLoaded(model) && m_pConstruction == nil) {
		m_pConstruction = new CEmpireObject;
		if (m_pConstruction) {
			m_pConstruction->SetModelIndex(model);
			m_pConstruction->SetPosition(m_pos);
			m_pConstruction->SetOrientation(0.0f, 0.0f, m_heading);
			if (m_pConstruction->m_attachment)
				m_pConstruction->UpdateRW();
			m_pConstruction->UpdateRslNode();
			m_pConstruction->SetIsStatic(true);
			m_pConstruction->m_phy_flagA08 = true;
			((CSimpleModelInfo *)CModelInfo::GetModelInfo(model))->m_flags |= 0x8000;
			CWorld::Add(m_pConstruction);
		}
	}
}

// 2e55d0
void
sEmpireSite::RemoveConstruction()
{
	if (m_pConstruction) {
		CWorld::Remove(m_pConstruction);
		delete m_pConstruction;
		m_pConstruction = nil;
	}
}

// 2e5628
CPhysical *
sEmpireSite::GetBuilding()
{
	if (m_pBuilding && m_model != m_pBuilding->GetModelIndex())
		return nil;
	return m_pBuilding;
}
