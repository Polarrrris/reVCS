// Native D3D9 backend for the GS submission layer. Uses librw's existing
// device, state cache, raster lifecycle and presentation.
#ifdef LCS_NATIVE_D3D9
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#define WITH_D3D
#include <windows.h>
#include <d3d9.h>
#include <d3dcompiler.h>
#include <rw.h>
#include <cstring>
#include <vector>
#include <unordered_map>
#include <string>
#include "gs9.h"
#include "gs9_shaders.h"

namespace rw { namespace gs9 {
using d3d::d3ddevice;
Shader *im2dOverrideShader;
static Shader *current;
static HMODULE compiler;
using CompileFn=decltype(&D3DCompile);
static CompileFn compileShader;
enum { PIXEL,TARGET,VERTEX,BONES,COPY,SIMPLE,PLACE,SHINE,NUM_UNIFORMS };
static const char *names[NUM_UNIFORMS]={"u_pixel","u_target","u_vertex","u_bones","u_copy","u_simple","u_place","u_shine"};
static unsigned counts[NUM_UNIFORMS]={12,1,28,64*4,1,4,1,3};
static float values[NUM_UNIFORMS][64*16];
static unsigned dirty=~0u;
static unsigned viewportWidth,viewportHeight,texWidth,texHeight;
static unsigned maxAniso=1;
static bool alphaReplace;
void invalidateConstants(){dirty=~0u;viewportWidth=viewportHeight=texWidth=texHeight=0;}

static void fail(const char *what,HRESULT hr){
	fprintf(stderr,"D3D9 GS: %s failed (0x%08lx)\n",what,(unsigned long)hr);
	abort();
}
bool init(){
	D3DCAPS9 caps={};
	if(FAILED(d3ddevice->GetDeviceCaps(&caps)) || caps.VertexShaderVersion<D3DVS_VERSION(3,0) ||
		caps.PixelShaderVersion<D3DPS_VERSION(3,0) || caps.MaxVertexShaderConst<240 ||
		!(caps.PrimitiveMiscCaps&D3DPMISCCAPS_SEPARATEALPHABLEND)){
		fprintf(stderr,"D3D9 GS requires Shader Model 3 and separate alpha blending.\n"); return false;
	}
	maxAniso=caps.MaxAnisotropy;
	D3DDEVICE_CREATION_PARAMETERS creation={};
	IDirect3D9 *api=nullptr;
	if(SUCCEEDED(d3ddevice->GetCreationParameters(&creation))&&SUCCEEDED(d3ddevice->GetDirect3D(&api))){
		D3DADAPTER_IDENTIFIER9 id={};
		if(SUCCEEDED(api->GetAdapterIdentifier(creation.AdapterOrdinal,0,&id)))
			fprintf(stderr,"Native Direct3D9 HAL: %s (%s), VS 3.0 / PS 3.0\n",id.Description,id.Driver);
		api->Release();
	}
	for(const wchar_t *dll:{L"d3dcompiler_47.dll",L"d3dcompiler_43.dll"}){
		compiler=LoadLibraryW(dll);
		if(compiler){compileShader=reinterpret_cast<CompileFn>(GetProcAddress(compiler,"D3DCompile")); if(compileShader)break; FreeLibrary(compiler);compiler=nullptr;}
	}
	if(!compileShader){fprintf(stderr,"D3D9 GS: d3dcompiler_47.dll or _43.dll is required.\n");return false;}
	invalidateConstants();return true;
}
int32 registerUniform(const char *name,UniformType type,int32 count){
	for(int i=0;i<NUM_UNIFORMS;++i)if(!strcmp(name,names[i])){
		if((unsigned)count*(type==UNIFORM_MAT4?4:1)!=counts[i])abort();
		return i;
	}
	abort();
}
void setUniform(int32 id,const void *data){
	if(id<0||id>=NUM_UNIFORMS)abort();
	size_t size=counts[id]*4*sizeof(float);
	if(memcmp(values[id],data,size)){memcpy(values[id],data,size);dirty|=1u<<id;}
}
static void uploadConstants(){
	// RW's stock fog constants occupy VS c14 and PS c0; GS registers do not overlap.
	D3DVIEWPORT9 vp={};
	if(SUCCEEDED(d3ddevice->GetViewport(&vp))&&vp.Width&&vp.Height&&(vp.Width!=viewportWidth||vp.Height!=viewportHeight)){
		viewportWidth=vp.Width;viewportHeight=vp.Height;
		float inv[4]={1.0f/vp.Width,1.0f/vp.Height,0,0};
		d3ddevice->SetVertexShaderConstantF(2,inv,1);d3ddevice->SetPixelShaderConstantF(21,inv,1);
	}
	Raster *r=(Raster*)GetRenderStatePtr(TEXTURERASTER);
	unsigned w=r?r->width:1,h=r?r->height:1;
	if(w&&h&&(w!=texWidth||h!=texHeight)){
		texWidth=w;texHeight=h;
		float size[4]={(float)w,(float)h,1.0f/w,1.0f/h};
		d3ddevice->SetPixelShaderConstantF(22,size,1);
	}
	unsigned pending=dirty&(current?current->mask:0);
	if(pending&(1u<<TARGET))d3ddevice->SetVertexShaderConstantF(0,values[TARGET],1);
	if(pending&(1u<<PLACE))d3ddevice->SetVertexShaderConstantF(1,values[PLACE],1);
	if(pending&(1u<<VERTEX))d3ddevice->SetVertexShaderConstantF(16,values[VERTEX],28);
	if(pending&(1u<<SHINE)){d3ddevice->SetVertexShaderConstantF(44,values[SHINE],3);d3ddevice->SetPixelShaderConstantF(17,values[SHINE],3);}
	if(pending&(1u<<BONES)){
		float rows[192][4];
		for(int i=0;i<64;++i)for(int j=0;j<3;++j)for(int k=0;k<4;++k)rows[i*3+j][k]=values[BONES][i*16+k*4+j];
		d3ddevice->SetVertexShaderConstantF(48,&rows[0][0],192);
	}
	if(pending&(1u<<PIXEL))d3ddevice->SetPixelShaderConstantF(1,values[PIXEL],12);
	if(pending&(1u<<SIMPLE))d3ddevice->SetPixelShaderConstantF(13,values[SIMPLE],4);
	if(pending&(1u<<COPY))d3ddevice->SetPixelShaderConstantF(20,values[COPY],1);
	dirty&=~pending;
}
static void *build(const std::string &src,bool vertex){
	ID3DBlob *code=nullptr,*errors=nullptr;
	const char *profile=vertex?"vs_3_0":"ps_3_0";
	HRESULT hr=compileShader(src.data(),src.size(),"reVCS GS9",nullptr,nullptr,"main",profile,
		D3DCOMPILE_OPTIMIZATION_LEVEL3,0,&code,&errors);
	if(FAILED(hr)){
		fprintf(stderr,"D3D9 %s compilation failed (0x%08lx): %s\n",profile,(unsigned long)hr,
			errors?(const char*)errors->GetBufferPointer():"no diagnostics");
		if(errors)errors->Release();if(code)code->Release();return nullptr;
	}
	if(errors)errors->Release();
	void *shader=vertex?d3d::createVertexShader(code->GetBufferPointer()):d3d::createPixelShader(code->GetBufferPointer());
	code->Release();return shader;
}
Shader *Shader::create(const char *defines,int vertex,int pixel){
	std::string d=defines;
	if(vertex==0)d+="#define COPY\n";
	if(vertex==1&&d.find("#define SCREEN")==std::string::npos)d+="#define SCREEN\n";
	Shader *s=new Shader{};
	s->mask=(1u<<TARGET)|(1u<<PLACE);
	if(vertex==2)s->mask|=1u<<VERTEX;
	if(d.find("#define SKIN")!=std::string::npos)s->mask|=1u<<BONES;
	if(d.find("#define SHINE")!=std::string::npos)s->mask|=1u<<SHINE;
	s->mask|=1u<<(pixel==0?COPY:pixel==3?PIXEL:SIMPLE);
	s->vs=build(d+gs9VS,true);s->ps=build(d+gs9PS,false);
	if(!s->vs||!s->ps){fprintf(stderr,"D3D9 shader variant: %s\n",d.c_str());s->destroy();return nullptr;}
	return s;
}
void Shader::use(){current=this;d3d::setVertexShader(vs);d3d::setPixelShader(ps);}
void Shader::destroy(){
	if(current==this){d3d::setVertexShader(nullptr);d3d::setPixelShader(nullptr);current=nullptr;}
	d3d::destroyVertexShader(vs);d3d::destroyPixelShader(ps);delete this;
}
void setAlphaReplace(bool32 on){alphaReplace=on!=0;}
void setAlphaBlend(bool32 on){d3d::setRenderState(D3DRS_ALPHABLENDENABLE,on!=0);}
void setAnisotropy(int32 most){
	if(maxAniso>1&&most>1){d3d::setSamplerState(0,D3DSAMP_MAXANISOTROPY,(unsigned)most>maxAniso?maxAniso:most);d3d::setSamplerState(0,D3DSAMP_MINFILTER,D3DTEXF_ANISOTROPIC);}
}
void setTexture(int32 stage,Texture *t){d3d::setTexture(stage,t);}
static void flush(){
	d3d::setRenderState(D3DRS_ALPHATESTENABLE,FALSE);
	d3d::setRenderState(D3DRS_SEPARATEALPHABLENDENABLE,alphaReplace);
	d3d::setRenderState(D3DRS_SRCBLENDALPHA,D3DBLEND_ONE);
	d3d::setRenderState(D3DRS_DESTBLENDALPHA,D3DBLEND_ZERO);
	d3d::setRenderState(D3DRS_BLENDOPALPHA,D3DBLENDOP_ADD);
	d3d::flushCache();uploadConstants();
}

// D3D9 has no signed BYTE4 declaration; widen only that attribute to SHORT4.
// Static world vertices remain 24 bytes. UVs occupy padded UBYTE4.
struct Layout {
	uint32 inStride=0,stride=0;
	struct Field{AttribDesc src;unsigned offset;D3DDECLTYPE type;unsigned bytes;};
	std::vector<Field> fields;
	void *decl=nullptr;
};
static std::unordered_map<std::string,Layout*> layouts;
static Layout *layout(AttribDesc *a,int n){
	std::string key;
	for(int i=0;i<n;++i){
		uint32 fields[]={a[i].index,(uint32)a[i].type,(uint32)a[i].normalized,(uint32)a[i].size,a[i].stride,a[i].offset};
		key.append((const char*)fields,sizeof(fields));
	}
	auto found=layouts.find(key);if(found!=layouts.end())return found->second;
	Layout *l=new Layout;l->inStride=a[0].stride;
	d3d9::VertexElement e[7]={};
	const uint8 usage[]={D3DDECLUSAGE_POSITION,D3DDECLUSAGE_TEXCOORD,D3DDECLUSAGE_COLOR,D3DDECLUSAGE_NORMAL,D3DDECLUSAGE_BLENDWEIGHT,D3DDECLUSAGE_BLENDINDICES};
	for(int i=0;i<n;++i){
		const auto &v=a[i]; Layout::Field field={v,l->stride,D3DDECLTYPE_UNUSED,0};
		switch(v.type){
		case ATTRIBTYPE_FLOAT:field.type=(D3DDECLTYPE)(D3DDECLTYPE_FLOAT1+v.size-1);field.bytes=v.size*4;break;
		case ATTRIBTYPE_SHORT:case ATTRIBTYPE_BYTE:field.type=D3DDECLTYPE_SHORT4;field.bytes=8;break;
		case ATTRIBTYPE_UBYTE:field.type=D3DDECLTYPE_UBYTE4;field.bytes=4;break;
		default:abort();
		}
		e[i]={0,(uint16)field.offset,(uint8)field.type,D3DDECLMETHOD_DEFAULT,usage[v.index],0};
		l->fields.push_back(field);l->stride+=field.bytes;
	}
	e[n]={0xFF,0,D3DDECLTYPE_UNUSED,0,0,0};
	l->decl=d3d9::createVertexDeclaration(e);
	if(!l->decl)fail("CreateVertexDeclaration",E_FAIL);
	layouts.emplace(key,l);return l;
}
static void convert(Layout *l,void *out,const void *in,unsigned n){
	for(unsigned i=0;i<n;++i){
		const uint8 *src=(const uint8*)in+i*l->inStride;
		uint8 *dst=(uint8*)out+i*l->stride;
		for(const auto &f:l->fields){
			const uint8 *a=src+f.src.offset;uint8 *b=dst+f.offset;
			if(f.src.type==ATTRIBTYPE_BYTE){int16 s[4]={};for(int j=0;j<f.src.size;++j)s[j]=(int8)a[j];memcpy(b,s,8);}
			else if(f.src.type==ATTRIBTYPE_UBYTE){memset(b,0,4);memcpy(b,a,f.src.size);}
			else memcpy(b,a,f.bytes);
		}
	}
}
struct MeshGPU{Layout *layout;IDirect3DVertexBuffer9 *vb=nullptr;IDirect3DIndexBuffer9 *ib=nullptr;};
static std::unordered_map<InstanceDataHeader*,MeshGPU> meshes;
static MeshGPU &gpu(InstanceDataHeader *h){auto it=meshes.find(h);if(it==meshes.end())abort();return it->second;}
InstanceDataHeader *createInstanceData(PrimitiveType type,AttribDesc *a,int32 na,const void *vertices,int32 nv,const uint16 *indices,int32 ni){
	InstanceDataHeader *h=rwNewT(InstanceDataHeader,1,MEMDUR_EVENT|ID_GEOMETRY);
	memset(h,0,sizeof(*h));
	// Not stock D3D9 Geometry data. RslPlugins owns destruction.
	h->platform=PLATFORM_GL3;h->numMeshes=1;h->primType=type==PRIMTYPETRISTRIP?D3DPT_TRIANGLESTRIP:D3DPT_TRIANGLELIST;
	h->totalNumVertex=nv;h->totalNumIndex=ni;h->numAttribs=na;
	h->attribDesc=rwNewT(AttribDesc,na,MEMDUR_EVENT|ID_GEOMETRY);memcpy(h->attribDesc,a,na*sizeof(*a));
	h->inst=rwNewT(InstanceData,1,MEMDUR_EVENT|ID_GEOMETRY);memset(h->inst,0,sizeof(*h->inst));
	h->inst->numIndex=ni;h->inst->numVertices=nv;
	MeshGPU m{};m.layout=layout(a,na);
	if(nv){
		HRESULT hr=d3ddevice->CreateVertexBuffer(nv*m.layout->stride,D3DUSAGE_WRITEONLY,0,D3DPOOL_MANAGED,&m.vb,nullptr);
		if(FAILED(hr))fail("CreateVertexBuffer",hr);
	}
	if(ni){
		HRESULT hr=d3ddevice->CreateIndexBuffer(ni*sizeof(uint16),D3DUSAGE_WRITEONLY,D3DFMT_INDEX16,D3DPOOL_MANAGED,&m.ib,nullptr);
		if(FAILED(hr))fail("CreateIndexBuffer",hr);
	}
	meshes.emplace(h,m);
	if(vertices&&nv)updateInstanceVertices(h,0,nv*a[0].stride,vertices);
	if(indices&&ni)updateInstanceIndices(h,0,ni*sizeof(uint16),indices);
	return h;
}
void updateInstanceVertices(InstanceDataHeader *h,uint32 off,uint32 size,const void *data){
	if(!size)return;auto &m=gpu(h);auto *l=m.layout;
	if(off%l->inStride||size%l->inStride||uint64(off)+size>uint64(h->totalNumVertex)*l->inStride)abort();
	unsigned first=off/l->inStride,n=size/l->inStride;void *dst=nullptr;
	HRESULT hr=m.vb->Lock(first*l->stride,n*l->stride,&dst,0);if(FAILED(hr))fail("vertex lock",hr);
	convert(l,dst,data,n);m.vb->Unlock();
}
void updateInstanceIndices(InstanceDataHeader *h,uint32 off,uint32 size,const uint16 *data){
	if(!size)return;if(uint64(off)+size>uint64(h->totalNumIndex)*2)abort();auto &m=gpu(h);void *dst=nullptr;
	HRESULT hr=m.ib->Lock(off,size,&dst,0);if(FAILED(hr))fail("index lock",hr);memcpy(dst,data,size);m.ib->Unlock();
}
void destroyInstanceData(InstanceDataHeader *h){
	if(!h)return;auto &m=gpu(h);
	d3d::setStreamSource(0,nullptr,0,0);d3d::setIndices(nullptr);
	if(m.vb)m.vb->Release();if(m.ib)m.ib->Release();meshes.erase(h);
	rwFree(h->attribDesc);rwFree(h->inst);rwFree(h);
}
void setupVertexInput(InstanceDataHeader *h){
	auto &m=gpu(h);d3d::setVertexDeclaration(m.layout->decl);d3d::setStreamSource(0,m.vb,0,m.layout->stride);d3d::setIndices(m.ib);
}
static unsigned primitives(D3DPRIMITIVETYPE t,unsigned n){
	switch(t){case D3DPT_LINELIST:return n/2;case D3DPT_LINESTRIP:return n>1?n-1:0;case D3DPT_TRIANGLELIST:return n/3;case D3DPT_TRIANGLESTRIP:case D3DPT_TRIANGLEFAN:return n>2?n-2:0;default:return n;}
}
static void draw(InstanceDataHeader *h,unsigned first,unsigned num){
	if(!current||!num)return;auto type=(D3DPRIMITIVETYPE)h->primType;unsigned n=primitives(type,num);if(!n)return;
	flush();d3ddevice->DrawIndexedPrimitive(type,0,0,h->totalNumVertex,first,n);
}
void drawInst_simple(InstanceDataHeader *h,InstanceData *i){setupVertexInput(h);draw(h,i->offset/2,i->numIndex);}
void drawInstIndexedBy(InstanceDataHeader *h,InstanceDataHeader *indices,uint32 first,uint32 n){
	setupVertexInput(h);d3d::setIndices(gpu(indices).ib);draw(h,first,n);
}
void im2DRenderIndexedPrimitiveCustom(PrimitiveType type,AttribDesc *a,int32 na,void *vertices,int32 nv,void *indices,int32 ni){
	if(!im2dOverrideShader||nv<=0||ni<=0)return;
	static const D3DPRIMITIVETYPE types[]={D3DPT_POINTLIST,D3DPT_LINELIST,D3DPT_LINESTRIP,D3DPT_TRIANGLELIST,D3DPT_TRIANGLESTRIP,D3DPT_TRIANGLEFAN,D3DPT_POINTLIST};
	D3DPRIMITIVETYPE t=types[type];unsigned n=primitives(t,ni);if(!n)return;
	Layout *l=layout(a,na);static std::vector<uint8> scratch;scratch.resize(nv*l->stride);convert(l,scratch.data(),vertices,nv);
	// UP draws clear stream 0 and indices; synchronize librw's cache first.
	d3d::setStreamSource(0,nullptr,0,0);d3d::setIndices(nullptr);d3d::setVertexDeclaration(l->decl);
	im2dOverrideShader->use();flush();
	d3ddevice->DrawIndexedPrimitiveUP(t,0,nv,n,indices,D3DFMT_INDEX16,scratch.data(),l->stride);
}
void shutdown(){
	d3d::setVertexDeclaration(nullptr);d3d::setStreamSource(0,nullptr,0,0);d3d::setIndices(nullptr);
	for(auto &entry:meshes){if(entry.second.vb)entry.second.vb->Release();if(entry.second.ib)entry.second.ib->Release();}
	for(auto &entry:layouts){d3d9::destroyVertexDeclaration(entry.second->decl);delete entry.second;}
	layouts.clear();
	if(!meshes.empty())fprintf(stderr,"D3D9 GS: %zu meshes still live at shutdown\n",meshes.size());
	meshes.clear();
	if(compiler)FreeLibrary(compiler);compiler=nullptr;compileShader=nullptr;
}
}}
#endif
