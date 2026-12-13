#pragma once
// Alhambra Street and Andalucia Way. Shared by the opaque and cabin views.
namespace alhambraStone {
// Across the fountain frontage, from the 130.50,77.11 to 140.65,78.73
// survey stations. One laying direction, including the returns and repairs.
constant float2 origin = float2(140.65f,78.73f);
constant float2 along = float2(.987501f,.157611f);
constant float2 across = float2(-along.y,along.x);
inline float2 axes(float2 p) { return float2(dot(p,along),dot(p,across)); }

// A cusp and six courses. At radius r the previous two fans clip the
// available half-angle to pi/6 + asin(r/(2R)). Divide its mid-course arc
// into 3, 4, 7, 10, 13 and 16 setts, staggering the central head joints.
constant float R=.800f, halfWidth=.692820323f, rise=.400f;
constant float keyRadius=.164f, course=.106f;
constant float steps[]={1.f,.439762f,.363435f,.227156f,.172908f,.143969f,.126169f};

inline float2 coverage(float2 d,float halfGap,float2 span) {
    return saturate((halfGap-d)/span+.5f)-saturate((-halfGap-d)/span+.5f);
}

inline void apply(Pixel i,constant ViewData& view,float4 coarse,float4 fine,
                  thread float3& base,thread float& cavity,thread float3& n,thread float& rough) {
    if (i.mat!=Asphalt || i.dynamicObject) return;
    // Take gradients of the continuous eye-relative plane before the site
    // test, row selection and polar fold. Never differentiate the cell id.
    float2 dx=axes(dfdx(i.p.xz)), dy=axes(dfdy(i.p.xz));
    float3 world=view.eyeTime.xyz+i.p;
    // Roads.cpp gives only the nine mapped ways this pair of sRGB values.
    // Allow half interpolation error and the +3 mm asphalt repair overlays.
    if (any(abs(float3(i.colour)-float3(.214041f,.209442f,.200419f))>float3(.0006f,.0006f,.014f)) ||
        i.n.y<.999f || abs(world.y-.0015f)>.002f ||
        any(abs(world.xz-float2(137.5f,167.5f))>float2(62.5f,122.5f)) ||
        any(abs(i.uv*4.f-world.xz)>.003f)) return;

    float footprint=max(length(dx),length(dy));
    float reach=1-smoothstep(22.f,52.f,length(i.p));
    float pattern=(1-smoothstep(.062f,.164f,footprint))*reach;
    float cloud=coarse.r-.5f, pores=fine.a-.5f, grain=fine.g-.5f;
    // Retain the mean stone colour as the joints vanish, including when
    // no optional texture tiles are loaded. No residual bitumen or cracks.
    float3 stone=float3(.231f,.225f,.234f)*(1+.22f*cloud+.14f*(coarse.a-.5f));
    base=stone;
    cavity=1;
    n=float3(0,1,0);
    rough=.72f;
    if (pattern<=0) return;

    float2 st=axes(view.eyeTime.xz-origin)+axes(i.p.xz);
    st+=.018f*(coarse.ra-.5f)+.009f*(fine.ra-.5f);
    // The centres form an equilateral lattice. In any 400 mm strip the
    // previous row owns the part under its crown. Its curved edge cuts
    // both ends of every new course, without a straight tile boundary.
    int row=int(floor(st.y/rise));
    int col=2*int(floor(.5f*(st.x/halfWidth-float(row&1))+.5f))+(row&1);
    float2 q=st-float2(col*halfWidth,row*rise);
    int side=q.x<0 ? -1 : 1;
    float2 prev=q-float2(side*halfWidth,-rise);
    if (dot(prev,prev)<R*R) {
        q=prev;
        col+=side;
        --row;
    }
    float r=max(length(q),.00001f);
    float2 radial=q/r;
    float2 tangent=float2(radial.y,-radial.x);
    float2 fan=hashGrid(int2(col,row),4096)-.5f;
    int ring=clamp(int(floor((r-keyRadius)/course))+1,0,6);
    float count=float(max(3,3*ring-2));
    float angle=atan2(q.x,max(.00001f,q.y));
    float sector=angle/steps[ring]+.5f*count+.16f*fan.x;
    float head=round(sector);
    int index=ring ? clamp(int(floor(sector)),0,int(count)-1) : 0;
    float2 batch=hashGrid(int2(col*32+index,row*8+ring),8192)-.5f;

    // Signed distances in metres. At either clipped end use the actual
    // neighbouring arc and its gradient, also on the pale, unbroken key.
    float2 d=float2(r-keyRadius-round(max(0.f,(r-keyRadius)/course))*course,
                    ring && head>0 && head<count ? (sector-head)*steps[ring]*r : 1.f);
    float2 edge=q-float2(copysign(halfWidth,q.x),-rise);
    float edgeRadius=length(edge);
    if (edgeRadius-R<abs(d.x)) {
        d.x=edgeRadius-R;
        radial=edge/edgeRadius;
    }
    float2 span=max(float2(.0002f),abs(float2(dot(dx,radial),dot(dx,tangent)))+
                                    abs(float2(dot(dy,radial),dot(dy,tangent))));
    float face=(1-smoothstep(.021f,.087f,footprint))*pattern;
    float2 resolved=(1-smoothstep(.023f,.088f,span))*pattern;
    resolved.y*=face;
    float2 corner=saturate((.012f-abs(d.yx))/.009f)*resolved.yx;
    d=sign(d)*max(float2(0),abs(d)-corner*corner*.003f);
    float gap=.0026f+.0015f*pores;
    float bevel=.0042f+.0032f*pores+.0023f*batch.x*face;
    float2 seam=coverage(d,gap,span)*resolved;
    float2 plus=coverage(d-gap-.5f*bevel,.5f*bevel,span)*resolved;
    float2 minus=coverage(d+gap+.5f*bevel,.5f*bevel,span)*resolved;
    float joint=seam.x+seam.y-seam.x*seam.y;
    float lip=min(1-joint,max(plus.x+minus.x,plus.y+minus.y));

    float key=saturate(.5f+(keyRadius-r)/max(.001f,footprint))*
              saturate(.5f+(edgeRadius-R)/max(.001f,footprint))*pattern;
    // Pale chips on the exposed arris, with small worn patches on the face.
    // Reuse the filtered grain and pores already fetched by material().
    float worn=smoothstep(-.05f,.31f,pores+.59f*grain+.24f*batch.y);
    stone*=1+face*(.29f*batch.x+.31f*pores+.39f*grain)+.074f*fan.y*pattern;
    stone*=1+float3(.091f,.012f,-.096f)*batch.y*face;
    // A subpixel rim loses its bright chips before the contact line goes.
    float polish=1-.51f*smoothstep(.005f,.026f,footprint);
    stone*=1+key*(.47f+.31f*fan.x)+lip*(.19f+.76f*worn)*polish;
    base=stone*(1-joint*(.61f-.19f*pores));
    // Opposing chamfers cancel as their projected widths become subpixel.
    float2 slope=(minus-plus)*(.31f+.12f*batch.y*face);
    float2 tilt=radial*slope.x+tangent*slope.y+
                face*(batch*.047f+float2(grain,pores)*.104f);
    float2 normal=along*tilt.x+across*tilt.y;
    n=safeUnit(float3(normal.x,1,normal.y));
    rough=.72f+face*(.13f*batch.y+.083f*pores)-.054f*key-(.14f+.08f*worn)*lip+.17f*joint;
}

inline void rear(Pixel i,constant ViewData& view,thread float3& base,thread float3& n) {
    float cavity=1,rough=1;
    apply(i,view,float4(.5f),float4(.5f),base,cavity,n,rough);
}
} // namespace alhambraStone
