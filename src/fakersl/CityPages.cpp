// CityPages.cpp : the city in one system of coordinates. The game draws it in small pieces, each model with its own matrix, many of them with less than sixteen triangles: a slow
// processor spends its time with the number of draws. So the vertices of a model at its place are worked out once and lie in a page with those of its neighbours, and Replay.cpp can
// draw all pieces that look the same at once: it only writes their indices one after the other. 16 bits are enough for the indices, a page is a buffer that never moves.
#include "vumath.h"
#include "rsl.h"
#include "replay.h"
#include <vector>
#include <unordered_map>
#include <stdlib.h>
#include <string.h>
#include <math.h>

enum { PAGE_VERTICES = 0xFFFF, MAX_PAGES = 4, VERTICES_PER_TICK = 6000, WAIT = 8, UNUSED = 15 };	// WAIT: ticks until the card has drawn the last picture with them

struct sCityModel { std::vector<gfx::PlainVertex> vertices; std::vector<uint16> indices; bool layersKnown; };
struct sHole { uint32 first, num, tick; };	// free from this tick on
struct sPage { gfx::Mesh *mesh; float origin[3]; std::vector<sHole> holes; };
struct sAtPlace { gfx::Mesh *mesh; cVuMatrix world; float offset[3]; int32 page; uint32 first, num, tick, seen; };	// page -1: not yet

static std::unordered_map<gfx::Mesh*, sCityModel> gModels;
static std::unordered_map<uint64, sAtPlace> gAtPlaces;
static std::vector<sPage> gPages;
static uint32 gVersion;
static uint32 gTick, gLeft;	// gLeft: vertices that may still be worked out in this tick

void
CityKeepModel(gfx::Mesh *mesh, std::vector<gfx::PlainVertex> &vertices, std::vector<uint16> &indices)	// takes them
{
	sCityModel &m = gModels[mesh];
	m.vertices.swap(vertices);
	m.indices.swap(indices);
	m.vertices.shrink_to_fit();
	m.indices.shrink_to_fit();
	m.layersKnown = false;
}

static void
Leave(sAtPlace *p, uint32 wait)
{
	if(p->page >= 0){
		gVersion++;
		sHole hole = { p->first, p->num, gTick + wait };
		gPages[p->page].holes.push_back(hole);
	}
	p->page = -1;
}

void
CityForgetModel(gfx::Mesh *mesh)
{
	if(gModels.erase(mesh) == 0)
		return;
	for(std::unordered_map<uint64, sAtPlace>::iterator it = gAtPlaces.begin(); it != gAtPlaces.end(); )
		if(it->second.mesh == mesh){
			Leave(&it->second, WAIT);
			it = gAtPlaces.erase(it);
		}else
			++it;
}

void
CityStartTick()
{
	gTick++;
	gLeft = VERTICES_PER_TICK;
	if(gTick % 64 == 0)	// what moves leaves an entry for each of its matrices
		for(std::unordered_map<uint64, sAtPlace>::iterator it = gAtPlaces.begin(); it != gAtPlaces.end(); )
			if(it->second.page < 0 && gTick - it->second.tick > 2)
				it = gAtPlaces.erase(it);
			else
				++it;
	for(uint32 i = 0; i < gPages.size(); i++){	// holes side by side become one
		std::vector<sHole> &h = gPages[i].holes;
		for(uint32 a = 0; a < h.size(); a++)
			for(uint32 b = 0; b < h.size(); b++)
				if(a != b && h[a].tick <= gTick && h[b].tick <= gTick && h[a].first + h[a].num == h[b].first){
					h[a].num += h[b].num;
					h[b] = h.back();
					h.pop_back();
					if(a >= h.size())
						break;
					b = (uint32)-1;
				}
	}
}

static bool
FindHole(sAtPlace *p, uint32 num)
{
	for(uint32 i = 0; i < gPages.size(); i++){
		std::vector<sHole> &holes = gPages[i].holes;
		for(uint32 k = 0; k < holes.size(); k++){
			if(holes[k].tick > gTick || holes[k].num < num)
				continue;
			p->page = i; p->first = holes[k].first; p->num = num;
			holes[k].first += num;
			holes[k].num -= num;
			if(holes[k].num == 0){
				holes[k] = holes.back();
				holes.pop_back();
			}
			return true;
		}
	}
	return false;
}

static bool
MakeRoom(sAtPlace *p, uint32 num)
{
	if(FindHole(p, num))
		return true;
	static const uint32 most = getenv("VCS_PAGES") ? atoi(getenv("VCS_PAGES")) : MAX_PAGES;	// fewer, to test
	if(gPages.size() < most){
		sPage page;
		page.mesh = gfx::CreateWorldPage(PAGE_VERTICES);
		for(int32 i = 0; i < 3; i++)
			page.origin[i] = floorf((&p->world.pos.x)[i] - p->offset[i]);	// the first one is as good as any
		sHole all = { 0, PAGE_VERTICES, 0 };
		page.holes.push_back(all);
		gPages.push_back(page);
		return FindHole(p, num);
	}
	static uint32 tried;
	if(tried == gTick)	// once in a tick is enough
		return false;
	tried = gTick;
	uint32 left = 0;	// free when nobody has drawn them for long
	for(std::unordered_map<uint64, sAtPlace>::iterator it = gAtPlaces.begin(); it != gAtPlaces.end(); )
		if(gTick - it->second.tick > UNUSED){
			left += it->second.page >= 0;
			Leave(&it->second, 0);
			it = gAtPlaces.erase(it);
		}else
			++it;
	const bool found = FindHole(p, num);
	if(left || !found)
		DebugPrintf("CITY PAGES FULL: %u models left, %s\n", left, found ? "room" : "no room");
	return found;
}

static void
WorkOut(const sAtPlace &p, const sCityModel &m)
{
	static std::vector<gfx::WorldVertex> all;
	all.resize(m.vertices.size());
	const sPage &page = gPages[p.page];
	const float *w = &p.world.right.x;
	float at[3];
	for(int32 i = 0; i < 3; i++)
		at[i] = w[12 + i] - p.offset[i] - page.origin[i];
	for(uint32 i = 0; i < all.size(); i++){
		const gfx::PlainVertex &v = m.vertices[i];
		const float x = v.v.position[0] / 32768.0f, y = v.v.position[1] / 32768.0f, z = v.v.position[2] / 32768.0f;
		for(int32 k = 0; k < 3; k++)
			all[i].position[k] = w[k] * x + w[4 + k] * y + w[8 + k] * z + at[k];
		all[i].uv[0] = v.uv[0]; all[i].uv[1] = v.uv[1];
		memcpy(all[i].colour, v.v.colour, 4);
	}
	gfx::SetWorldVertices(page.mesh, p.first, &all[0], all.size());
}

struct sBounds { int32 low[3], high[3]; };

static bool
IsApart(const sBounds &a, const sBounds &b)
{
	for(int32 i = 0; i < 3; i++)
		if(a.low[i] > b.high[i] + 1 || b.low[i] > a.high[i] + 1)
			return true;
	return false;
}

static void
AddTriangle(sBounds *b, const int16 *const *p)
{
	for(int32 k = 0; k < 3; k++)
		for(int32 i = 0; i < 3; i++){
			b->low[i] = Min(b->low[i], (int32)p[k][i]);
			b->high[i] = Max(b->high[i], (int32)p[k][i]);
		}
}

// Do two triangles lie in the same plane and cover each other, more than an edge?
static bool
IsOnTriangle(const int16 *const *a, const int16 *const *b)
{
	float e[2][3], n[3];
	for(int32 i = 0; i < 3; i++){ e[0][i] = a[1][i] - a[0][i]; e[1][i] = a[2][i] - a[0][i]; }
	for(int32 i = 0; i < 3; i++) n[i] = e[0][(i + 1) % 3] * e[1][(i + 2) % 3] - e[0][(i + 2) % 3] * e[1][(i + 1) % 3];
	const float length = sqrtf(n[0] * n[0] + n[1] * n[1] + n[2] * n[2]);
	if(length == 0.0f)
		return false;
	for(int32 k = 0; k < 3; k++)
		if(fabsf(n[0] * (b[k][0] - a[0][0]) + n[1] * (b[k][1] - a[0][1]) + n[2] * (b[k][2] - a[0][2])) > 3.0f * length)
			return false;
	const int32 drop = fabsf(n[0]) > fabsf(n[1]) ? (fabsf(n[0]) > fabsf(n[2]) ? 0 : 2) : fabsf(n[1]) > fabsf(n[2]) ? 1 : 2, x = (drop + 1) % 3, y = (drop + 2) % 3;
	for(int32 turn = 0; turn < 2; turn++){
		const int16 *const *p = turn ? b : a, *const *q = turn ? a : b;
		for(int32 k = 0; k < 3; k++){	// an edge with everything of the other one outside?
			const int16 *from = p[k], *to = p[(k + 1) % 3], *third = p[(k + 2) % 3];
			const float dx = to[x] - from[x], dy = to[y] - from[y], limit = 2.0f * sqrtf(dx * dx + dy * dy);
			const float inside = dx * (third[y] - from[y]) - dy * (third[x] - from[x]) < 0.0f ? -1.0f : 1.0f;
			int32 outside = 0;
			for(int32 m = 0; m < 3; m++)
				outside += (dx * (q[m][y] - from[y]) - dy * (q[m][x] - from[x])) * inside <= limit;
			if(outside == 3)
				return false;
		}
	}
	return true;
}

// Which parts lie on one that is drawn before them, at the same depth (lines on a road)? With the same depth the later one wins, so these cannot be drawn in another order
static void
FindLayers(gfx::Mesh *mesh, const std::vector<gfx::PlainVertex> &vertices, const std::vector<uint16> &indices)
{
	const uint32 num = mesh->numMeshes, numTriangles = indices.size() / 3;
	struct sPart { uint32 firstIndex, numIndices, group; bool layer; };
	std::vector<sPart> parts(num);
	for(uint32 i = 0; i < num; i++){
		const sPart p = { mesh->inst[i].offset / 2, mesh->inst[i].numIndex, mesh->inst[i].minVert, false };
		parts[i] = p;
	}
	std::vector<sBounds> all(num), each(numTriangles);
	std::vector<const int16*> corner(indices.size());
	const sBounds none = { { 32767, 32767, 32767 }, { -32768, -32768, -32768 } };
	for(uint32 i = 0; i < indices.size(); i++)
		corner[i] = vertices[indices[i]].v.position;
	for(uint32 i = 0; i < num; i++){
		const sPart &p = parts[i];
		all[i] = none;
		for(uint32 t = p.firstIndex / 3; t < (p.firstIndex + p.numIndices) / 3; t++){
			each[t] = none;
			AddTriangle(&each[t], &corner[t * 3]);
			AddTriangle(&all[i], &corner[t * 3]);
		}
	}
	for(uint32 j = 1; j < num; j++){
		sPart &p = parts[j];
		for(uint32 i = 0; i < j && !p.layer; i++){
			const sPart &q = parts[i];
			if(q.numIndices == 0 || p.numIndices == 0 || (p.group && p.group == q.group) || IsApart(all[i], all[j]))
				continue;
			for(uint32 t = p.firstIndex / 3; t < (p.firstIndex + p.numIndices) / 3 && !p.layer; t++){
				if(IsApart(each[t], all[i]))
					continue;
				for(uint32 u = q.firstIndex / 3; u < (q.firstIndex + q.numIndices) / 3; u++)
					if(!IsApart(each[t], each[u]) && IsOnTriangle(&corner[u * 3], &corner[t * 3])){
						p.layer = true;
						break;
					}
			}
		}
		mesh->inst[j].program = p.layer;	// see gfx::Range
	}
}

// A model at its place. False: not in a page (yet). offset: of the view, the matrices of the game lie around it
bool
CityFindPlace(sCityPlace *out, gfx::Mesh *mesh, const cVuMatrix &world, const CVuVector &offset)
{
	uint32 words[20];
	memcpy(words, (const void*)&world, 64);
	memcpy(words + 16, &offset.x, 12);
	words[19] = 0;
	uint64 key = (uintptr)mesh;
	for(int32 i = 0; i < 20; i += 2){
		key = (key ^ ((uint64)words[i] << 32 | words[i + 1])) * 0x9E3779B97F4A7C15ull;
		key ^= key >> 29;
	}
	std::unordered_map<uint64, sAtPlace>::iterator it = gAtPlaces.find(key);
	if(it == gAtPlaces.end()){
		sAtPlace p;
		p.mesh = mesh; p.world = world;
		memcpy(p.offset, &offset.x, 12);
		p.page = -1; p.first = p.num = 0; p.tick = gTick; p.seen = 0;
		it = gAtPlaces.insert(std::make_pair(key, p)).first;
	}
	sAtPlace &p = it->second;
	if(p.mesh != mesh || memcmp((const void*)&p.world, words, 64) != 0)
		return false;
	if(p.tick != gTick){	// (models that Replay.cpp keeps set tick, not seen: they have their page)
		p.seen = p.tick + 1 == gTick ? p.seen + 1 : 0;
		p.tick = gTick;
	}
	std::unordered_map<gfx::Mesh*, sCityModel>::iterator model = gModels.find(mesh);
	if(model == gModels.end())
		return false;
	if(p.page < 0){
		const uint32 num = model->second.vertices.size();
		if(p.seen == 0 || (num > gLeft && gLeft < VERTICES_PER_TICK))	// a large one alone
			return false;
		if(!model->second.layersKnown){	// here and not when it is loaded: then there are many at once. The parts of this tick do not know it yet
			FindLayers(mesh, model->second.vertices, model->second.indices);
			model->second.layersKnown = true;
			gLeft -= Min(gLeft, num);
			return false;
		}
		if(!MakeRoom(&p, num))	// what moves has another matrix each time and never gets here
			return false;
		gLeft -= Min(gLeft, num);
		WorkOut(p, model->second);
	}
	out->tick = &p.tick;
	out->page = p.page; out->first = p.first; out->indices = &model->second.indices[0];
	return true;
}

gfx::Mesh *CityPage(int32 page, float *origin) { memcpy(origin, gPages[page].origin, 12); return gPages[page].mesh; }
int32 CityNumPages() { return gPages.size(); }
uint32 CityVersion() { return gVersion; }
uint32 CityTick() { return gTick; }
