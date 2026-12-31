// WorldModels.cpp : the models and textures of the level, native objects made from the resources of the sectors and
// areas. cWorldStream::RenderModel and RenderInstance (game/WorldStream.cpp, under LCS_LIBRW) call these instead of
// recording display lists; the choice of what is drawn, the passes and the order stay there. The original keeps the
// lists in a memory of their own (gLevelMemory), on which nothing else depends, and gives them up when it is full
// (FreeLevelModels). So unlike LCS no block of the size of the original's list is taken here: an object lives until its
// resource leaves or the level changes, and a while longer (sKeptObject).
#include "compressedfloat.h"
#include "rsllib.h"
#include "camera.h"
#include "worldstream.h"
#include "native.h"
#include "draw.h"
#include "../rw/mesh.h"
#include "replay.h"
#include "worldmodels.h"
#include "../skel/skel.h"
#include <vector>
#include <algorithm>
#include <unordered_map>

// Neighbouring sectors have many models and textures in common, and the game makes all of them again when the sector
// changes, in one tick. So the native objects are found by what they are made of, stay for a while when nobody uses
// them, and those of a sector that waits in its buffer are made before their time. Nothing here points to the data of
// the game
struct sKeptObject {
	uint64 hash;
	RslRaster *raster; // one of the two
	gfx::Mesh *mesh; // a part for each strip
	int32 refs;
	uint32 bytes, tick; // tick: when it was made or let go
};
static std::unordered_map<uint64, sKeptObject> gKeptObjects; // the places of the elements do not change
static const uint32 MAX_UNUSED = 24 * 1024 * 1024;
static uint32 gUnused, gTick; // gUnused: bytes of those without refs

static uint64
Hash(uint64 h, const void *data, uint32 size)
{
	const uint8 *p = (const uint8 *)data;
	for (; size >= 8; size -= 8, p += 8) {
		uint64 word;
		memcpy(&word, p, 8);
		h = (h ^ word) * 0x9E3779B97F4A7C15ull;
		h ^= h >> 32;
	}
	uint64 word = size;
	for (; size > 0; size--)
		word = word << 8 | *p++;
	h = (h ^ word) * 0x9E3779B97F4A7C15ull;
	return h ^ h >> 29;
}

static void
DropUnused()
{
	while (gUnused > MAX_UNUSED) {
		sKeptObject *oldest = nil;
		for (std::unordered_map<uint64, sKeptObject>::iterator it = gKeptObjects.begin(); it != gKeptObjects.end();
			++it)
			// not what a kept draw may still need
			if (it->second.refs == 0 && gTick - it->second.tick > 4 &&
				(oldest == nil || gTick - it->second.tick > gTick - oldest->tick))
				oldest = &it->second;
		if (oldest == nil)
			return;
		if (oldest->raster)
			LaterDestroyTexture(oldest->raster);
		if (oldest->mesh)
			LaterDestroyMesh(oldest->mesh);
		gUnused -= oldest->bytes;
		gKeptObjects.erase(oldest->hash);
	}
}

struct sWorldObject {
	sKeptObject *object;
}; // sResource::allocation

static sKeptObject *
KeepObject(uint64 hash, RslRaster *raster, gfx::Mesh *mesh, uint32 bytes)
{
	sKeptObject object = { hash, raster, mesh, 0, bytes, gTick };
	gUnused += bytes;
	return &(gKeptObjects[hash] = object);
}

static sKeptObject *
Use(sResource *resource, sKeptObject *object)
{
	sWorldObject *o = rwNewT(sWorldObject, 1, 0);
	o->object = object;
	resource->allocation = o;
	if (object->refs++ == 0)
		gUnused -= object->bytes;
	return object;
}

void
DestroyWorldResource(void *allocation)
{
	sWorldObject *o = (sWorldObject *)allocation;
	CityTexturesGone();
	if (--o->object->refs == 0) {
		o->object->tick = gTick;
		gUnused += o->object->bytes;
		DropUnused();
	}
	rwFree(o);
}

// The raster as it is in VCS: 0 not used, 1 how it moves, 2 address of the pixels, 3 flags as in LCS
static bool
IsMoving(const void *texture)
{
	return texture && (((const uint32 *)texture)[1] & 0x0F000000) != 0;
}

// The strips repeat vertices, those of the same strip as well (a batch of the VU1 starts with the last two of the one
// before), and are tied together with triangles without area. The card would work out all of them
static void
JoinVertices(std::vector<gfx::PlainVertex> *vertices, std::vector<uint16> *indices, std::vector<gfx::Part> *parts)
{
	const uint32 num = vertices->size();
	uint32 size = 1;
	while (size < num * 2)
		size *= 2;
	std::vector<int32> table(size, -1);
	std::vector<uint16> to(num), left;
	std::vector<gfx::PlainVertex> all;
	all.reserve(num);
	left.reserve(indices->size());
	for (uint32 i = 0; i < num; i++) {
		uint32 words[sizeof(gfx::PlainVertex) / 4], h = 0;
		memcpy(words, &(*vertices)[i], sizeof(words));
		for (uint32 k = 0; k < sizeof(words) / 4; k++)
			h = (h ^ words[k]) * 0x9E3779B1, h ^= h >> 15;
		uint32 at = h & (size - 1);
		while (table[at] >= 0 && memcmp(&all[table[at]], words, sizeof(words)) != 0)
			at = (at + 1) & (size - 1);
		if (table[at] < 0) {
			table[at] = all.size();
			all.push_back((*vertices)[i]);
		}
		to[i] = table[at];
	}
	std::vector<uint32> order(parts->size()); // the parts do not lie in their own order
	for (uint32 i = 0; i < order.size(); i++)
		order[i] = i;
	std::stable_sort(order.begin(), order.end(),
		[&](uint32 a, uint32 b) { return (*parts)[a].firstIndex < (*parts)[b].firstIndex; });
	for (uint32 n = 0; n < order.size(); n++) {
		gfx::Part &part = (*parts)[order[n]];
		const uint32 first = left.size();
		for (uint32 k = part.firstIndex; k < part.firstIndex + part.numIndices; k += 3) {
			const uint16 a = to[(*indices)[k]], b = to[(*indices)[k + 1]], c = to[(*indices)[k + 2]];
			const int16 *p = all[a].v.position, *q = all[b].v.position, *r = all[c].v.position;
			if (memcmp(p, q, 6) == 0 || memcmp(q, r, 6) == 0 || memcmp(p, r, 6) == 0)
				continue;
			left.push_back(a);
			left.push_back(b);
			left.push_back(c);
		}
		part.firstIndex = first;
		part.numIndices = left.size() - first;
	}
	vertices->swap(all);
	indices->swap(left);
}

// CityPages.cpp
void CityKeepModel(gfx::Mesh *mesh, std::vector<gfx::PlainVertex> &vertices, std::vector<uint16> &indices);

// textures: the data of the one of each strip, nil: none
static gfx::Mesh *
MakeModel(const sModelData *model, const void *const *textures)
{
	const sModelStrip *strip = model->strips;
	const uint8 *data = (const uint8 *)strip + model->stripsSize;
	const int32 num = model->numStrips;
	bool plain = gfx::IsSimple(); // a texture that moves needs its matrix: such a model stays as it is on the disc
	for (int32 i = 0; i < num; i++)
		plain = plain && !IsMoving(textures[i]);
	gfx::MeshData all;
	std::vector<gfx::MeshData> strips(num);
	std::vector<gfx::Part> parts(num);
	std::vector<uint32> firstVertex(num), group(num);
	std::vector<int32> order(num);
	for (int32 i = 0; i < num; data += strip[i].size, i++) {
		order[i] = i;
		if (!gfx::DecodeStrip(data, strip[i].size, &strips[i]) || !strips[i].skinVertices.empty()) {
			DebugPrintf("BAD STRIP IN THE WORLD: %i of %i\n", i, num);
			strips[i].vertices.clear();
			strips[i].indices.clear();
		}
		uint32 least = 255;
		for (uint32 j = 0; j < strips[i].vertices.size(); j++)
			least = Min(least, (uint32)strips[i].vertices[j].colour[3]);
		group[i] = strip[i].texture == 0xFFFF ? 0 : strip[i].texture * 4 + 1 + strip[i].decal * 2 + (least >= 128);
	}
	if (plain) // strips that look the same lie together, so they can be one draw (Replay.cpp)
		std::stable_sort(order.begin(), order.end(), [&](int32 a, int32 b) { return group[a] < group[b]; });
	for (int32 k = 0; k < num; k++) {
		const int32 i = order[k];
		gfx::Part &part = parts[i];
		part.firstIndex = all.indices.size();
		part.numIndices = 0;
		part.material = nil;
		part.group = plain ? group[i] : 0;
		uint32 first = firstVertex[i] = all.vertices.size();
		if (first + strips[i].vertices.size() > 0xFFFF)
			continue;
		all.vertices.insert(all.vertices.end(), strips[i].vertices.begin(), strips[i].vertices.end());
		for (uint32 j = 0; j < strips[i].indices.size(); j++)
			all.indices.push_back(strips[i].indices[j] + first);
		part.numIndices = strips[i].indices.size();
	}
	if (all.indices.empty())
		return nil;
	if (!plain)
		return gfx::CreateMesh(
			&all.vertices[0], all.vertices.size(), &all.indices[0], all.indices.size(), &parts[0], parts.size());
	// each strip has its own scale of the texture coordinates: multiplied here, so the strips with one texture are one
	// draw
	std::vector<gfx::PlainVertex> vertices(all.vertices.size());
	for (int32 i = 0; i < num; i++) {
		cTextureMatrix m;
		m.Set(HalfToFloat(strip[i].uvScale[0]) * 2.0f, 0.0f, HalfToFloat(strip[i].uvScale[1]) * 2.0f, 0.0f);
		const uint32 end = parts[i].numIndices ? firstVertex[i] + strips[i].vertices.size() : firstVertex[i];
		for (uint32 j = firstVertex[i]; j < end; j++) {
			const float *row = (const float *)m.m;
			const float u = all.vertices[j].uv[0] / 255.0f, v = all.vertices[j].uv[1] / 255.0f;
			vertices[j].v = all.vertices[j];
			vertices[j].uv[0] = row[0] * u + row[4] * v + row[8];
			vertices[j].uv[1] = row[1] * u + row[5] * v + row[9];
		}
	}
	JoinVertices(&vertices, &all.indices, &parts);
	if (all.indices.empty())
		return nil;
	gfx::Mesh *mesh =
		gfx::CreateMesh(&vertices[0], vertices.size(), &all.indices[0], all.indices.size(), &parts[0], parts.size());
	CityKeepModel(mesh, vertices, all.indices);
	return mesh;
}

// The next sector is known before it is drawn: its data need not be read through a second time in the tick of the
// change, or for each house of the same model. quick: a few words of the data, in case something else lies there now
struct sKnownHash {
	uint64 hash, quick;
};
static std::unordered_map<const void *, sKnownHash> gKnownHashes;
static bool gMakingReady; // only then they are written

static uint64
FindHash(const void *key, uint64 seed, const void *data, uint32 size)
{
	const uint8 *bytes = (const uint8 *)data;
	uint64 quick = Hash(seed, bytes, Min(size, (uint32)64));
	if (size > 192)
		quick = Hash(Hash(quick, bytes + (size / 2 & ~7), 64), bytes + (size - 64 & ~7), 64);
	std::unordered_map<const void *, sKnownHash>::iterator it = gKnownHashes.find(key);
	if (it != gKnownHashes.end() && it->second.quick == quick)
		return it->second.hash;
	const sKnownHash known = { Hash(seed, data, size), quick };
	if (gMakingReady)
		gKnownHashes[key] = known;
	return known.hash;
}

static sKeptObject *
GetModel(const sModelData *model, const void *const *textures)
{
	uint32 size = model->stripsSize;
	uint64 moving = 0;
	for (int32 i = 0; i < model->numStrips; i++) {
		size += model->strips[i].size;
		moving |= IsMoving(textures[i]);
	}
	const uint64 hash =
		FindHash(model, moving << 63 | (uint64)model->numStrips << 32 | model->stripsSize, model->strips, size);
	std::unordered_map<uint64, sKeptObject>::iterator it = gKeptObjects.find(hash);
	if (it != gKeptObjects.end())
		return &it->second;
	const uint64 from = StopClock();
	gfx::sWorkTime time(gfx::gWork.models);
	gfx::gWork.numModels++;
	gfx::Mesh *mesh = MakeModel(model, textures);
	gStops.models += StopClock() - from;
	gStops.numModels++;
	return KeepObject(hash, nil, mesh, size * 2);
}

static sKeptObject *
GetTexture(const uint32 *texture)
{
	const uint8 *pixels = FromDisc(texture[2]);
	const uint32 flags = texture[3], depth = flags >> 12 & 63,
				 first = (depth << ((flags & 63) + (flags >> 6 & 63))) >> 3;
	uint32 size = 0;
	for (uint32 i = 0; i < Max(flags >> 20 & 15, 1u); i++)
		size += first >> 2 * i;
	size += depth == 8 ? 1024 : 64; // the palette
	const uint64 hash = FindHash(texture, ~(uint64)flags, pixels, size);
	std::unordered_map<uint64, sKeptObject>::iterator it = gKeptObjects.find(hash);
	if (it != gKeptObjects.end())
		return &it->second;
	return KeepObject(hash, NativeRaster(pixels, flags), nil, (4u << ((flags & 63) + (flags >> 6 & 63))) * 4 / 3);
}

gfx::Mesh *
GetWorldMesh(sResource *resource)
{
	if (resource->allocation)
		return ((sWorldObject *)resource->allocation)->object->mesh;
	const sModelData *model = (const sModelData *)resource->data;
	std::vector<const void *> textures(model->numStrips + 1);
	for (int32 i = 0; i < model->numStrips; i++)
		if (model->strips[i].texture != 0xFFFF)
			textures[i] = cWorldStream::Instance()->m_level->GetResource(model->strips[i].texture)->data;
	return Use(resource, GetModel(model, &textures[0]))->mesh;
}

RslRaster *
GetWorldTexture(sResource *resource)
{
	if (resource->allocation)
		return ((sWorldObject *)resource->allocation)->object->raster;
	return Use(resource, GetTexture((const uint32 *)resource->data))->raster;
}

// The sector that comes next lies in its buffer for some seconds: its objects are made then, a few in each tick
struct sJob {
	const void *data;
	int32 model;
}; // model: first of gJobTextures, -1: a texture
static std::vector<sJob> gJobs; // the last one is next
static std::vector<const void *> gJobTextures;
// textures: first of gJobTextures
struct sPlaceJob {
	const sModelData *model;
	int32 textures;
	const sInstance *instance;
};
// after the objects: the models at their places in the pages of CityPages.cpp, or they are drawn one by one after the
// change
static std::vector<sPlaceJob> gPlaceJobs;
CVector GetSectorPosition(float x, float y); // WorldStream.cpp
// what the addresses in the jobs belong to: also the areas and the current sector, whose resources are entered in the
// level
struct sJobsFor {
	const sStreamedSector *place;
	const sSector *sector;
	int32 x, y, num, currentX, currentY;
	struct {
		const void *data;
		int32 x, y, active;
	} areas[3];
	bool operator==(const sJobsFor &o) const
	{
		for (int32 a = 0; a < 3; a++)
			if (areas[a].data != o.areas[a].data || areas[a].x != o.areas[a].x || areas[a].y != o.areas[a].y ||
				areas[a].active != o.areas[a].active)
				return false;
		return place == o.place && sector == o.sector && x == o.x && y == o.y && num == o.num &&
			currentX == o.currentX && currentY == o.currentY;
	}
};
static sJobsFor gJobsFor;

static sStreamedArea *
AreaOf(const sStreamedSector *sector) // nil: not there, or being replaced
{
	cWorldStream *stream = cWorldStream::Instance();
	for (int32 a = 0; a < 3; a++)
		if ((&stream->m_areas[a] != stream->m_streamArea || stream->IsStreamingComplete()) &&
			stream->m_areas[a].Is(sector->x / WORLDSTREAM_AREA_SIZE, sector->y / WORLDSTREAM_AREA_SIZE))
			return &stream->m_areas[a];
	return nil;
}

// not for what the game moves
static void
AddPlace(const std::unordered_map<int32, sJob> &models, int32 id, const sInstance *instance)
{
	std::unordered_map<int32, sJob>::const_iterator model = models.find(id);
	if (model == models.end() || instance->matrix || instance->GetId() < WORLDSTREAM_NUM_ANIMATED)
		return;
	const sPlaceJob place = { (const sModelData *)model->second.data, model->second.model, instance };
	gPlaceJobs.push_back(place);
}

static void
FindJobs(const sStreamedSector *from)
{
	cWorldStream *stream = cWorldStream::Instance();
	std::unordered_map<int32, const void *> data;
	if (sStreamedArea *area = AreaOf(from)) {
		const sAreaData *d = area->GetData();
		for (int32 k = 0; k < d->numResources; k++)
			data[d->resources[k].id] = d->resources[k].data;
	}
	for (int32 i = 0; i < from->numSectors; i++)
		if (from->sectors[i])
			for (int32 k = 0; k < from->sectors[i]->numResources; k++)
				data[from->sectors[i]->resources[k].id] = from->sectors[i]->resources[k].data;
	auto find = [&](int32 id) -> const void * {
		std::unordered_map<int32, const void *>::iterator found = data.find(id);
		return found != data.end() ? found->second : stream->m_level->GetResource(id)->data;
	};
	std::unordered_map<int32, bool> seen;
	std::unordered_map<int32, sJob> models;
	const sInstance *end = from->sectors[0]->passes[WORLDSTREAM_NUM_PASSES];
	for (const sInstance *instance = from->sectors[0]->passes[0]; instance != end; instance++) {
		const int32 id = instance->resource;
		if (id == 0)
			continue;
		if (seen[id]) {
			AddPlace(models, id, instance);
			continue;
		}
		seen[id] = true;
		const sModelData *model = (const sModelData *)find(id);
		if (model == nil)
			continue;
		const sJob job = { model, (int32)gJobTextures.size() };
		gJobs.push_back(job);
		models[id] = job;
		AddPlace(models, id, instance);
		for (int32 i = 0; i < model->numStrips; i++) {
			const int32 texture = model->strips[i].texture;
			gJobTextures.push_back(texture == 0xFFFF ? nil : find(texture));
			if (gJobTextures.back() == nil || seen[texture])
				continue;
			seen[texture] = true;
			const sJob another = { gJobTextures.back(), -1 };
			gJobs.push_back(another);
		}
		gJobTextures.push_back(nil);
	}
}

// for VCS_CITY=1
int32
CitySector()
{
	const sStreamedSector *s = cWorldStream::Instance()->m_current;
	return s ? s->x << 8 | (s->y & 0xFF) : -1;
}

void
PrepareNextSector() // once a tick
{
	gTick++;
	cWorldStream *stream = cWorldStream::Instance();
	const sStreamedSector *next = stream->m_next;
	if (!gfx::IsSimple() || stream->m_level == nil || stream->mFade != 0 || next == nil || next->x <= 0 ||
		!next->loaded || next->active || next->numSectors == 0 || next->sectors[0] == nil ||
		// its area was given up after a jump: the level has the resources of another one
		!stream->IsAreaAvailable(next->x / WORLDSTREAM_AREA_SIZE, next->y / WORLDSTREAM_AREA_SIZE)) {
		gJobs.clear();
		gPlaceJobs.clear();
		gJobsFor.sector = nil;
		return;
	}
	sJobsFor now = { next, next->sectors[0], next->x, next->y, next->numSectors, stream->m_current->x,
		stream->m_current->y };
	for (int32 a = 0; a < 3; a++) {
		sStreamedArea &area = stream->m_areas[a];
		now.areas[a] = { area.GetData(), area.x, area.y, area.active };
	}
	if (!(gJobsFor == now)) {
		gJobsFor = now;
		gJobs.clear();
		gJobTextures.clear();
		gPlaceJobs.clear();
		CityPrepare();
		gKnownHashes.clear();
		FindJobs(next);
	}
	gMakingReady = true;
	uint64 from = 0;
	// microseconds
	for (int32 done = 0; !gJobs.empty() && (gRealTime ? done == 0 || from == 0 || StopClock() - from < 2000 : done < 6);
		done++) {
		const sJob job = gJobs.back();
		gJobs.pop_back();
		if (job.model >= 0)
			GetModel((const sModelData *)job.data, &gJobTextures[job.model]);
		else
			GetTexture((const uint32 *)job.data);
		if (done == 0) // the first one may have to wait for the card
			from = StopClock();
	}
	if (gJobs.empty() && !gPlaceJobs.empty()) {
		const CVector at = GetSectorPosition(next->x, next->y);
		const CVuVector offset(-at.x, -at.y, -next->height, 0.0f);
		if (from == 0)
			from = StopClock();
		while (!gPlaceJobs.empty() && (!gRealTime || StopClock() - from < 2000)) {
			const sPlaceJob &job = gPlaceJobs.back();
			gfx::Mesh *mesh = GetModel(job.model, &gJobTextures[job.textures])->mesh;
			cVuMatrix world;
			memcpy((void *)&world, job.instance->ownMatrix, 64);
			if (mesh && !CityPreparePlace(mesh, world, offset))
				break;
			gPlaceJobs.pop_back();
		}
	}
	gMakingReady = false;
	DropUnused();
}

// ----- the strips of a model, for cWorldStream::RenderModel. With the short shaders those after the first one need no
// state of their own (Replay.cpp)
sWorldStrips::sWorldStrips(gfx::Mesh *m) : mesh(m), state(0), skipped(nil), done(false) {}

bool
sWorldStrips::DrawKept(const sModelStrip *strip, uint32 part, sResource *texture)
{
	done = false;
	if (state <= 0 || strip->decal || texture->allocation == nil ||
		!SubmitKept(start, mesh, part, ((sWorldObject *)texture->allocation)->object->raster))
		return false;
	skipped = strip;
	return done = true;
}

void
sWorldStrips::Start(const sModelStrip *strip, uint32 part, sResource *texture) // the state of this strip is set
{
	skipped = nil;
	if (state != 0 || mesh == nil || strip->decal)
		return;
	state = -1;
	const sShaderStages stages = GetShaderStages(GetCurrentShader());
	if (stages.environment)
		return;
	gfx::Constants constants;
	FillConstants(&constants, stages);
	if (!StartCity(&start, MakeGfxState(0, GetPrimitiveBits(0)), stages.bits & ~gfx::STAGE_FADE, constants))
		return;
	state = 1;
	IsSameCityState(true);
	done = SubmitKept(start, mesh, part, ((sWorldObject *)texture->allocation)->object->raster);
}

void
sWorldStrips::Draw(uint32 part)
{
	if (mesh && !done)
		DrawMeshPart(mesh, part);
	done = false;
}

// ----- a whole model that does not move
sWorldInstance::sWorldInstance(sInstance *i, sResource *resource)
	: instance(nil), mover(false), drawn(false), kept(false)
{
	if (i->matrix || resource->allocation == nil)
		return;
	mesh = ((sWorldObject *)resource->allocation)->object->mesh;
	if (mesh == nil)
		return;
	instance = i;
	memcpy((void *)&world, i->ownMatrix, 64);
	if (i->GetId() < WORLDSTREAM_NUM_ANIMATED) {
		mover = true;
		ReplayMover(i, i->ownMatrix, nil, nil);
	}
	kept = DrawKeptModel(i, i->resource, mesh, world);
}

sWorldInstance::~sWorldInstance()
{
	if (mover)
		ReplayMover(nil, nil, nil, nil);
	if (instance == nil || kept || !drawn || !IsKeepingModel(instance))
		return;
	cWorldStream *stream = cWorldStream::Instance();
	const sModelData *model = (const sModelData *)stream->m_level->GetResource(instance->resource)->data;
	static std::vector<sKeptPart> parts;
	parts.clear();
	for (int32 i = 0; i < model->numStrips; i++) {
		const sModelStrip *strip = &model->strips[i];
		sResource *texture = strip->texture != 0xFFFF ? stream->m_level->GetResource(strip->texture) : nil;
		if (strip->decal || texture == nil || texture->data == nil || texture->allocation == nil)
			return;
		const sKeptPart part = { (uint32)i, ((sWorldObject *)texture->allocation)->object->raster };
		parts.push_back(part);
	}
	if (!parts.empty())
		KeepModel(instance, instance->resource, mesh, world, &parts[0], parts.size());
}
