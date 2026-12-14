#pragma once
// Dry carriageway top course. The scalar generation and response functions
// are shared verbatim with the portable material check.
#ifndef PEARL_AGGREGATE
#define PEARL_AGGREGATE 1
#endif

namespace aggregate {
inline bool enabled(bool dark, bool moving, uint width) {
    return PEARL_AGGREGATE && !dark && !moving && width>1u;
}

// Roads.cpp asphaltTint: cool grey with world UVs every four metres.
// Also used by the darker repair strips. Asphalt alone is ambiguous:
// Alhambra fans, Marsa paving and Medina inlays share that material ID.
inline bool road(float up, float facing, float red, float green, float blue, float uvError) {
    return up>.90f && facing>0.f && uvError<.004f &&
           red>.94f*green && red<green && blue>green && blue<1.11f*green;
}

// The footprint is measured on the continuous eye-relative plane. Retire
// even a narrow pixel when its long axis spans several whole stones.
inline float visibility(float xx, float xz, float yx, float yz, float distance) {
    float span=sqrt(xx*xx+xz*xz+yx*yx+yz*yz);
    float size=sqrt(abs(xx*yz-xz*yx));
    return (1.f-smoothstep(.007f,.019f,size))*(1.f-smoothstep(.024f,.068f,span))
          *(1.f-smoothstep(7.f,14.f,distance));
}

#if PEARL_AGGREGATE
enum { tileMM=1250 };
struct Chip {
    float height;     // millimetres above the binder
    float nx,nz;      // negative height derivatives, before normalisation
    float mineral;    // exposed face, controls reflectance and polish
};

// PCG output permutation. Independent bytes describe one whole stone,
// including its orientation, so a face has no per-texel random component.
inline uint permute(uint s) {
    uint v=((s>>((s>>28u)+4u))^s)*277803737u;
    return (v>>22u)^v;
}
inline float digit(uint v, uint shift) { return float((v>>shift)&255u)/255.f; }

// Stamp a tilted chip, clipping the top plane against four pairs of
// fractured edges. A higher face buries a lower one, including fines.
// Work in units of the grade's pitch until the final height comparison.
inline Chip lay(Chip bed, float u, float v, int count) {
    float x=u*count, z=v*count, pitch=float(tileMM)/count;
    int i=int(floor(x)), j=int(floor(z));
    for (int b=j-1;b<=j+1;++b) for (int a=i-1;a<=i+1;++a) {
        int col=(a+count)%count, row=(b+count)%count;
        uint key=uint(col+row*count+count*count);
        uint shape=permute(key*747796405u+2891336453u);
        float dx=(x-a)-digit(shape,0), dz=(z-b)-digit(shape,8);
        float w=.32f+.29f*digit(shape,16), h=w*(.61f+.37f*digit(shape,24));
        // The support fits inside a cell radius even at the widest corner.
        if (dx*dx+dz*dz>w*w+h*h) continue;
        uint cut=permute(shape+0xac73e129u);
        float angle=3.14159265f*digit(cut,0);
        float c=cos(angle), s=sin(angle);
        float r=c*dx+s*dz, t=c*dz-s*dx;
        float gap=w-abs(r), ex=r<0.f ? -1.f : 1.f, ez=0.f;
        if (h-abs(t)<gap) { gap=h-abs(t); ex=0.f; ez=t<0.f ? -1.f : 1.f; }
        float k=.70710678f;
        float bevel=w*(.69f+.41f*digit(cut,8))-k*abs(r+t);
        if (bevel<gap) { gap=bevel; ex=ez=r+t<0.f ? -k : k; }
        bevel=h*(.74f+.46f*digit(cut,16))-k*abs(r-t);
        if (bevel<gap) { gap=bevel; ex=r-t<0.f ? -k : k; ez=-ex; }
        if (gap<=0.f) continue;
        uint face=permute(cut+0x3fd2a537u);
        float tiltX=.082f*(digit(face,0)-.5f), tiltZ=.082f*(digit(face,8)-.5f);
        float top=.043f+.026f*digit(face,16)-dx*tiltX-dz*tiltZ;
        float side=.44f*gap;
        float height=pitch*min(top,side);
        if (height<=bed.height) continue;
        float mineral=.13f+.86f*digit(face,24);
        if (top<=side) bed={height,tiltX,tiltZ,mineral};
        else bed={height,.44f*(c*ex-s*ez),.44f*(s*ex+c*ez),.73f*mineral};
    }
    return bed;
}
inline Chip form(float u,float v) {
    Chip binder={0.f,0.f,0.f,.32f};
    return lay(lay(binder,u,v,100),u,v,250);
}

// After linear filtering. Keep the response centred on the measured tile
// mean. Only an exposed face can reach the low end of dry roughness.
inline float tone(float relief, float mineral) {
    return .215f*(relief-.228f)+.29f*(mineral-.438f);
}
inline float finish(float rough, float mineral, float weight) {
    float change=.080f*(.438f-mineral)+.003f-.083f*smoothstep(.82f,.98f,mineral);
    return max(.641f,rough+weight*change);
}

// Cross two long, shallow waves so neighbouring repeats disagree.
// Store offsets separately from world position to retain sub-mm detail.
struct Mapping { float u,v,ux,uz,vx,vz; };
inline Mapping mapping(float x,float z) {
    constexpr float ax=2.13f, az=3.07f, bx=3.51f, bz=-1.83f, amplitude=.036f;
    float cu,cv;
    float u=amplitude*sincos(ax*x+az*z,cu);
    float v=amplitude*sincos(bx*x+bz*z,cv);
    return {u,v,1.f+amplitude*cu*ax,amplitude*cu*az,amplitude*cv*bx,1.f+amplitude*cv*bz};
}

#ifdef __METAL_VERSION__
inline void apply(Pixel i, constant ViewData& view, texture2d<float> field,
                  thread float3& base, thread float3& n, thread float& rough) {
    if (i.mat!=Asphalt || is_null_texture(field) ||
        !enabled((view.pad0&night::flag)!=0u,i.dynamicObject!=0u,field.get_width())) return;
    float2 dx=dfdx(i.p.xz), dy=dfdy(i.p.xz);
    float range2=dot(i.p,i.p);
    if (range2>=14.f*14.f) return;
    float2 world=view.eyeTime.xz+i.p.xz;
    float2 error=abs(4.f*i.uv-world);
    if (!road(i.n.y,-dot(i.n,i.p),i.colour.r,i.colour.g,i.colour.b,max(error.x,error.y))) return;
    float weight=visibility(dx.x,dx.y,dy.x,dy.y,sqrt(range2));
    if (weight<=0.f) return;

    // The same Jacobian transforms the pixel axes and pulls slopes back
    // into world space. Reduce the eye by whole tiles for precision.
    Mapping warp=mapping(world.x,world.y);
    float2 du=float2(warp.ux,warp.uz), dv=float2(warp.vx,warp.vz);
    constexpr float metres=float(tileMM)*.001f;
    float2 origin=round(view.eyeTime.xz/metres)*metres;
    float2 uv=((view.eyeTime.xz-origin)+i.p.xz+float2(warp.u,warp.v))/metres;
    float4 f=field.sample(tiled,uv,gradient2d(float2(dot(du,dx),dot(dv,dx))/metres,
                                             float2(dot(du,dy),dot(dv,dy))/metres));
    float2 slope=(f.r-.5f)*du+(f.g-.5f)*dv;
    n=tangentBump(n,float3(slope.x,0,slope.y)*(.44f*weight));
    base*=1.f+weight*tone(f.b,f.a);
    rough=finish(rough,f.a,weight);
}
#endif
#endif
} // namespace aggregate

#if PEARL_AGGREGATE && defined(__METAL_VERSION__)
kernel void seedAggregate(texture2d<float,access::write> field [[texture(0)]],
                          uint2 pixel [[thread_position_in_grid]]) {
    float2 uv=(float2(pixel)+.5f)/float(field.get_width());
    aggregate::Chip c=aggregate::form(uv.x,uv.y);
    field.write(float4(.5f+c.nx,.5f+c.nz,c.height/1.28f,c.mineral),pixel);
}
#endif
