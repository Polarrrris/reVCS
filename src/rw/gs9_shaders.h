#pragma once
// SM3 HLSL. Register ABI shared with gs9.cpp. 64 affine bones use 192 VS
// registers. Preserve GS transform, fog, lighting and alpha rules; the
// complete pixel shader uses a reduced texture filtering path.
static const char *gs9VS = R"(
float4 target : register(c0);
float4 place : register(c1);
float4 viewport : register(c2);
float4 v[28] : register(c16);
float4 shine[3] : register(c44);
float4 bones[192] : register(c48);
struct Input {
	float4 pos : POSITION0;
#ifndef COPY
	#ifdef SCREEN
		float3 uv : TEXCOORD0;
	#else
		float2 uv : TEXCOORD0;
		#ifndef WORLD
			float4 normal : NORMAL0;
		#endif
	#endif
	#ifndef WATER
		float4 col : COLOR0;
	#endif
	#ifdef SKIN
		float4 weight : BLENDWEIGHT0;
		float4 bone : BLENDINDICES0;
	#endif
#endif
};
struct Output {
	float4 pos : POSITION0;
	float3 stq : TEXCOORD0;
	float4 col : TEXCOORD1;
	float fog : TEXCOORD2;
	float2 reflectUV : TEXCOORD3;
	float4 front : TEXCOORD4;
	float4 sums : TEXCOORD5;
};
#ifdef SKIN
float3 Bone(int index, float4 p) {
	int i = index*3;
	return float3(dot(bones[i],p),dot(bones[i+1],p),dot(bones[i+2],p));
}
float3 Skin(Input a,float4 p) {
	return Bone((int)a.bone.x,p)*a.weight.x + Bone((int)a.bone.y,p)*a.weight.y +
		Bone((int)a.bone.z,p)*a.weight.z + Bone((int)a.bone.w,p)*a.weight.w;
}
#endif
Output main(Input a) {
	Output o = (Output)0;
#ifdef COPY
	o.pos=float4(a.pos.xy,0.5,1);
	o.stq=float3(a.pos.zw,1);
#elif defined(SCREEN)
	float2 p = all(target.zw==0.5) ? floor(a.pos.xy*16.0+1.0/64.0)/16.0+0.5 : a.pos.xy+target.zw;
	float z=1.01893939-a.pos.z*(1.89393939/1048576.0), t=16777216.0-a.pos.z;
	if(a.pos.z>=1048576.0) z=min(t,65536.0)*(0.0625/65536.0)+max(t-65536.0,0.0)*(0.0625/15663104.0)-1.0;
	o.pos=float4(p.x*target.x-1.0,1.0-p.y*target.y,saturate(z*0.5+0.5),1);
	o.stq=a.uv;
	o.col=a.col; o.fog=a.pos.w;
	#ifdef SIMPLE
		#ifdef FLAT
			o.stq.xy=a.uv.xy*place.xy+place.zw;
		#else
			o.stq.xy=a.uv.xy*place.xy+a.uv.z*place.zw;
		#endif
		o.col/=128.0; o.fog/=255.0;
	#else
		o.front=o.col; o.sums=float4(1,1,0,0);
	#endif
#else
	#ifdef WORLD
		float4 pos=float4(a.pos.xyz,1);
		float3 n=0;
	#else
		float4 pos=float4(a.pos.xyz*v[4].xyz+v[5].xyz,1);
		float3 n=a.normal.xyz;
	#endif
	float2 uv=a.uv/255.0;
	#ifdef WATER
		pos.xyz=a.pos.xyz; n*=128.0; uv=a.uv;
	#endif
	#ifdef SKIN
		pos=float4(Skin(a,pos),1);
		n=Skin(a,float4(n,0));
	#endif
	float4 p=v[0]*pos.x+v[1]*pos.y+v[2]*pos.z+v[3]*pos.w;
	float3 s=p.xyz;
	if(p.w>0 && all(target.zw==0.5)) s=float3(floor(p.xy/p.w*16)/16,floor(p.z/p.w))*p.w;
	s.xy+=target.zw*p.w;
	float z=p.w*1.01893939-s.z*(1.89393939/1048576.0);
	o.pos=float4(s.x*target.x-p.w,p.w-s.y*target.y,(z+p.w)*0.5,p.w);
	#ifdef PLAIN
		o.stq=float3(a.uv,1);
	#else
		o.stq=float3(v[6].xy*uv.x+v[7].xy*uv.y+v[8].xy,1);
	#endif
	float4 c=v[10];
	#ifdef COLOUR
		#ifndef WATER
			c=floor(min(a.col*v[11]+v[12],v[13]));
		#endif
	#endif
	#ifdef LIGHTS
		float4 b=max(v[14]*n.x+v[15]*n.y+v[16]*n.z,0);
		c.rgb=floor(min(v[17]*b.x+v[18]*b.y+v[19]*b.z+v[20]*b.w+v[21],v[22]).rgb);
	#endif
	#ifdef FADE
		c=float4(v[26].rgb,floor(clamp(p.w*v[27].x+v[27].y,v[27].z,v[27].w)));
	#endif
	#ifdef SHINE
		o.reflectUV=(v[23].xy*n.x+v[24].xy*n.y+v[25].xy*n.z+0.5)*shine[0].xy+shine[0].zw;
	#elif defined(REFLECTION)
		o.stq.xy=v[23].xy*n.x+v[24].xy*n.y+v[25].xy*n.z+0.5;
	#endif
	o.col=c; o.fog=clamp(p.w*v[9].x+v[9].y,0,255);
	#ifdef SIMPLE
		o.stq.xy=o.stq.xy*place.xy+place.zw;
		o.col/=128.0; if(v[9].w!=0) o.col.rgb=1;
		o.fog/=255.0;
	#else
		bool front=p.w>v[9].z;
		o.front=front ? c*p.w : 0;
		o.fog=front ? o.fog*p.w : 0;
		o.sums=front ? float4(p.w,1,0,0) : float4(0,0,0,1);
	#endif
#endif
	// D3D9 samples on integer centres; compensate for original half-pixel convention.
	o.pos.xy+=float2(-viewport.x,viewport.y)*o.pos.w;
	return o;
}
)";
static const char *gs9PS = R"(
sampler2D tex0 : register(s0);
sampler2D tex1 : register(s1);
float4 px[12] : register(c1);
float4 sm[4] : register(c13);
float4 shine[3] : register(c17);
float4 copyMode : register(c20);
float4 viewport : register(c21);
float4 texSize : register(c22);
struct Input {
	float3 stq : TEXCOORD0;
	float4 col : TEXCOORD1;
	float fog : TEXCOORD2;
	float2 reflectUV : TEXCOORD3;
	float4 front : TEXCOORD4;
	float4 sums : TEXCOORD5;
	float2 pos : VPOS;
};
bool Compare(float how,float a,float b){
	if(how==0) return false; if(how==1) return true; if(how==2) return a<b; if(how==3) return a<=b;
	if(how==4) return a==b; if(how==5) return a>=b; if(how==6) return a>b; return a!=b;
}
float Wrap(float v,float mode,float size,float lo,float hi){
	if(mode==0) return frac(v/size)*size;
	if(mode==1) return clamp(v,0,size-1);
	if(mode==2) return clamp(v,lo,hi);
	// Float-based bit extraction for GS region repeat (SM3 has no bitwise ALU).
	float result=0, bit=1;
	[loop] for(int j=0;j<10;j++){
		float a=frac(floor(v/bit)*0.5)*2;
		float b=frac(floor(lo/bit)*0.5)*2;
		float c=frac(floor(hi/bit)*0.5)*2;
		result+=max(a*b,c)*bit; bit*=2;
	}
	return result;
}
float4 main(Input i) : COLOR0 {
	float q=abs(i.stq.z)>1e-20 ? i.stq.z : 1e-20;
#ifdef COPY
	float4 c=tex2D(tex0,i.stq.xy);
	if(copyMode.x==1 && c.a<0.999) discard;
	if(copyMode.x==2) c.a=1;
	return c;
#elif defined(FLAT)
	float4 t=tex2D(tex0,i.stq.xy);
	return float4(t.rgb*i.col.rgb,(sm[1].x+sm[1].y*t.a)*i.col.a);
#elif defined(SIMPLE)
	float4 c=i.col;
	#ifdef TEXTURED
		#ifdef SCREEN
			float lod=min(sm[2].x+sm[2].y*log2(1.0/abs(q)),sm[2].z);
			float4 t=tex2Dlod(tex0,float4(i.stq.xy/q,0,max(lod,0)));
		#else
			float4 t=tex2D(tex0,i.stq.xy);
		#endif
		c=float4(t.rgb*c.rgb,(sm[1].x+sm[1].y*t.a)*c.a);
	#else
		c.rgb*=128.0/255.0;
	#endif
	#ifdef TEST
		clip((c.a-sm[1].w)*sm[2].w);
	#endif
	float3 colour=lerp(sm[3].rgb,saturate(c.rgb),max(i.fog,sm[1].z));
	#ifdef DIRECT
		#ifdef SHINE
			float4 refl=tex2D(tex1,i.reflectUV);
			float4 r=float4(refl.rgb*lerp(i.col.rgb,1.0,shine[1].z),(shine[2].x+shine[2].y*refl.a)*i.col.a);
			colour+=lerp(sm[3].rgb,saturate(r.rgb),max(i.fog,shine[1].y))*shine[1].x;
			return float4(colour,r.a);
		#else
			return float4(colour,c.a);
		#endif
	#else
		c.a=min(c.a,255.0/128.0);
		return float4(saturate(colour*(sm[0].x+sm[0].y*c.a)),saturate(sm[0].z+sm[0].w*c.a));
	#endif
#else
	float2 at=floor((i.pos+0.5)/px[11].xy);
	if(any(at<px[8].xy)||any(at>px[8].zw)) discard;
	float4 c=clamp(floor(i.sums.x>1e-10 ? i.front/i.sums.x+1.0/256.0 : i.col),0,255);
	if(px[0].z!=0){
		float2 uv=i.stq.xy/q*px[1].xy-px[11].zw;
		float2 whole=floor(uv);
		float2 wrapped=float2(Wrap(whole.x,px[1].z,px[1].x,px[2].x,px[2].y),
			Wrap(whole.y,px[1].w,px[1].y,px[2].z,px[2].w));
		float2 coord=(wrapped+frac(uv))*texSize.zw;
		float4 t;
		if(px[7].y!=0) t=tex2D(tex0,coord);
		else t=tex2Dlod(tex0,float4((wrapped+0.5)*texSize.zw,0,0));
		float alpha=t.a;
		t=floor(t*float4(255,255,255,px[4].z)+0.5);
		if(px[4].z==0) t=float4(floor(t.rgb/8)*8,alpha>0.998?128:0);
		float a=c.a, fun=px[0].x;
		if(fun==0){ c.rgb=min(floor(t.rgb*c.rgb/128),255); if(px[0].y!=0)c.a=min(floor(t.a*a/128),255); }
		else if(fun==1){ c.rgb=t.rgb; if(px[0].y!=0)c.a=t.a; }
		else { c.rgb=min(floor(t.rgb*c.rgb/128)+a,255); if(px[0].y!=0)c.a=fun==2?min(t.a+a,255):t.a; }
	}
	if(px[0].w!=0){ float fog=clamp(floor(i.sums.x>1e-10?i.fog/i.sums.x:i.fog),0,255); c.rgb=floor((c.rgb*fog+px[6].rgb*(255-fog))/256); }
	if(px[5].z!=0 && Compare(px[5].x,c.a,px[5].y)!=(px[5].z==1)) discard;
	if(px[5].w!=0 && (c.a>=128)!=(px[5].w==1)) discard;
	#ifdef EXACT
		float4 d=floor(tex2D(tex1,(i.pos+0.5)*viewport.xy)*float4(255,255,255,128)+0.5);
		float4 e=px[10];
		float3 a=e.x==0?c.rgb:e.x==1?d.rgb:0, b=e.y==0?c.rgb:e.y==1?d.rgb:0, dest=e.w==0?c.rgb:e.w==1?d.rgb:0;
		float factor=e.z==0?c.a:e.z==1?d.a:px[7].w;
		return float4(saturate((floor((a-b)*factor/128)+dest)/255),saturate(c.a/128));
	#else
		float factor=px[7].z!=0?c.a:px[7].w, kind=px[7].x, alpha=c.a/128;
		if(kind==1)c.rgb=min(floor(c.rgb*factor/128),255);
		else if(kind==2)alpha=factor/128;
		return float4(kind==3?float3(factor,factor,factor)/128:c.rgb/255,saturate(alpha));
	#endif
#endif
}
)";
