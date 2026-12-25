// CWaterGrid: a flat grid of 2 km, only created (new in VCS, 0x3614C8..0x361778; names ours)
#include "waterlevel.h"

CWaterGrid::CWaterGrid(float size)
{
	unk_0 = 0;
	unk_4 = 0;
	m_colour = CRGBA(0, 255, 0, 255);
	uint16 n = 0;
	for(uint16 strip = 0; strip < GRID_STRIPS; strip++){
		int32 last = strip * (2 * GRID_POINTS) + GRID_POINTS;
		for(uint16 i = strip * (2 * GRID_POINTS); i < last; i++){
			m_indices[n++] = i;
			m_indices[n++] = i + GRID_POINTS;
		}
		int32 first = strip * (2 * GRID_POINTS) + (GRID_POINTS - 1);
		for(uint16 i = strip * (2 * GRID_POINTS) + (2 * GRID_POINTS - 1); i > first; i--){
			m_indices[n++] = i;
			m_indices[n++] = i + GRID_POINTS;
		}
	}
	float step = WATER_OFFSET / size / (GRID_POINTS - 1);
	tGridVertex *vertex = m_vertices;
	for(int32 i = 0; i < GRID_POINTS; i++)
		for(int32 j = 0; j < GRID_POINTS; j++){
			vertex->u = i * step;
			vertex->v = j * step;
			vertex->colour = m_colour;
			vertex->x = i * 64 - 1024.0f;
			vertex->y = j * 64 - 1024.0f;
			vertex->z = (i >= 15 && i < 19) && (j >= 15 && j < 19) ? -2.5f : 0.0f;
			vertex++;
		}
}

void CWaterGrid::Suspend() {}
