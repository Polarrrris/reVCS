// Vertices of a model as chains for the DMA controller, one chain per batch. Names of the classes and functions ours
#pragma once
#include "vertexformats.h"
#include "types.h"
// tags for the DMA controller and the vector unit
enum { DMA_CNT = 0x10000000, DMA_REF = 0x30000000, DMA_RET = 0x60000000 };
enum {
	VIF_FLUSHE = 0x10000000,
	VIF_MSCAL = 0x14000000,
	VIF_STMASK = 0x20000000,
	VIF_STROW = 0x30000000,
	VIF_UNPACK_V4_32 = 0x6C000000,
	VIF_UNPACK_V4_32_MASK = 0x7C000000
};
class CMatrix;
struct cVertexFormat;
struct tVertexStreams {
	void *positions, *normals, *colours, *uvs, *weights, *unk_14;
}; // 16 bytes per vertex each
class cVertexList {
public: // size 0xC
	uint32 m_numParts;
	void **m_parts;  // the chain of each batch
	void *m_buffer;
	cVertexList(uint32 numParts, void *buffer); // 0x17CE50
	uint32 GetNumParts();  // 0x17CE98
	void *GetPart(uint32 n); // 0x17CEA0
};
// 0x17C9E0
cVertexList *CreateVertexList(tVertexStreams *streams, uint32 numVertices, int32 format, cVertexFormat *layout);
class cMatrixState {
public: // size 0x50: a chain that loads a matrix and starts the program that prepares it
	uint64 m_dma;  // 0x00
	uint32 m_unpack; // 0x08
	float m_matrix[16]; // 0x0C
	uint32 m_start;  // 0x4C
	void Init();  // 0x2EA220
	void SetModelMatrix(CMatrix &matrix); // 0x2EA268
};
