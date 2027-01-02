#pragma once
// CPU-side mesh metadata retains the fakersl ABI; rendering is native D3D9.
namespace rw { namespace gs9 {
using gl3::AttribDesc;
using gl3::InstanceData;
using gl3::InstanceDataHeader;
enum { ATTRIBTYPE_BYTE=0x1400, ATTRIBTYPE_UBYTE=0x1401, ATTRIBTYPE_SHORT=0x1402, ATTRIBTYPE_FLOAT=0x1406 };
enum UniformType { UNIFORM_VEC4, UNIFORM_MAT4 };
struct Shader {
	void *vs, *ps;
	unsigned mask;
	static Shader *create(const char *defines, int vertex, int pixel);
	void use();
	void destroy();
};
extern Shader *im2dOverrideShader;
bool init();
void shutdown();
void invalidateConstants();
int32 registerUniform(const char *, UniformType, int32);
void setUniform(int32, const void *);
void setAlphaReplace(bool32);
void setAlphaBlend(bool32);
void setAnisotropy(int32);
void setTexture(int32, Texture *);
InstanceDataHeader *createInstanceData(PrimitiveType, AttribDesc *, int32, const void *, int32, const uint16 *, int32);
void destroyInstanceData(InstanceDataHeader *);
void updateInstanceVertices(InstanceDataHeader *, uint32, uint32, const void *);
void updateInstanceIndices(InstanceDataHeader *, uint32, uint32, const uint16 *);
void setupVertexInput(InstanceDataHeader *);
void drawInst_simple(InstanceDataHeader *, InstanceData *);
void drawInstIndexedBy(InstanceDataHeader *, InstanceDataHeader *, uint32, uint32);
void im2DRenderIndexedPrimitiveCustom(PrimitiveType, AttribDesc *, int32, void *, int32, void *, int32);
}}
