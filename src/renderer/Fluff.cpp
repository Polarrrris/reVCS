// Fluff.cpp: things that turn (fans, radar, light beam, blimp), scrolling signs, trails and banners of planes
#include "formats.h"
#include "fluff.h"
#include "camera.h"
#include "clock.h"
#include "coronas.h"
#include "general.h"
#include "modelindices.h"
#include "pointlights.h"
#include "render.h"
#include "scriptpath.h"
#include "statlines.h"
#include "stats.h"
#include "timecycle.h"
#include "timer.h"
#include "weather.h"
#include "world.h"
extern "C" size_t strlen(const char *s);
#include "cranes.h"
#include "escalator.h"
#include "object.h"
#include "pools.h"
#include "streaming.h"
#include "worldstream.h"
extern RslTexture *gpRubbishTexture[4];
static float maxUpdateDists[6] = { 100.0f, 1500.0f, 400.0f, 100.0f, 2000.0f, 1500.0f };
int32 gScrollBarConcertState = 0; // 0x487048, set by the script command 1263, name ours
extern bool gbHidePlaneTrails;  // 0x48A678, Plane.cpp

enum { SCROLL_HYMAN_MEMORIAL }; // name ours, the only type

// clang-format off
uint8 ScrollCharSet[59 * 5] = {
	0x00, 0x00, 0x00, 0x00, 0x00, // ' '
	0x00, 0x00, 0x1D, 0x00, 0x00, // '!'
	0x00, 0x00, 0x00, 0x00, 0x00, // '"'
	0x0A, 0x1F, 0x0A, 0x1F, 0x0A, // '#'
	0x00, 0x09, 0x1F, 0x12, 0x00, // '$'
	0x18, 0x18, 0x00, 0x03, 0x03, // '%'
	0x00, 0x00, 0x00, 0x00, 0x00, // '&'
	0x00, 0x00, 0x00, 0x00, 0x00, // '''
	0x01, 0x02, 0x04, 0x08, 0x10, // '('
	0x00, 0x00, 0x18, 0x00, 0x00, // ')'
	0x15, 0x04, 0x1F, 0x04, 0x15, // '*'
	0x00, 0x04, 0x0E, 0x04, 0x00, // '+'
	0x00, 0x00, 0x03, 0x00, 0x00, // ','
	0x00, 0x04, 0x04, 0x04, 0x00, // '-'
	0x00, 0x00, 0x01, 0x00, 0x00, // '.'
	0x00, 0x00, 0x00, 0x00, 0x00, // '/'
	0x0E, 0x11, 0x11, 0x11, 0x0E, // '0'
	0x01, 0x09, 0x1F, 0x01, 0x01, // '1'
	0x03, 0x15, 0x15, 0x15, 0x09, // '2'
	0x11, 0x11, 0x15, 0x15, 0x0A, // '3'
	0x02, 0x06, 0x0A, 0x1F, 0x02, // '4'
	0x1D, 0x15, 0x15, 0x15, 0x12, // '5'
	0x0E, 0x15, 0x15, 0x15, 0x12, // '6'
	0x18, 0x10, 0x13, 0x14, 0x18, // '7'
	0x0A, 0x15, 0x15, 0x15, 0x0A, // '8'
	0x08, 0x15, 0x15, 0x15, 0x0E, // '9'
	0x00, 0x00, 0x0A, 0x00, 0x00, // ':'
	0x18, 0x18, 0x00, 0x03, 0x03, // ';'
	0x04, 0x08, 0x1F, 0x08, 0x04, // '<'
	0x00, 0x0A, 0x0A, 0x0A, 0x00, // '='
	0x04, 0x02, 0x1F, 0x02, 0x04, // '>'
	0x10, 0x10, 0x15, 0x14, 0x1D, // '?'
	0x00, 0x1C, 0x14, 0x1C, 0x00, // '@'
	0x0F, 0x12, 0x12, 0x12, 0x0F, // 'A'
	0x1F, 0x15, 0x15, 0x15, 0x0A, // 'B'
	0x0E, 0x11, 0x11, 0x11, 0x0A, // 'C'
	0x1F, 0x11, 0x11, 0x11, 0x0E, // 'D'
	0x1F, 0x15, 0x15, 0x11, 0x11, // 'E'
	0x1F, 0x14, 0x14, 0x10, 0x10, // 'F'
	0x0E, 0x11, 0x15, 0x15, 0x06, // 'G'
	0x1F, 0x04, 0x04, 0x04, 0x1F, // 'H'
	0x11, 0x11, 0x1F, 0x11, 0x11, // 'I'
	0x02, 0x01, 0x01, 0x01, 0x1E, // 'J'
	0x1F, 0x04, 0x0C, 0x12, 0x01, // 'K'
	0x1F, 0x01, 0x01, 0x01, 0x01, // 'L'
	0x1F, 0x08, 0x06, 0x08, 0x1F, // 'M'
	0x1F, 0x08, 0x04, 0x02, 0x1F, // 'N'
	0x0E, 0x11, 0x11, 0x11, 0x0E, // 'O'
	0x1F, 0x12, 0x12, 0x12, 0x0C, // 'P'
	0x0C, 0x12, 0x12, 0x13, 0x0D, // 'Q'
	0x1F, 0x14, 0x14, 0x16, 0x09, // 'R'
	0x09, 0x15, 0x15, 0x15, 0x02, // 'S'
	0x10, 0x10, 0x1F, 0x10, 0x10, // 'T'
	0x1E, 0x01, 0x01, 0x01, 0x1E, // 'U'
	0x1C, 0x02, 0x01, 0x02, 0x1C, // 'V'
	0x1E, 0x01, 0x06, 0x01, 0x1E, // 'W'
	0x11, 0x0A, 0x04, 0x0A, 0x11, // 'X'
	0x18, 0x04, 0x03, 0x04, 0x18, // 'Y'
	0x11, 0x13, 0x15, 0x19, 0x11, // 'Z'
};
char String_Time[] = "THE TIME IS 12:34    ";
char String_DigitalClock[] = "12:34"; // name as in Vice City; not used
static char EmptyMessage[] = ". ";
// clang-format on

uint16 CMovingThings::Num;
CMovingThing CMovingThings::aMovingThings[NUMMOVINGTHINGS];
CMovingThing CMovingThings::StartCloseList;
CMovingThing CMovingThings::EndCloseList;
CScrollBar aScrollBars[1];
CPlaneTrail CPlaneTrails::aArray[6];
CPlaneBanner CPlaneBanners::aArray[5];

void
CMovingThings::Init()
{
	StartCloseList.m_pNext = &EndCloseList;
	StartCloseList.m_pPrev = nil;
	EndCloseList.m_pNext = nil;
	EndCloseList.m_pPrev = &StartCloseList;

	CPlaneTrails::Init();
	CPlaneBanners::Init();
	CPointLights::Init();

	Num = 0;
	for (int32 i = 0; i < NUMMOVINGTHINGS; i++) {
		aMovingThings[i].m_nType = 0;
		aMovingThings[i].m_farAway = 0;
	}

	for (int32 i = 0; i < NUMSECTORS_X; i++)
		for (int32 j = 0; j < NUMSECTORS_Y; j++)
			for (CPtrNode *node = CWorld::GetSector(j, i)->m_lists[ENTITYLIST_BUILDINGS].first; node; node = node->next)
				PossiblyAddThisEntity((CEntity *)node->item);

	for (int32 i = 0; i < 4; i++) {
		CPtrNode *node = CWorld::ms_bigBuildingsList[i].first;
		while (node) {
			CEntity *ent = (CEntity *)node->item;
			node = node->next;
			PossiblyAddThisEntity(ent);
		}
	}

	aScrollBars[0].Init(CVector(-1069.209f, 1320.126f, 19.448f), CVector(-1069.209f, 1342.299f, 23.212f),
		SCROLL_HYMAN_MEMORIAL, 128, 255, 0, 0.3f);
}

void
CMovingThings::PossiblyAddThisEntity(CEntity *ent)
{
	if (ent->GetModelIndex() == gpModelIndices->MI_LIGHTBEAM)
		RegisterOne(ent, 5);
	else if (ent->GetModelIndex() == gpModelIndices->MI_AIRPORTRADAR)
		RegisterOne(ent, 2);
	else if (ent->GetModelIndex() == gpModelIndices->MI_MALLFAN ||
		ent->GetModelIndex() == gpModelIndices->MI_HOTELFAN_NIGHT ||
		ent->GetModelIndex() == gpModelIndices->MI_HOTELFAN_DAY ||
		ent->GetModelIndex() == gpModelIndices->MI_HOTROOMFAN)
		RegisterOne(ent, 3);
}

void
CMovingThings::Shutdown()
{
	CEscalators::Shutdown();
	for (int32 i = 0; i < 1; i++)
		aScrollBars[i].SetVisibility(false);
}

void
CMovingThings::RegisterOne(CEntity *ent, uint16 type)
{
	if (Num < NUMMOVINGTHINGS) {
		aMovingThings[Num].m_pEntity = ent;
		aMovingThings[Num].m_nType = type;
		aMovingThings[Num].m_farAway = 0;
		aMovingThings[Num].m_nIndex = 0;
		for (int32 i = 0; i < Num; i++)
			if (aMovingThings[i].m_nType == type)
				aMovingThings[Num].m_nIndex++;
		aMovingThings[Num].m_vecPosn = ent->GetPosition();
		aMovingThings[Num].AddToList(&StartCloseList);
		Num++;
	}
}

void
CMovingThings::Update()
{
	CPlaneBanners::Update();
	CPlaneTrails::Update();
	CEscalators::Update();

	int16 i;
	int32 block = (uint16)CTimer::GetFrameCounter() % 8; // frames to process all of them
	for (i = (block * NUMMOVINGTHINGS) / 8; i < ((block + 1) * NUMMOVINGTHINGS) / 8; i++)
		if (aMovingThings[i].m_farAway == 1)
			aMovingThings[i].Update();
	for (i = 0; i < Num; i++)
		if (aMovingThings[i].m_farAway == 0)
			aMovingThings[i].Update();

	for (int32 j = 0; j < 1; j++)
		if (aScrollBars[j].IsVisible() || (j + CTimer::GetFrameCounter()) % 8 == 0)
			aScrollBars[j].Update();
}

void
CMovingThings::Render()
{
	for (uint32 i = 0; i < 1; i++)
		if (aScrollBars[i].IsVisible())
			aScrollBars[i].Render();
	CPlaneTrails::Render();
	CPlaneBanners::Render();
	CCranes::RenderCables();
}

// name ours
static inline bool
IsNear2D(const CMatrix &a, const CMatrix &b, float dist)
{
	return Abs(a.px - b.px) < dist && Abs(a.py - b.py) < dist;
}

// Parts of the level that the level renderer draws. Names ours
static inline void
SetAnimatedMatrix(cWorldStream &stream, int32 i, const CMatrix &matrix)
{
	stream.m_animated[i].changed = 1;
	stream.m_animated[i].original = matrix;
}
#define UPDATE_ANIMATED(i) \
	if (WorldStream.m_animated[i].active) \
		SetAnimatedMatrix(WorldStream, i, m_pEntity->GetMatrix());

void
CMovingThing::Update()
{
	float angle, c, s;

	switch (m_nType) {
	case 1: {
		angle = (CTimer::GetTimeInMilliseconds() % 0x4000) * (TWOPI / 0x4000);
		c = Cos(angle);
		s = Sin(angle);
		m_pEntity->rx = -s;
		m_pEntity->ry = c;
		m_pEntity->rz = 0.0f;
		m_pEntity->fx = 0.0f;
		m_pEntity->fy = 0.0f;
		m_pEntity->fz = 1.0f;
		m_pEntity->ux = c;
		m_pEntity->uy = s;
		m_pEntity->uz = 0.0f;
		if (CClock::GetHours() > 19 || CClock::GetHours() < 5) {
			if (IsNear2D(TheCamera, *m_pEntity, 600.0f)) {
				CVector delta = m_pEntity->GetPosition() - TheCamera.GetPosition();
				delta *= 1.0f / delta.Magnitude();
				float dot = DotProduct(delta, CVector(-s, c, 0.0f));
				if (dot < -0.92f) {
					CVector coors = m_pEntity->GetPosition() - 10.0f * delta;
					CCoronas::RegisterCorona(43, 128, 128, 100, 255, coors, 70.0f, 600.0f, CCoronas::TYPE_STAR,
						CCoronas::FLARE_NONE, CCoronas::REFLECTION_OFF, CCoronas::LOSCHECK_OFF, CCoronas::STREAK_OFF,
						0.0f, false, 1.5f);
				}
			}
		}
		break;
	}
	case 5: {
		angle = (CTimer::GetTimeInMilliseconds() % 0x80000) * 1.198424798e-05f;
		c = Cos(angle);
		s = Sin(angle);
		m_pEntity->rx = c;
		m_pEntity->ry = s;
		m_pEntity->rz = 0.0f;
		m_pEntity->fx = -s;
		m_pEntity->fy = c;
		m_pEntity->fz = 0.0f;
		m_pEntity->ux = 0.0f;
		m_pEntity->uy = 0.0f;
		m_pEntity->uz = 1.0f;
		UPDATE_ANIMATED(2)
		UPDATE_ANIMATED(3)
		break;
	}
	case 2: {
		angle = (CTimer::GetTimeInMilliseconds() % 0x800) * (TWOPI / 0x800);
		c = Cos(angle);
		s = Sin(angle);
		m_pEntity->rx = c;
		m_pEntity->ry = s;
		m_pEntity->rz = 0.0f;
		m_pEntity->fx = -s;
		m_pEntity->fy = c;
		m_pEntity->fz = 0.0f;
		m_pEntity->ux = 0.0f;
		m_pEntity->uy = 0.0f;
		m_pEntity->uz = 1.0f;
		switch (m_nIndex) {
		case 0: UPDATE_ANIMATED(4) break;
		case 1: UPDATE_ANIMATED(5) break;
		case 2: UPDATE_ANIMATED(6) break;
		}
		break;
	}
	case 3: {
		angle = (CTimer::GetTimeInMilliseconds() % 0x400) * (TWOPI / 0x400);
		c = Cos(angle);
		s = Sin(angle);
		m_pEntity->rx = c;
		m_pEntity->ry = s;
		m_pEntity->rz = 0.0f;
		m_pEntity->fx = -s;
		m_pEntity->fy = c;
		m_pEntity->fz = 0.0f;
		m_pEntity->ux = 0.0f;
		m_pEntity->uy = 0.0f;
		m_pEntity->uz = 1.0f;
		break;
	}
	case 4: {
		angle = (CTimer::GetTimeInMilliseconds() % 0x40000) * (TWOPI / 0x40000);
		c = Cos(angle);
		s = Sin(angle);
		m_pEntity->rx = -c;
		m_pEntity->ry = -s;
		m_pEntity->rz = 0.0f;
		m_pEntity->fx = s;
		m_pEntity->fy = -c;
		m_pEntity->fz = 0.0f;
		m_pEntity->ux = 0.0f;
		m_pEntity->uy = 0.0f;
		m_pEntity->uz = 1.0f;
		m_pEntity->px = 350.0f * c + -465.0f;
		m_pEntity->py = 350.0f * s + 1163.0f;
		m_pEntity->pz = 260.0f;
		break;
	}
	}

	m_pEntity->GetMatrix().UpdateRW();
	m_pEntity->UpdateRslNode();

	if (SQR(m_pEntity->GetPosition().x - TheCamera.GetPosition().x) +
			SQR(m_pEntity->GetPosition().y - TheCamera.GetPosition().y) <
		SQR(maxUpdateDists[m_nType])) {
		if (m_farAway == 1) {
			AddToList(&CMovingThings::StartCloseList);
			m_farAway = 0;
		}
	} else {
		if (m_farAway == 0) {
			RemoveFromList();
			m_farAway = 1;
		}
	}
}

void
CMovingThing::AddToList(CMovingThing *thing)
{
	m_pNext = thing->m_pNext;
	m_pPrev = thing;
	thing->m_pNext = this;
	m_pNext->m_pPrev = this;
}

void
CMovingThing::RemoveFromList()
{
	m_pNext->m_pPrev = m_pPrev;
	m_pPrev->m_pNext = m_pNext;
}

// writable arrays in .data, names ours
static char aHymanComing[] = "COMING ATTRACTIONS TO HYMAN MEMORIAL: HOTRING, BLOODRING, DIRT RING. . .   "; // 4871a0
static char aHymanTickets[] = "FOR ADVANCE TICKETS TO THE ACTION CALL 555-3766 . . .   "; // 4871f0
static char aConcertComing[] = "COMING ATTRACTION: PHIL COLLINS TO PLAY HYMAN MEMORIAL . . .   "; // 487230
static char aConcertTickets[] = "BOOK NOW TO AVOID DISAPPOINTMENT. CALL 555-3764 . . .   "; // 487270
static char aConcertTonight[] = "MAIN EVENT TONIGHT: PHIL COLLINS LIVE IN CONCERT . . .   "; // 4872b0
static char aConcertSoldOut[] = "SOLD OUT. . .   SOLD OUT. . .   "; // 4872f0
// 487318
static char aHymanSlogan[] =
	"HYMAN MEMORIAL STADIUM: GOD'S OWN SPORTS, CONCERT, AND EXHIBITION ARENA. ENJOY A GREAT FAMILY NIGHT OUT AT HYMAN. . .   DEATH SPORTS COMING SOON. . .  ";
const char *
FindTimeMessage()
{
	String_Time[12] = '0' + CClock::GetHours() / 10;
	String_Time[13] = '0' + CClock::GetHours() % 10;
	String_Time[15] = '0' + CClock::GetMinutes() / 10;
	String_Time[16] = '0' + CClock::GetMinutes() % 10;
	return String_Time;
}

void
CScrollBar::Init(CVector pos1, CVector pos2, uint8 type, uint8 red, uint8 green, uint8 blue, float scale)
{
	for (int32 i = 0; i < 40; i++)
		m_MessageBar[i] = 0;
	m_pMessage = EmptyMessage;
	m_MessageCurrentChar = 0;
	m_MessageLength = strlen(m_pMessage);
	m_Counter = 0;
	m_bVisible = false;
	m_Position = pos1;
	m_Type = type;
	m_Size.x = (pos2.x - pos1.x) * 0.025f;
	m_Size.y = (pos2.y - pos1.y) * 0.025f;
	m_Size.z = (pos2.z - pos1.z) * 0.2f;
	m_uRed = red;
	m_uGreen = green;
	m_uBlue = blue;
	m_fScale = scale * 2.0f;
}

void
CScrollBar::Update()
{
	float distance =
		Sqrt(SQR(TheCamera.GetPosition().x - m_Position.x) + SQR(TheCamera.GetPosition().y - m_Position.y));
	if (distance > 100.0f) {
		m_bVisible = false;
		return;
	}
	m_bVisible = true;
	if (distance < 75.0f)
		m_fIntensity = 1.0f;
	else
		m_fIntensity = 1.0f - (distance - 75.0f) * 0.04f;

	uint32 counter = ++m_Counter % 8;
	if (counter == 0 && ++m_MessageCurrentChar >= m_MessageLength) {
		// the message is through: take another one
		const char *previousMessage = m_pMessage;
		switch (m_Type) {
		case SCROLL_HYMAN_MEMORIAL:
			while (previousMessage == m_pMessage) {
				switch ((uint16)base::Random() % 3) {
				case 0:
					switch (gScrollBarConcertState) {
					case 0: m_pMessage = aHymanComing; break;
					case 1: m_pMessage = aConcertComing; break;
					case 2: m_pMessage = aConcertTonight; break;
					}
					break;
				case 1:
					switch (gScrollBarConcertState) {
					case 0: m_pMessage = aHymanTickets; break;
					case 1: m_pMessage = aConcertTickets; break;
					case 2: m_pMessage = aConcertSoldOut; break;
					}
					break;
				case 2: m_pMessage = aHymanSlogan; break;
				case 3: m_pMessage = FindTimeMessage(); break;
				}
			}
			break;
		}
		m_MessageLength = strlen(m_pMessage);
		m_MessageCurrentChar = 0;
	}

	for (int32 i = 0; i < 39; i++)
		m_MessageBar[i] = m_MessageBar[i + 1];
	m_MessageBar[39] = counter < 5 ? ScrollCharSet[(m_pMessage[m_MessageCurrentChar] - ' ') * 5 + counter] : 0;
}

void
CScrollBar::Render()
{
	CVector centre = m_Position;
	centre.x += m_Size.x * 20.0f;
	centre.y += m_Size.y * 20.0f;
	centre.z += m_Size.z * 2.5f; // not used below
	if (!TheCamera.IsSphereVisible(m_Position, (Abs(m_Size.x) + Abs(m_Size.y)) * 20.0f * 2.0f))
		return;

	CSprite::InitSpriteBuffer();
	uint8 r = m_uRed * m_fIntensity;
	uint8 g = m_uGreen * m_fIntensity;
	uint8 b = m_uBlue * m_fIntensity;
	uint8 halfR = r / 2;
	uint8 halfG = g / 2;
	uint8 halfB = b / 2;
	RslRenderStateSet(rslRENDERSTATEZWRITEENABLE, (void *)false);
	RslRenderStateSet(rslRENDERSTATEVERTEXALPHAENABLE, (void *)true);
	RslRenderStateSet(rslRENDERSTATESRCBLEND, (void *)rslBLENDONE);
	RslRenderStateSet(rslRENDERSTATEDESTBLEND, (void *)rslBLENDONE);
	RslRenderStateSet(rslRENDERSTATETEXTUREFILTER, (void *)rslFILTERLINEAR);
	RslRenderStateSet(rslRENDERSTATETEXTURERASTER, RslTextureGetRaster(gpCoronaTexture[0]));
	RslRenderStateSet(rslRENDERSTATEZTESTENABLE, (void *)true);

	// two columns and rows of the size of a dot, every second one is drawn
	for (int32 i = 1; i < 40; i++) {
		for (int32 j = 0; j < 5; j++) {
			if (((i + j * 5) & 0x1F) == 0)
				continue;
			//! @bug y is not halved (102828, no multiplication before 10283c), signs along y are twice as wide
			CVector coors = m_Position + CVector(i * m_Size.x * 0.5f, i * m_Size.y, j * m_Size.z * 0.5f);
			CVector screen;
			if (m_MessageBar[i] & (1 << j)) {
				float w, h;
				if (CSprite::CalcScreenCoors(coors, &screen, &w, &h, true))
					CSprite::RenderBufferedOneXLUSprite(
						screen.x, screen.y, screen.z, w * m_fScale, h * m_fScale, r, g, b, 255, 1.0f / screen.z, 255);
			} else if (m_MessageBar[i - 1] & (1 << j)) {
				float w, h;
				if (CSprite::CalcScreenCoors(coors, &screen, &w, &h, true))
					CSprite::RenderBufferedOneXLUSprite(screen.x, screen.y, screen.z, w * m_fScale * 0.8f,
						h * m_fScale * 0.8f, halfR, halfG, halfB, 255, 1.0f / screen.z, 255);
			}
		}
	}
	CSprite::FlushSpriteBuffer();
}

// CScriptPath and CScriptPaths (0x244d00-0x245740)
CScriptPath CScriptPaths::aArray[3];

void
CScriptPaths::Init()
{
	for (int32 i = 0; i < 3; i++)
		aArray[i].Clear();
}

void
CScriptPaths::Update()
{
	for (int32 i = 0; i < 3; i++)
		aArray[i].Update();
}

void
CScriptPath::Clear()
{
	if (m_pNode)
		delete[] m_pNode;
	m_pNode = nil;
	m_numNodes = 0;
	for (int32 i = 0; i < 6; i++)
		m_pObjects[i] = nil;
	m_state = SCRIPT_PATH_DISABLED;
}

// Not in the binary: nothing calls it and the linker removed it, only its string is still there (0x4ADD88). Body as in
// LCS
void
CScriptPath::InitialiseOne(int32 numNodes, float length)
{
	char dest[32];
	sprintf(dest, "CITY\\paths\\spath%d.dat", numNodes);
	m_fSpeed = 1.0f;
	m_fPosition = 0.0f;
	m_fObjectLength = length;
	m_state = SCRIPT_PATH_INITIALIZED;
}

void
CScriptPath::Update()
{
	if (m_state != SCRIPT_PATH_ACTIVE)
		return;

	m_fPosition += CTimer::GetTimeStep() * m_fSpeed / 50.0f;
	m_fPosition = MaxOp(MinOp(m_fPosition, m_fTotalLength), 0.0f);

	if (m_pObjects[0] || m_pObjects[1] || m_pObjects[2] || m_pObjects[3] || m_pObjects[4] || m_pObjects[5]) {
		CVector pos1, pos2;
		FindCoorsFromDistanceOnPath(MaxOp(m_fPosition - m_fObjectLength / 2.0f, 0.0f), &pos1.x, &pos1.y, &pos1.z);
		FindCoorsFromDistanceOnPath(
			MinOp(m_fPosition + m_fObjectLength / 2.0f, m_fTotalLength), &pos2.x, &pos2.y, &pos2.z);

		CVector newUp, newForward, newRight;
		newForward = pos2 - pos1;
		newForward.Normalise();
		newUp = CVector(0.0f, 0.0f, 1.0f);
		newRight = CrossProduct(newForward, newUp);
		newRight.Normalise();
		newUp = CrossProduct(newRight, newForward);

		for (int32 i = 0; i < 6; i++) {
			if (m_pObjects[i]) {
				CMatrix prevMat(*m_pObjects[i]);
				CVector newMoveSpeed, newTurnSpeed, prevPosition;
				prevPosition = m_pObjects[i]->GetPosition();

				m_pObjects[i]->SetPosition((pos1 + pos2) * 0.5f);
				m_pObjects[i]->rx = newRight.x;
				m_pObjects[i]->ry = newRight.y;
				m_pObjects[i]->rz = newRight.z;
				m_pObjects[i]->ux = newUp.x;
				m_pObjects[i]->uy = newUp.y;
				m_pObjects[i]->uz = newUp.z;
				m_pObjects[i]->fx = newForward.x;
				m_pObjects[i]->fy = newForward.y;
				m_pObjects[i]->fz = newForward.z;
				m_pObjects[i]->UpdateRW();
				m_pObjects[i]->UpdateRslNode();

				if (m_pObjects[i]->bIsBIGBuilding == 0 && prevPosition != m_pObjects[i]->GetPosition())
					m_pObjects[i]->RemoveAndAdd();

				m_pObjects[i]->UpdateRW();
				m_pObjects[i]->UpdateRslNode();

				newMoveSpeed = CVector(
					m_pObjects[i]->px - prevMat.px, m_pObjects[i]->py - prevMat.py, m_pObjects[i]->pz - prevMat.pz);
				newMoveSpeed *= 1.0f / CTimer::GetTimeStep();
				m_pObjects[i]->SetMoveSpeed(newMoveSpeed);

				float heading = Atan2(-m_pObjects[i]->GetForward().x, m_pObjects[i]->GetForward().y);
				float deltaAngle =
					CGeneral::LimitRadianAngle(heading - Atan2(-prevMat.GetForward().x, prevMat.GetForward().y));
				float turnSpeed = deltaAngle / CTimer::GetTimeStep();

				newTurnSpeed.x = 0.0f;
				newTurnSpeed.y = 0.0f;
				newTurnSpeed.z = turnSpeed;
				m_pObjects[i]->m_vecTurnSpeed = newTurnSpeed;
				m_pObjects[i]->m_vecMoveFriction = CVector(0.0f, 0.0f, 0.0f);
				m_pObjects[i]->m_vecTurnFriction = CVector(0.0f, 0.0f, 0.0f);
			}
		}
	}
}

void
CScriptPath::FindCoorsFromDistanceOnPath(float t, float *pX, float *pY, float *pZ)
{
	int32 i = 0;
	while (m_pNode[i + 1].t < t) {
		i++;
		if (i == m_numNodes - 1) {
			// do not go beyond the last node
			*pX = m_pNode[m_numNodes - 1].x;
			*pY = m_pNode[m_numNodes - 1].y;
			*pZ = m_pNode[m_numNodes - 1].z;
			return;
		}
	}
	float f = (t - m_pNode[i].t) / (m_pNode[i + 1].t - m_pNode[i].t);
	*pX = f * m_pNode[i + 1].x + (1.0f - f) * m_pNode[i].x;
	*pY = f * m_pNode[i + 1].y + (1.0f - f) * m_pNode[i].y;
	*pZ = f * m_pNode[i + 1].z + (1.0f - f) * m_pNode[i].z;
}

// clang-format off
uint16 TrailIndices[32] = {
	0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9,
	10, 10, 11, 11, 12, 12, 13, 13, 14, 14, 15, 15, 16
};
bool gbDeletingObject = false;  // 0x4873F0, set around the deletion of steps, name ours
// clang-format on

void
CPlaneTrail::Init()
{
	for (int32 i = 0; i < 16; i++)
		m_time[i] = 0;
}

void
CPlaneTrail::Render(float visibility)
{
	int32 numVerts = 0;
	if (!TheCamera.IsSphereVisible(m_pos[0], 1000.0f))
		return;
	int32 alpha = visibility * 110.0f;
	if (alpha == 0)
		return;

	for (int32 i = 0; i < 16; i++) {
		uint32 time = CTimer::GetTimeInMilliseconds() - m_time[i];
		if (time > 30000)
			m_time[i] = 0;
		if (m_time[i] != 0) {
			float fade = Min(1.0f, (30000.0f - time) / 10000.0f);
			TempVertexBuffer[numVerts].SetRGBA(255, 255, 255, alpha * fade);
			TempVertexBuffer[numVerts].SetPos(m_pos[i].x, m_pos[i].y, m_pos[i].z);
			numVerts++;
		}
	}
	if (numVerts > 1) {
		REPLAY(ReplayKey((uintptr)this);)
		if (Draw3DBegin(TempVertexBuffer, numVerts, nil, 0x18)) {
			Draw3DIndexedPrimitive(rslPRIMTYPEPOLYLINE, TrailIndices, (numVerts - 1) * 2);
			Draw3DEnd();
		}
		REPLAY(ReplayKey(0);)
	}
}

void
CPlaneTrail::RegisterPoint(CVector pos)
{
	bool newPoint = false;
	if (m_time[0] != 0 && CTimer::GetTimeInMilliseconds() - m_time[0] > 2000) {
		newPoint = true;
		for (int32 i = 15; i > 0; i--) {
			m_pos[i] = m_pos[i - 1];
			m_time[i] = m_time[i - 1];
		}
	}
	m_pos[0] = pos;
	if (newPoint || m_time[0] == 0)
		m_time[0] = CTimer::GetTimeInMilliseconds();
}

void
CPlaneTrails::Init()
{
	for (int32 i = 0; i < 6; i++)
		aArray[i].Init();
}

void
CPlaneTrails::Render()
{
	if (gbHidePlaneTrails)
		return;
	float visibility = Min(1.0f - CWeather::CloudCoverage, 1.0f - CWeather::Foggyness);
	visibility = Min(visibility, 1.0f - CWeather::Rain);
	visibility = MinF(
		Max(Max(pTimeCycle->m_nCurrentSkyTopRed, pTimeCycle->m_nCurrentSkyTopGreen), pTimeCycle->m_nCurrentSkyTopBlue) /
			256.0f,
		visibility);
	RslRenderStateSet(rslRENDERSTATEVERTEXALPHAENABLE, (void *)true);
	RslRenderStateSet(rslRENDERSTATESRCBLEND, (void *)rslBLENDSRCALPHA);
	RslRenderStateSet(rslRENDERSTATEDESTBLEND, (void *)rslBLENDINVSRCALPHA);
	RslRenderStateSet(rslRENDERSTATETEXTURERASTER, nil);
	if (visibility > 0.0001f)
		for (int32 i = 0; i < 6; i++)
			aArray[i].Render(visibility);
}

void
CPlaneTrails::RegisterPoint(CVector pos, uint32 id)
{
	aArray[id].RegisterPoint(pos);
}

void
CPlaneTrails::Update()
{
	CVector planePos;

	planePos = CVector(Sin((CTimer::GetTimeInMilliseconds() % 0x20000) * (TWOPI / 0x20000)) * 1590.0f,
		Cos((CTimer::GetTimeInMilliseconds() % 0x20000) * (TWOPI / 0x20000)) * 1200.0f, 550.0f);
	aArray[3].RegisterPoint(planePos);
	if (CClock::GetHours() > 22 || CClock::GetHours() < 7) {
		if (CTimer::GetTimeInMilliseconds() & 0x200)
			CCoronas::RegisterCorona(101, 255, 0, 0, 255, planePos, 5.0f, 2000.0f, CCoronas::TYPE_NORMAL,
				CCoronas::FLARE_NONE, CCoronas::REFLECTION_OFF, CCoronas::LOSCHECK_OFF, CCoronas::STREAK_OFF, 0.0f,
				false, 1.5f);
		else
			CCoronas::UpdateCoronaCoors(101, planePos, 2000.0f, 0.0f);
	}

	planePos = CVector(Sin((CTimer::GetTimeInMilliseconds() % 0x20000) * (TWOPI / 0x20000)) * 1000.0f,
		Cos((CTimer::GetTimeInMilliseconds() % 0x20000) * (TWOPI / 0x20000)) * -1600.0f, 500.0f);
	aArray[4].RegisterPoint(planePos);
	if (CClock::GetHours() > 21 || CClock::GetHours() < 7) {
		if ((CTimer::GetTimeInMilliseconds() + 350) & 0x200)
			CCoronas::RegisterCorona(102, 255, 255, 128, 255, planePos, 5.0f, 2000.0f, CCoronas::TYPE_NORMAL,
				CCoronas::FLARE_NONE, CCoronas::REFLECTION_OFF, CCoronas::LOSCHECK_OFF, CCoronas::STREAK_OFF, 0.0f,
				false, 1.5f);
		else
			CCoronas::UpdateCoronaCoors(102, planePos, 2000.0f, 0.0f);
	}

	planePos = CVector(Cos((CTimer::GetTimeInMilliseconds() % 0x20000) * (TWOPI / 0x20000)) * 1100.0f,
		Sin((CTimer::GetTimeInMilliseconds() % 0x20000) * (TWOPI / 0x20000)) * 700.0f, 600.0f);
	aArray[5].RegisterPoint(planePos);
	if (CClock::GetHours() > 20 || CClock::GetHours() < 6) {
		if ((CTimer::GetTimeInMilliseconds() + 200) & 0x200)
			CCoronas::RegisterCorona(103, 255, 255, 255, 255, planePos, 5.0f, 2000.0f, CCoronas::TYPE_NORMAL,
				CCoronas::FLARE_NONE, CCoronas::REFLECTION_OFF, CCoronas::LOSCHECK_OFF, CCoronas::STREAK_OFF, 0.0f,
				false, 1.5f);
		else
			CCoronas::UpdateCoronaCoors(103, planePos, 2000.0f, 0.0f);
	}
}

void
CPlaneBanner::Init()
{
	for (int32 i = 0; i < 8; i++)
		m_pos[i] = CVector(i, 0.0f, -60.0f);
}

void
CPlaneBanner::Render()
{
	if (m_pos[0].z > -50.0f) {
		float camDist = (TheCamera.GetPosition() - m_pos[0]).Magnitude();
		if (TheCamera.IsSphereVisible(m_pos[4], 32.0f) && camDist < 300.0f) {
			TempBufferIndicesStored = 0;
			TempBufferVerticesStored = 0;
			uint8 alpha;
			if (camDist < 250.0f)
				alpha = 160;
			else
				alpha = (300.0f - camDist) / (300.0f - 250.0f) * 160.0f;

			TempVertexBuffer[TempBufferVerticesStored + 0].SetRGBA(255, 255, 255, alpha);
			TempVertexBuffer[TempBufferVerticesStored + 0].SetPos(m_pos[2].x, m_pos[2].y, m_pos[2].z);
			TempVertexBuffer[TempBufferVerticesStored + 1].SetRGBA(255, 255, 255, alpha);
			TempVertexBuffer[TempBufferVerticesStored + 1].SetPos(m_pos[2].x, m_pos[2].y, m_pos[2].z - 4.0f);
			TempVertexBuffer[TempBufferVerticesStored + 0].SetU(0.0f);
			TempVertexBuffer[TempBufferVerticesStored + 0].SetV(0.0f);
			TempVertexBuffer[TempBufferVerticesStored + 1].SetU(0.0f);
			TempVertexBuffer[TempBufferVerticesStored + 1].SetV(1.0f);
			TempBufferVerticesStored += 2;
			for (int32 i = 2; i < 8; i++) {
				TempBufferRenderIndexList[TempBufferIndicesStored + 0] = TempBufferVerticesStored - 2;
				TempBufferRenderIndexList[TempBufferIndicesStored + 1] = TempBufferVerticesStored - 1;
				TempBufferRenderIndexList[TempBufferIndicesStored + 2] = TempBufferVerticesStored + 1;
				TempBufferRenderIndexList[TempBufferIndicesStored + 3] = TempBufferVerticesStored - 2;
				TempBufferRenderIndexList[TempBufferIndicesStored + 4] = TempBufferVerticesStored + 1;
				TempBufferRenderIndexList[TempBufferIndicesStored + 5] = TempBufferVerticesStored;
				TempVertexBuffer[TempBufferVerticesStored + 0].SetRGBA(255, 255, 255, alpha);
				TempVertexBuffer[TempBufferVerticesStored + 0].SetPos(m_pos[i].x, m_pos[i].y, m_pos[i].z);
				TempVertexBuffer[TempBufferVerticesStored + 1].SetRGBA(255, 255, 255, alpha);
				TempVertexBuffer[TempBufferVerticesStored + 1].SetPos(m_pos[i].x, m_pos[i].y, m_pos[i].z - 4.0f);
				TempVertexBuffer[TempBufferVerticesStored + 0].SetU((i - 2.0f) / 5.0f);
				TempVertexBuffer[TempBufferVerticesStored + 0].SetV(0.0f);
				TempVertexBuffer[TempBufferVerticesStored + 1].SetU((i - 2.0f) / 5.0f);
				TempVertexBuffer[TempBufferVerticesStored + 1].SetV(1.0f);
				TempBufferIndicesStored += 6;
				TempBufferVerticesStored += 2;
			}
			RslRenderStateSet(rslRENDERSTATEZWRITEENABLE, (void *)false);
			RslRenderStateSet(rslRENDERSTATEZTESTENABLE, (void *)true);
			RslRenderStateSet(rslRENDERSTATEFOGENABLE, (void *)true);
			RslRenderStateSet(rslRENDERSTATESRCBLEND, (void *)rslBLENDSRCALPHA);
			RslRenderStateSet(rslRENDERSTATEDESTBLEND, (void *)rslBLENDINVSRCALPHA);
			RslRenderStateSet(rslRENDERSTATEVERTEXALPHAENABLE, (void *)true);
			RslRenderStateSet(rslRENDERSTATETEXTURERASTER, RslTextureGetRaster(gpRubbishTexture[2]));
			if (Draw3DBegin(TempVertexBuffer, TempBufferVerticesStored, nil, 1)) {
				Draw3DIndexedPrimitive(rslPRIMTYPETRILIST, TempBufferRenderIndexList, TempBufferIndicesStored);
				Draw3DEnd();
			}
			RslRenderStateSet(rslRENDERSTATEZWRITEENABLE, (void *)true);
			RslRenderStateSet(rslRENDERSTATEVERTEXALPHAENABLE, (void *)false);
			RslRenderStateSet(rslRENDERSTATEFOGENABLE, (void *)false);
			RslRenderStateSet(rslRENDERSTATEVERTEXALPHAENABLE, (void *)false);
			TempBufferIndicesStored = 0;
			TempBufferVerticesStored = 0;
		}
	}
}

void
CPlaneBanner::Update()
{
	if (m_pos[0].z > -50.0f) {
		m_pos[0].z = Max(m_pos[0].z - CTimer::GetTimeStep() * 0.05f, -100.0f);
		for (int32 i = 1; i < 8; i++) {
			CVector dist;
			dist = m_pos[i] - m_pos[i - 1];
			float len = dist.Magnitude();
			if (len > 8.0f)
				m_pos[i] = m_pos[i - 1] + 8.0f / len * dist;
		}
	}
}

void
CPlaneBanner::RegisterPoint(CVector pos)
{
	m_pos[0] = pos;
}

void
CPlaneBanners::Init()
{
	for (int32 i = 0; i < 5; i++)
		aArray[i].Init();
}

void
CPlaneBanners::Render()
{
	for (int32 i = 0; i < 5; i++)
		aArray[i].Render();
}

void
CPlaneBanners::Update()
{
	for (int32 i = 0; i < 5; i++)
		aArray[i].Update();
}

void
CPlaneBanners::RegisterPoint(CVector pos, uint32 id)
{
	aArray[id].RegisterPoint(pos);
}

uint32 CEscalators::NumEscalators;
CEscalator *CEscalators::aEscalators;

// the escalators are in the level data
void
CEscalators::SetData(CEscalator *escalators, uint32 num)
{
	aEscalators = escalators;
	NumEscalators = num;
	for (uint32 i = 0; i < NumEscalators; i++)
		for (int32 j = 0; j < 32; j++)
			aEscalators[i].m_pSteps[j] = nil;
}

void
CEscalators::Update()
{
	for (uint32 i = 0; i < NumEscalators; i++)
		aEscalators[i].Update();
}

void
CEscalators::Shutdown()
{
	for (uint32 i = 0; i < NumEscalators; i++)
		aEscalators[i].SwitchOff();
}

void
CEscalator::Update()
{
	int32 i;
	if (!m_bIsActive) {
		if ((TheCamera.GetPosition() - m_midPoint).Magnitude() < 25.0f)
			if (TheCamera.IsSphereVisible(m_midPoint, m_radius))
				if (CPools::GetObjectPool()->GetNoOfFreeSpaces() > m_stepsCount + 10) {
					while (!CStreaming::HasModelLoaded(gpModelIndices->MI_ESCALATORSTEP)) {
						CStreaming::RequestModel(
							gpModelIndices->MI_ESCALATORSTEP, STREAMFLAGS_DONT_REMOVE, "Escalator");
						CStreaming::LoadAllRequestedModels(false);
					}
					m_bIsActive = true;
					for (i = 0; i < m_stepsCount; i++) {
						m_pSteps[i] = new CObject(gpModelIndices->MI_ESCALATORSTEP, true);
						if (m_pSteps[i]) {
							m_pSteps[i]->SetTranslateOnly(m_pos1);
							CWorld::Add(m_pSteps[i]);
							m_pSteps[i]->ObjectCreatedBy = CONTROLLED_SUB_OBJECT;
						}
					}
				}
	}

	if (m_bIsActive) {
		float time = (CTimer::GetTimeInMilliseconds() % 16384) / 16384.0f;
		for (i = 0; i < m_stepsCount; i++) {
			if (m_pSteps[i]) {
				float t = time + i / (float)m_stepsCount;
				if (t > 1.0f)
					t -= 1.0f;
				if (m_bIsMovingDown)
					t = 1.0f - t;

				float ratio;
				CVector newPosition, oldPosition, speed;
				oldPosition = CVector(m_pSteps[i]->px, m_pSteps[i]->py, m_pSteps[i]->pz);
				m_pSteps[i]->GetMatrix() = m_matrix;

				if (t < m_lowerEnd) {
					ratio = t / m_lowerEnd;
					newPosition = ratio * m_pos1 + (1.0f - ratio) * m_pos0;
				} else if (t < m_upperEnd) {
					ratio = (t - m_lowerEnd) / (m_upperEnd - m_lowerEnd);
					newPosition = ratio * m_pos2 + (1.0f - ratio) * m_pos1;
				} else {
					ratio = (t - m_upperEnd) / (1.0f - m_upperEnd);
					newPosition = ratio * m_pos3 + (1.0f - ratio) * m_pos2;
				}
				m_pSteps[i]->px = newPosition.x;
				m_pSteps[i]->py = newPosition.y;
				m_pSteps[i]->pz = newPosition.z;
				speed = (newPosition - oldPosition) * (1.0f / Max(1.0f, CTimer::GetTimeStep()));
				m_pSteps[i]->SetMoveSpeed(speed);
				m_pSteps[i]->GetMatrix().UpdateRW();
				m_pSteps[i]->UpdateRslNode();
			}
		}
		bool bSwitchOff = (TheCamera.GetPosition() - m_midPoint).Magnitude() > 28.0f ||
			!TheCamera.IsSphereVisible(m_midPoint, m_radius);
		if (bSwitchOff)
			SwitchOff();
	}
}

void
CEscalator::SwitchOff()
{
	if (m_bIsActive) {
		for (int32 i = 0; i < 32; i++) {
			if (m_pSteps[i]) {
				CWorld::Remove(m_pSteps[i]);
				gbDeletingObject = true;
				delete m_pSteps[i];
				gbDeletingObject = false;
				m_pSteps[i] = nil;
			}
		}
		m_bIsActive = false;
	}
}
