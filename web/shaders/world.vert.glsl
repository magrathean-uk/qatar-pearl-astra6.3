layout(location=0) in vec3 position;
layout(location=1) in vec2 tile;
layout(location=2) in vec3 normal;
layout(location=3) in float visibility;
layout(location=4) in vec4 rgbm;
uniform sampler2D objects;
uniform usampler2D starts;
uniform int baseDraw, pass;
out vec2 uv;
flat out int material;
#ifndef SHADOW
out vec3 p, n;
out vec4 tint;
flat out int bank;
#endif

void main() {
    int draw=baseDraw;
#ifdef MULTI
    draw+=gl_DrawID;
#endif
    int id=int(texelFetch(starts,ivec2(draw&1023,draw>>10),0).r)+gl_InstanceID;
    ivec2 at=ivec2((id&255)*4,id>>8);
    vec4 x=texelFetch(objects,at,0),y=texelFetch(objects,at+ivec2(1,0),0),z=texelFetch(objects,at+ivec2(2,0),0);
    mat3 basis=mat3(x.xyz,y.xyz,z.xyz);
    vec3 rel=basis*position+vec3(x.w,y.w,z.w);
    int m=int(rgbm.a+.5);
    uv=tile;
    material=m;
    if(m==Leaves && tile.x>=2. && tile.x<=3.) {
        float tip=1.-fract(uv.y*2.);
        float phase=dot(rel.xz+eye.xz,vec2(.88,.26));
        float wind=sin(time*1.72+phase)*.025+sin(time*2.43+phase*.48)*.016;
        rel.xz+=vec2(1.,.35)*(tip*tip*wind*smoothstep(.8,5.,eye.y+rel.y));
    }
#ifdef SHADOW
    vec3 clip=sunPosition(rel,pass);
    gl_Position=vec4(clip.xy,clip.z*2.-1.,1.);
#else
    vec4 t=texelFetch(objects,at+ivec2(3,0),0);
    vec3 l2=vec3(dot(x.xyz,x.xyz),dot(y.xyz,y.xyz),dot(z.xyz,z.xyz));
    n=normalize(basis*(normal/max(l2,vec3(1.e-12))));
    p=rel;
    tint=vec4(rgbm.rgb*(1./255.)*t.rgb,visibility);
    bank=max(0,int(t.w));
    if(m==Facade && bank>=2 && tile.y>=.5 && tile.y<=1. && tile.x>=0. && tile.x<=1.) {
        int pair=bank-2;
        bool right=(pair&65536)!=0?position.x>=0.:tile.x>=.5;
        bank=2+((pair>>(right?4:0))&15)+((pair>>8)&255)*16;
    } else bank=min(1,bank);
    float overscan=1.;
#ifdef REFLECTION
    rel.y=2.*view[4].w-rel.y;
    overscan=1.12;
#endif
    float depth=dot(rel,front.xyz)-(m==RoadMark?.003:0.);
    // Infinite reversed depth. Keep sub-centimetre road markings visible.
    gl_Position=vec4(vec2(dot(rel,east.xyz)/east.w,dot(rel,vertical.xyz)/vertical.w)/overscan,
                     2.*front.w-depth,depth);
    gl_Position.xy+=jitter*depth;
#endif
}
