// The foam strips behind boats and amphibious cars (0x1778A8..0x1780FF), new in VCS. File and names ours
#include "waterwake.h"
#include "timer.h"
#include "timecycle.h"
#include "general.h"
#include "render.h"
#include "rgba.h"
#include "waterlevel.h"
extern "C" void *memset(void*, int, size_t);
extern RslPixelData *gpBoatWakePixelData;

float gWaterWakeSpeedDampingXY = 0.9f;	// 0x486048
float gWaterWakeEdgeSpeedDamping = 0.4f;	// 0x48604C
float gWaterWakeGravity = 2.0f;	// 0x486050
uint32 gWaterWakeAlpha = 255;	// 0x486054, at the boat
uint32 gWaterWakeEdgeAlpha = 0;	// 0x486058

inline void SetVertexPos(cVertex3D *vertices, int32 i, RslV3 pos) { vertices[i].x = pos.x; vertices[i].y = pos.y; vertices[i].z = pos.z; }
inline void SetVertexPos(cVertex3D *vertex, RslV3 pos) { vertex->x = pos.x; vertex->y = pos.y; vertex->z = pos.z; }
inline RslV3 GetVertexPos(cVertex3D *vertex) { return *(RslV3*)vertex; }
inline void SetVertexAlpha(cVertex3D *vertex, uint8 a) { vertex->a = a; }
inline int32 MaxAlpha(int32 x) { return x >= 0 ? x : 0; }

CWaterWake::CWaterWake()
{
	Init();
}

void
CWaterWake::Init()
{
	memset(m_points, 0, sizeof(m_points));
	m_first = 0;
	for(int32 i = NUM_WAKE_VERTICES-1; i >= 0; i--)
		m_indices[i] = i;

	int32 green, blue;
	int32 red = MaxF(0.0f, MinF(255.0f, pTimeCycle->m_fCurrentWaterRed + 64.0f));
	green = MaxF(0.0f, MinF(255.0f, pTimeCycle->m_fCurrentWaterGreen + 64.0f));
	blue = MaxF(0.0f, MinF(255.0f, pTimeCycle->m_fCurrentWaterBlue + 64.0f));

	memset(m_vertices, 0, sizeof(m_vertices));
	bool bRight = true;
	for(int32 i = 1; i < NUM_WAKE_VERTICES; i += 2){
		cVertex3D *vertex = &m_vertices[i];
		vertex->SetRGBA(red, green, blue, 255);
		vertex->v = 1.0f;
		vertex->u = bRight ? 1.0f : 0.0f;
		bRight = !bRight;
	}
	for(int32 i = 0; i < NUM_WAKE_VERTICES; i += 2){
		cVertex3D *vertex = &m_vertices[i];
		vertex->SetRGBA(red, green, blue, 255);
		vertex->v = 0.0f;
		vertex->u = bRight ? 1.0f : 0.0f;
		bRight = !bRight;
	}
	m_lastSpeed = CVector(0.0f, 0.0f, 0.0f);
}

void
CWaterWake::AddPoint(CVector pos, CVector speed1, CVector speed2)
{
	m_lastSpeed = (m_lastSpeed + speed1) * 0.5f;
	RslV3 vertexPos;
	vertexPos.x = pos.x;
	vertexPos.y = pos.y;
	vertexPos.z = pos.z;
	SetVertexPos(&m_vertices[m_first], vertexPos);
	SetVertexPos(&m_vertices[m_first+1], vertexPos);
	m_points[m_first].speed = speed2;
	m_points[m_first+1].speed = m_lastSpeed;
	m_points[m_first].active = true;
	m_points[m_first+1].active = true;
	m_points[m_first].alpha = gWaterWakeEdgeAlpha;
	m_points[m_first+1].alpha = gWaterWakeAlpha;
}

void
CWaterWake::Update()
{
	int32 red = MaxF(0.0f, MinF(255.0f, pTimeCycle->m_fCurrentWaterRed + 64.0f));
	int32 green = MaxF(0.0f, MinF(255.0f, pTimeCycle->m_fCurrentWaterGreen + 64.0f));
	int32 blue = MaxF(0.0f, MinF(255.0f, pTimeCycle->m_fCurrentWaterBlue + 64.0f));

	m_first -= 2;
	if(m_first < 0)
		m_first = NUM_WAKE_VERTICES-2;
	m_points[m_first].active = false;
	m_points[m_first+1].active = false;

	for(int32 i = 1; i < NUM_WAKE_VERTICES; i += 2){
		cVertex3D *vertex = &m_vertices[i];
		Point *point = &m_points[i], *edgePoint = &m_points[i-1];
		vertex->SetRGBA(red, green, blue, 255);
		vertex[-1].SetRGBA(red, green, blue, 255);
		cVertex3D *edge = &m_vertices[i-1];
		if(point->active){
			RslV3 pos, edgePos;
			CVector step = CTimer::GetTimeStep() * point->speed;
			pos = GetVertexPos(vertex);
			pos.x += step.x;
			pos.y += step.y;
			pos.z += step.z;
			SetVertexPos(vertex, pos);

			edgePos = GetVertexPos(edge);
			step = CTimer::GetTimeStep() * edgePoint->speed;
			edgePos.x += step.x;
			edgePos.y += step.y;
			edgePos.z += step.z;
			SetVertexPos(edge, edgePos);

			if(edgePos.z > pos.z){
				point->active = false;
				edgePoint->active = false;
			}

			int32 alpha = point->alpha - (gWaterWakeAlpha >> 4);
			alpha = alpha >= 0 ? alpha : 0;
			point->alpha = alpha;
			SetVertexAlpha(vertex, point->alpha);
			alpha = edgePoint->alpha - (gWaterWakeEdgeAlpha >> 4);
			alpha = alpha >= 0 ? alpha : 0;
			edgePoint->alpha = alpha;
			SetVertexAlpha(edge, edgePoint->alpha);

			float gravityStep = MaxF(CTimer::GetTimeStep(), 0.5f) * 0.008f;
			point->speed.z -= gWaterWakeGravity * gravityStep;
			point->speed.x *= gWaterWakeSpeedDampingXY;
			point->speed.y *= gWaterWakeSpeedDampingXY;
			edgePoint->speed *= gWaterWakeEdgeSpeedDamping;
		}
	}
}

void
CWaterWake::Render()
{
	RslRenderStateSet(rslRENDERSTATETEXTURERASTER, gpBoatWakePixelData);
	int32 numIndices = 0;
	uint16 vertex = m_first;
	for(uint16 i = 0; i < NUM_WAKE_VERTICES; i++){
		if(m_points[vertex].active)
			m_indices[numIndices++] = vertex;
		vertex++;
		if(vertex >= NUM_WAKE_VERTICES)
			vertex = 0;
	}
	if(numIndices >= 4){
		Draw3DBegin(m_vertices, NUM_WAKE_VERTICES, nil, 0);
		Draw3DIndexedPrimitive(4, m_indices, numIndices);
		Draw3DEnd();
	}
}

// 0x1CE738, belongs to TimeCycle.cpp; here because only the splashes of vehicles use it
RslRGBA
CTimeCycle::GetSplashColour(float scale, float directional, int32 minAlpha, int32 maxAlpha)
{
	float fRed = (pTimeCycle->m_fCurrentAmbientRed_Obj + pTimeCycle->GetDirectionalRed() * directional) * 255.0f;
	float fGreen = (pTimeCycle->m_fCurrentAmbientGreen_Obj + pTimeCycle->GetDirectionalGreen() * directional) * 255.0f;
	float fBlue = (pTimeCycle->m_fCurrentAmbientBlue_Obj + pTimeCycle->GetDirectionalBlue() * directional) * 255.0f;
	int32 red = scale * fRed;
	int32 green = scale * fGreen;
	int32 blue = scale * fBlue;
	if(red < 0)
		red = 0;
	else if(red > 255)
		red = 255;
	if(green < 0)
		green = 0;
	else if(green > 255)
		green = 255;
	if(blue < 0)
		blue = 0;
	else if(blue > 255)
		blue = 255;
	int32 alpha = CGeneral::GetRandomNumberInRange(minAlpha, maxAlpha);
	RslRGBA colour = { red, green, blue, alpha };
	return colour;
}
