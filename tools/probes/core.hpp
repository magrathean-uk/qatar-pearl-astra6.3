#pragma once
#include <cmath>
#include <cstdint>
#ifdef __CUDACC__
#define HD __host__ __device__
#else
#define HD
#endif
namespace probes {
struct V {float x,y,z; HD V operator+(V b)const{return{x+b.x,y+b.y,z+b.z};} HD V operator-(V b)const{return{x-b.x,y-b.y,z-b.z};} HD V operator*(float s)const{return{x*s,y*s,z*s};} HD V operator/(float s)const{return{x/s,y/s,z/s};}};
HD inline float dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;} HD inline V cross(V a,V b){return{a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};} HD inline V unit(V a){float l=sqrtf(dot(a,a));return l>1e-12f?a/l:V{0,1,0};} HD inline V mul(V a,V b){return{a.x*b.x,a.y*b.y,a.z*b.z};}
HD inline float vmax(float a,float b){return a>b?a:b;} HD inline float vmin(float a,float b){return a<b?a:b;}
struct Vertex {V p,n,c;};
struct Triangle {uint32_t a,b,c,material;};
struct Node {V lo,hi;int left,right,start,count;};
struct Inst {V p,x,y,z,scale,tint,centre;float nearD,farD;int root;};
struct DeviceScene {const Vertex* vertices;const Triangle* triangles;const Node* blas;const Inst* instances;const Node* tlas;const uint32_t* order;int tlasRoot;};
struct Hit {float t;V normal,colour;uint32_t material;bool found;};
HD inline bool box(V o,V d,V lo,V hi,float maxT){float a=.001f,b=maxT;float os[3]={o.x,o.y,o.z},ds[3]={d.x,d.y,d.z},l[3]={lo.x,lo.y,lo.z},h[3]={hi.x,hi.y,hi.z};for(int j=0;j<3;j++){if(fabsf(ds[j])<1e-20f){if(os[j]<l[j]||os[j]>h[j])return false;continue;}float t=(l[j]-os[j])/ds[j],u=(h[j]-os[j])/ds[j];if(t>u){float q=t;t=u;u=q;}a=vmax(a,t);b=vmin(b,u);if(a>b)return false;}return true;}
HD inline bool intersect(V o,V d,V a,V b,V c,float& t,float& u,float& v){V e=b-a,f=c-a,p=cross(d,f);float det=dot(e,p);if(fabsf(det)<1e-9f)return false;float inv=1/det;V s=o-a;u=dot(s,p)*inv;if(u<0||u>1)return false;V q=cross(s,e);v=dot(d,q)*inv;if(v<0||u+v>1)return false;t=dot(f,q)*inv;return t>.012f;}
HD inline V local(V q,const Inst&i){return{dot(q,i.x)/i.scale.x,dot(q,i.y)/i.scale.y,dot(q,i.z)/i.scale.z};}
HD inline Hit trace(const DeviceScene&s,V o,V d,V observer,float limit,bool shadow=false){Hit hit{limit,{0,1,0},{0,0,0},0,false};if(s.tlasRoot<0)return hit;int stack[64],sp=0;stack[sp++]=s.tlasRoot;while(sp){const Node&node=s.tlas[stack[--sp]];if(!box(o,d,node.lo,node.hi,hit.t))continue;if(!node.count){if(sp+2>64)continue;stack[sp++]=node.left;stack[sp++]=node.right;continue;}for(int k=0;k<node.count;k++){const Inst&i=s.instances[s.order[node.start+k]];V dv=i.centre-observer;float dist=dot(dv,dv);if(dist<i.nearD*i.nearD||dist>=i.farD*i.farD)continue;V lo=local(o-i.p,i),ld=local(d,i);int bs[64],bp=0;bs[bp++]=i.root;while(bp){const Node&bn=s.blas[bs[--bp]];if(!box(lo,ld,bn.lo,bn.hi,hit.t))continue;if(!bn.count){if(bp+2>64)continue;bs[bp++]=bn.left;bs[bp++]=bn.right;continue;}for(int j=0;j<bn.count;j++){const Triangle&t=s.triangles[bn.start+j];const Vertex&a=s.vertices[t.a],&b=s.vertices[t.b],&c=s.vertices[t.c];float tt,u,v;if(!intersect(lo,ld,a.p,b.p,c.p,tt,u,v)||tt>=hit.t)continue;if(shadow)return {tt,{0,0,0},{0,0,0},t.material,true};V n=a.n*(1-u-v)+b.n*u+c.n*v;V wn=unit(i.x*(n.x/i.scale.x)+i.y*(n.y/i.scale.y)+i.z*(n.z/i.scale.z));if(dot(wn,d)>0)wn=wn*(-1);hit={tt,wn,mul(a.c*(1-u-v)+b.c*u+c.c*v,i.tint),t.material,true};}}}}return hit;}
HD inline float linear(float x){x=vmax(0,vmin(1,x));return x<=.04045f?x/12.92f:powf((x+.055f)/1.055f,2.4f);}
struct RGBA {uint8_t r,g,b,a;};
HD inline uint8_t quant(float x){return uint8_t(vmax(0.f,vmin(255.f,x*255.f+.5f)));}
HD inline RGBA shade(const DeviceScene&s,V pos,V dir,V sun){Hit h=trace(s,pos,dir,pos,1000);if(!h.found)return{0,0,0,0};V at=pos+dir*h.t;float nl=vmax(0,dot(h.normal,sun));bool blocked=nl>0&&trace(s,at+h.normal*.04f,sun,pos,1000,true).found;float y=h.normal.y;V sky={.57f*(.58f+.42f*y),.696f*(.58f+.42f*y),.872f*(.58f+.42f*y)};V bounce={.285f*(.69f-.49f*y),.225f*(.69f-.49f*y),.171f*(.69f-.49f*y)};V direct={1.73f*nl*(blocked?0:1),1.44f*nl*(blocked?0:1),1.088f*nl*(blocked?0:1)};V c={linear(h.colour.x),linear(h.colour.y),linear(h.colour.z)};V l=mul(c,sky+bounce+direct);return{quant(l.x/4),quant(l.y/4),quant(l.z/4),255};}
HD inline V rayAt(int x,int y,float ox,float oy){constexpr float pi=3.14159265358979323846f;float u=(x+ox)/128.f,v=(y+oy)/64.f,p=(u-.5f)*2*pi,t=v*pi;return{sinf(t)*cosf(p),cosf(t),sinf(t)*sinf(p)};}
HD inline V ray(int x,int y){return rayAt(x,y,.5f,.5f);}
HD inline RGBA renderPixel(const DeviceScene&s,V pos,int x,int y,V sun){int r=0,g=0,b=0,a=0;for(int j=0;j<4;j++){float ox=(j&1)?.75f:.25f,oy=(j&2)?.75f:.25f;RGBA p=shade(s,pos,rayAt(x,y,ox,oy),sun);r+=p.r;g+=p.g;b+=p.b;a+=p.a;}return{uint8_t((r+2)/4),uint8_t((g+2)/4),uint8_t((b+2)/4),uint8_t((a+2)/4)};}
} // namespace probes
