#pragma once

// Fixed architectural lights in map metres, for the existing night passes.
// All directions within a lighting calculation use the receiver's frame.
namespace regisGlow {
constant float3 island = float3(-607.50f,12.45f,68.40f);
constant float3 hall = float3(-585.f,12.45f,82.25f);
constant float3 canopy = float3(-614.44f,12.45f,90.41f);
constant float3 ivory = float3(1.f,.844f,.615f);
constant float3 honey = float3(1.f,.647f,.313f);

inline float2 local(float2 d,float2 axis) {
    return float2(dot(d,axis),dot(d,float2(-axis.y,axis.x)));
}
inline float2 east(float2 d) { return local(d,normalize(float2(-1,4))); }
inline float fade(float a,float b,float x) { return 1.f-smoothstep(a,b,x); }
inline float reach(float3 d,float radius) {
    return sq(saturate(1.f-dot(d,d)/sq(radius)));
}
inline float lobe(float3 n,float3 eye,float3 l,float width) {
    float nh=saturate(dot(n,safeUnit(l+eye)));
    return sq(width/(width+1.f-nh));
}

// The six glass leaves are the lobby, even when a particular room seed
// would be dark. Test the whole pane at its first corner in paneKey.
inline bool lobbyGlass(float3 world,float3 n) {
    float3 p=world-hall;
    if (p.y<.1f || p.y>2.67f || abs(p.x)>5.f || abs(p.z)>5.5f) return false;
    float2 q=east(p.xz);
    return abs(q.y+3.161f)<.025f && abs(q.x)<4.25f && east(n.xz).y>.96f;
}

struct Surface {
    float3 n,eye,base;
    uint m;
    float rough;
    // A broad fitting with finite radius. Light and rough reflection fall
    // off together. The two-sided foliage term represents transmission.
    float3 lamp(float3 d,float power,float radius,float size) const {
        float d2=dot(d,d);
        if (d2>=sq(radius)) return 0;
        float3 l=safeUnit(d);
        float nl=dot(n,l);
        float3 response=base*saturate(nl);
        if (m==Leaves) response=base*(.23f+.62f*abs(nl));
        else if (m==Paint || m==Pavers || m==Stone) {
            bool car=m==Paint;
            float rim=.16f+.84f*pow5(1.f-saturate(dot(n,eye)));
            float spec=lobe(n,eye,l,car ? .012f : .003f+.012f*rough*rough);
            float gloss=car ? .91f : .12f+.92f*smoothstep(.52f,.9f,n.y);
            response=response*(car ? .47f : 1.f)+rim*spec*gloss*sqrt(saturate(nl));
        }
        return response*(power*reach(d,radius)/(d2+size*size));
    }
    Surface rotate(float2 axis) const {
        float2 a=local(n.xz,axis),b=local(eye.xz,axis);
        return {float3(a.x,n.y,a.y),float3(b.x,eye.y,b.y),base,m,rough};
    }
};

// RegisMonuments::sculpture, including the long swept tips on the far cast.
// Project from the gallery and cross-light the cheek from the planted rim.
// Both beams converge near the brow. The broad return from the pale stone
// is strongest on the underside. Retain the casting's patina and dark iris.
inline float3 falcon(float3 world,Surface s) {
    float3 p=world-float3(-604.2f,0,68.1f);
    float2 q=local(p.xz,float2(-.6f,.8f));
    if (p.y<14.65f || p.y>22.5f || q.x < -5.5f || q.x>3.3f || abs(q.y)>3.3f) return 0;
    float3 key=safeUnit(float3(-616.44f,21.f,42.f)-world);
    float3 low=safeUnit(float3(-611.2f,13.32f,72.8f)-world);
    float3 rim=safeUnit(hall+float3(0,5.93f,0)-world);
    float beam=exp2(-sq((q.x-.45f)*.235f)-sq((p.y-20.8f)*.239f));
    float brow=exp2(-sq((q.x-1.62f)*.65f)-sq((p.y-21.14f)*.89f));
    float foot=smoothstep(14.82f,17.21f,p.y);
    float a=saturate(dot(s.n,key)),b=saturate(dot(s.n,low)),c=saturate(dot(s.n,rim));
    float3 bronze=(.35f*sqrt(s.base)+2.04f*s.base)*float3(1.f,.95f,.85f);
    bronze.g=min(bronze.g,.94f*bronze.r);
    float3 light=bronze*(ivory*(.06f+.28f*foot+.37f*saturate(-s.n.y))+
                 float3(1,.78f,.48f)*(beam*(1.42f*a+2.21f*b)+foot*(.65f*b+1.07f*c)));
    light+=bronze*float3(1,.82f,.36f)*brow*(.7f*a+1.38f*b+.41f*c);
    float width=.012f+.14f*sq(s.rough);
    float gloss=beam*(a*lobe(s.n,s.eye,key,width)+1.4f*b*lobe(s.n,s.eye,low,width))
               +.89f*c*lobe(s.n,s.eye,rim,width);
    return light+float3(1,.79f,.51f)*gloss*(.23f+bronze*2.6f);
}

// Fittings set just inside the 7.14 m planting limit. Fold into an octant
// to visit the adjacent two heads only. At a seam the omitted lamp is
// already outside its throw. The kerb and the carriageway share this pool.
inline float3 garden(float3 p,Surface s) {
    float r2=dot(p.xz,p.xz);
    if (r2>sq(13.5f) || p.y>7.8f) return 0;
    float3 light=0;
    if (s.m==Stone && p.y>.07f && p.y<2.54f && r2<sq(6.7f)) {
        // Two soft spots 2 m in front of the taper, then a weaker return.
        float3 a=float3(-.61f,.84f,-4.14f)-p,b=float3(-2.2f,.8f,.72f)-p;
        float rise=.117f+1.75f*smoothstep(.42f,2.75f,p.y);
        light+=float3(1,.99f,.87f)*rise*(s.lamp(a,8.8f,7.f,1.6f)+s.lamp(b,8.2f,7.f,1.6f)
                       +s.lamp(float3(6.53f,2.9f,.91f)-p,5.8f,8.f,2.f));
    }
    if (s.m==Leaves || s.m==Bark) {
        // Split olive and bougainvillea, offset to graze the trunks.
        float3 a=float3(-1.08f,.46f,5.15f)-p,b=float3(-1.21f,.51f,-5.16f)-p;
        float lift=smoothstep(.35f,1.68f,p.y);
        light+=float3(1,.95f,.79f)*lift*(s.lamp(a,68.f,7.2f,2.1f)+s.lamp(b,17.f,6.9f,2.1f));
        light+=ivory*s.lamp(float3(-2.6f,1.56f,2.27f)-p,9.f,6.f,1.8f);
    }
    if (r2>sq(2.f)) {
        float2 side=select(float2(-1),float2(1),p.xz>=0);
        float2 axis=abs(p.x)>abs(p.z) ? float2(side.x,0) : float2(0,side.y);
        float3 a=float3(axis.x*6.84f,.75f,axis.y*6.84f)-p;
        float3 b=float3(side.x*4.84f,.75f,side.y*4.84f)-p;
        light+=ivory*(s.lamp(a,2.54f,4.6f,1.17f)+s.lamp(b,2.12f,4.6f,1.13f));
        // The inner collars sit down amongst the flowers. Small patches
        // of foliage close to the lenses catch a sharper white core.
        if (s.m==Leaves)
            light+=float3(1,.98f,.78f)*(s.lamp(a,1.4f,1.08f,.26f)+s.lamp(b,.95f,1.18f,.27f));
    }
    return light;
}

inline float3 entrance(float3 p,Surface s) {
    // LandmarksArrival::hall. x runs along the inscription. +z faces out.
    float2 q=east(p.xz);
    p.xz=q;
    s=s.rotate(normalize(float2(-1,4)));
    float x=abs(p.x);
    if (s.m==Glass) {
        float u=abs(x-3.089f*round(x/3.089f));
        float jamb=smoothstep(.02f,.19f,u)*fade(.94f,1.16f,u);
        float glow=.83f+.64f*jamb+.79f*smoothstep(.26f,2.54f,p.y);
        return float3(1,.735f,.365f)*glow*saturate(s.n.z);
    }
    // The actual 76/82 mm fillets carry their own glyph and void coverage.
    // Keep the sides dark and let the existing lens diffusion soften the edge.
    if (s.m==Metal && x<2.68f && p.y>6.83f && p.y<11.14f) {
        float face=smoothstep(.53f,.95f,s.n.z)*fade(.014f,.043f,abs(p.z-.113f));
        return float3(3.9f,3.31f,2.48f)*face*smoothstep(.06f,.27f,s.base.r);
    }
    float3 light=0;
    if (p.z<.5f && p.z> -3.58f && x<6.9f && p.y>0) {
        float wall=fade(6.24f,6.9f,x)*fade(.24f,.5f,p.z)*smoothstep(-3.58f,-3.32f,p.z);
        float letters=exp2(-sq(x*.41f)-sq((p.y-7.78f)*.83f));
        float crest=exp2(-sq(x*.82f)-sq((p.y-9.96f)*.85f));
        light+=ivory*s.base*(.066f+.18f*letters+.158f*crest)*wall*saturate(s.n.z);
    }
    // Warm soffit, reflected door light, spill onto the real stone fan.
    if (p.y<7.2f && p.z> -3.75f) {
        float3 door=float3(0,2.73f,-1.47f)-p;
        float3 doorSide=float3(copysign(3.21f,p.x),2.04f,-1.27f)-p;
        float open=fade(4.42f,5.3f,x)*smoothstep(-3.75f,-3.3f,p.z);
        light+=float3(1,.76f,.43f)*open*(s.lamp(door,10.f,9.5f,2.5f)+
                    s.lamp(doorSide,5.f,7.4f,1.9f)*smoothstep(0.f,2.5f,x));
        float3 pot=float3(copysign(5.87f,p.x),.5f,2.29f)-p;
        light+=ivory*s.lamp(pot,s.m==Leaves || s.m==Bark ? 17.f : 3.1f,7.f,1.72f)*smoothstep(0.f,2.f,x);
    }
    return light;
}

// LandmarksArrival::Colonnade::row. Undo the reduced widths on the
// rooms and north runs before locating the cove and the flanking piers.
enum Row { Lobby, South, Rooms, North };
inline float3 arcade(float3 world,Surface s,float2 a,float2 b,Row run) {
    float2 axis=normalize(b-a);
    float2 q=local(world.xz-a,axis);
    float len=length(b-a),h=world.y-island.y;
    if (q.x< -3 || q.x>len+3 || q.y< -2.7f || q.y>8 || h>9) return 0;
    float count=run==Lobby ? 6.f : run==South ? 13.f : run==North ? 6.236f : 4.352f;
    float pitch=len/count;
    float along=clamp(q.x,0.f,len);
    float u=along/pitch;
    if (run==North || run==Rooms) {
        float k=run==North ? .618f : .676f;
        float a0=run==North ? 1.f : 2.f, a1=run==North ? 4.618f : 3.676f;
        if ((u>=a0 && u<a0+k) || (u>=a1 && u<a1+k)) pitch*=k;
        u+=(1.f-k)*(saturate((u-a0)/k)+saturate((u-a1)/k));
    }
    float edge=fade(0.f,3.f,max(-q.x,q.x-len))*smoothstep(-2.7f,-2.36f,q.y)
              *fade(6.f,8.f,q.y)*fade(8.45f,9.f,h);
    s=s.rotate(axis);
    float x=(fract(u)-.5f)*pitch;
    float pier=(round(u)-u)*pitch+along-q.x;
    // Concealed amber source inside the opening and a cooler narrow
    // grazer outside. The side falloffs meet at zero between fittings.
    float shade=.79f+.21f*cos(u*2.35f);
    float cove=fade(.22f,.5f,abs(x)/pitch);
    float shaft=fade(.04f,.5f,abs(round(u)-u));
    if (s.m==Glass) {
        // Reflect light inside the recessed transoms. Glass in the valet
        // bays, on the balcony lines and in rooms behind stays independent.
        float pane=fade(.045f,.094f,abs(q.y+2.292f))*fade(5.52f,5.61f,h);
        float bounce=.026f+cove*(.047f+.23f*smoothstep(.48f,4.41f,h));
        return honey*(pane*shade*edge*bounce*saturate(s.n.z));
    }
    float3 inside=s.lamp(float3(-x,3.56f-h,-1.13f-q.y),9.5f,8.f,1.86f);
    float3 front=s.lamp(float3(pier,.48f-h,1.08f-q.y),5.1f,9.f,1.65f);
    float3 light=honey*inside*cove+ivory*front*shaft;
    // Indirect light from the exposed stone around each opening. Keep
    // dark bronze transoms, shadowed returns and the undersides distinct.
    float facing=saturate(s.n.z*.72f-s.n.y*.28f);
    float spill=fade(.1f,2.7f,abs(q.y))*(.071f+.068f*shaft+.13f*cove);
    light+=ivory*s.base*(facing*spill);
    return light*(edge*shade);
}

// Caps::place uses the same copper shell and travertine ribs at three
// scales. Only those raised, much paler Metal pipes have an ivory core.
inline float3 lantern(float3 d,Surface s,float scale) {
    d/=scale;
    float r2=dot(d.xz,d.xz);
    if (r2>20.f || d.y<-.18f || d.y>4.98f) return 0;
    float3 outward=safeUnit(float3(d.x,1.92f*(d.y-.592f),d.z));
    float facing=saturate(dot(s.n,outward));
    float rib=s.m==Metal ? smoothstep(.21f,.344f,s.base.g) : 0.f;
    return ivory*(rib*2.91f*smoothstep(0.f,.53f,facing)+
                  s.base*(.27f*facing*fade(.4f,4.98f,d.y)));
}

inline float3 portico(float3 world,Surface s) {
    float3 p=world-canopy;
    if (dot(p.xz,p.xz)>sq(18.f) || p.y>13.3f) return 0;
    if (p.y>7.45f) return lantern(p-float3(0,7.202f,0),s,1.202f);
    float2 axis=normalize(float2(-10.45f,-4.53f));
    p.xz=local(p.xz,axis);
    s=s.rotate(axis);
    // Four square piers at (+/-5.695, +/-5.695), two outer screens
    // each. Fold the vectors too, so their feet catch the same light as
    // the paving. Each grazer dies out before reaching the next pier.
    float2 side=select(float2(-1),float2(1),p.xz>=0);
    float3 pier=float3(side.x*5.695f,.66f,side.y*5.695f);
    float3 a=pier+float3(1.28f*side.x,0,0)-p;
    float3 b=pier+float3(0,0,1.28f*side.y)-p;
    float3 light=ivory*(s.lamp(a,4.1f,5.65f,1.26f)+s.lamp(b,4.1f,5.65f,1.26f));
    // Recessed ceiling and four downlights just inside the lintels.
    float3 down=float3(side.x*3.22f,6.45f,side.y*3.22f)-p;
    float2 walls=abs(p.xz);
    float span=max(walls.x,walls.y);
    float inner=fade(5.09f,6.12f,span);
    float3 core=float3(0,5.43f,0)-p;
    float corner=smoothstep(0.f,2.41f,min(walls.x,walls.y));
    light+=honey*(s.lamp(core,17.f,11.f,2.8f)*inner+
                  s.lamp(down,13.5f,9.f,2.17f)*corner*(.47f+.53f*inner));
    if (p.y>2.35f && span<7.f) {
        float3 outward=safeUnit(float3(p.x,0,p.z));
        float grazing=saturate(dot(s.n,outward)-.48f*s.n.y);
        light+=ivory*s.base*(.16f*grazing*fade(6.52f,7.f,span)*smoothstep(2.35f,3.74f,p.y));
    }
    return light;
}

// The two open walks have a pavilion at either end. Both sides are
// visible from the ramp. Keep the apertures dark against the lit reveals.
inline float3 gallery(float3 world,Surface s,float2 a,float2 b) {
    float2 axis=normalize(b-a);
    float2 q=local(world.xz-a,axis);
    float len=length(b-a),h=world.y-island.y;
    if (q.x< -8.f || q.x>len+8.f || abs(q.y)>8.f || h>13.f) return 0;
    s=s.rotate(axis);
    float3 p=float3(q.x,h,q.y);
    float3 t=p;
    if (q.x>len*.5f) t.x-=len;
    float3 light=0;
    if (h>8.47f) {
        float3 d=t-float3(0,8.638f,0);
        if (s.m==Metal) return lantern(d,s,.787f);
        return ivory*s.base*(.45f*reach(d,4.5f)*saturate(dot(s.n,safeUnit(d))));
    }
    float3 post=float3(copysign(2.24f,t.x),.51f,copysign(2.24f,t.z));
    float3 outward=sign(post)*float3(1,0,1);
    float corner=smoothstep(0.f,1.8f,min(abs(t.x),abs(t.z)));
    light+=ivory*s.lamp(post+.99f*outward-t,7.1f,6.2f,1.53f)*corner;
    light+=honey*s.lamp(float3(0,4.2f,0)-t,15.f,8.25f,2.29f);
    float ends=fade(0.f,3.6f,max(-q.x,q.x-len));
    float open=fade(2.85f,5.7f,abs(q.y));
    float front=saturate(s.n.z*sign(p.z));
    light+=ivory*s.base*(ends*open*(.085f+.082f*front));
    return light;
}

// Low-angle washes from a row of luminaires on a ledge. The footprint
// widens with throw. Use the actual bay rhythm, including the stepped
// salients on the guest wing. Leave the window planes and back faces out.
inline float wash(float3 world,Surface s,float2 a,float2 b,float sill,float top,float pitch) {
    float2 axis=normalize(b-a);
    float2 q=local(world.xz-a,axis);
    float h=world.y-sill,len=length(b-a);
    if (q.y<-.65f || q.y>3.2f || q.x< -2.f || q.x>len+2.f || h< -1 || world.y>top+1.f) return 0;
    float2 n=local(s.n.xz,axis);
    float front=saturate(n.y*.86f-.28f*s.n.y)*smoothstep(0.f,.11f,n.y);
    float bounds=fade(0,2,max(-q.x,q.x-len))*fade(2.63f,3.2f,q.y)*smoothstep(-.65f,0.f,q.y)
                *smoothstep(-1.f,1.f,h)*fade(top-.12f,top+1.f,world.y);
    float u=q.x/pitch;
    float beam=exp2(-sq((u-round(u))/(.137f+.013f*h)));
    float strength=(.64f+.33f*cos(2.81f*u))*(.099f+.59f*beam)/(1.f+.0072f*h*h);
    return front*bounds*(strength+.12f*fade(0.f,1.4f,top-world.y));
}

inline float3 masonry(float3 w,Surface s) {
    float energy=0;
    if (w.x< -624.f) {
        // Approaching between the street-facing returns of way 876258916.
        if (w.z<21.f)
            energy+=1.69f*wash(w,s,float2(-685.14f,-18.19f),float2(-626.65f,16.39f),7.55f,35.6f,9.70f);
        if (w.z>94.f)
            energy+=1.69f*wash(w,s,float2(-660.31f,99.67f),float2(-719.43f,130.28f),7.55f,35.6f,10.24f);
    }
    if (w.y>19.f && w.x> -660.f) {
        if (w.z<54.f) {
            energy+=wash(w,s,float2(-597,21),float2(-573,36.75f),21.32f,36.73f,7.18f);
            energy+=wash(w,s,float2(-573,36.75f),float2(-553.6f,48.8f),21.32f,37.16f,7.61f);
        }
        if (w.x> -571.f) {
            float2 a=float2(-553.6f,48.8f),b=float2(-564,88.9f);
            energy+=1.67f*wash(w,s,a-normalize(b-a)*1.57f,b,21.8f,39.39f,8.34f);
        }
        if (w.z>87.f) {
            energy+=wash(w,s,float2(-563,96.2f),float2(-576,100),22.f,39.6f,6.77f);
            energy+=wash(w,s,float2(-576,100),float2(-585.4f,118.7f),22.5f,39.1f,6.98f);
            energy+=wash(w,s,float2(-585.4f,118.7f),float2(-603,119.7f),23.8f,43.56f,8.81f);
            energy+=wash(w,s,float2(-603,119.7f),float2(-639,101.46f),21.f,40.15f,10.09f);
            energy+=wash(w,s,float2(-639,101.46f),float2(-654.83f,100.65f),20.9f,43.56f,7.92f);
            energy+=wash(w,s,float2(-592.68f,114.78f),float2(-608.73f,109.18f),23.65f,35.41f,8.50f);
            energy+=wash(w,s,float2(-621,102.57f),float2(-636.33f,94.68f),22.4f,35.41f,8.62f);
        }
    }
    float rooms=fade(87.f,93.f,w.z)*smoothstep(-574.f,-569.f,w.x);
    return s.base*mix(float3(.64f,.54f,.51f),float3(1,.82f,.63f),rooms)*energy;
}

// Broad reflected pools from the island, portal lintels and low galleries.
// Keep the dark slate between pools. The same sources pick up passing paint.
inline float3 courtReturn(float3 w,Surface s) {
    float3 p=w-island;
    float r2=dot(p.xz,p.xz);
    float3 light=ivory*(s.lamp(float3(-3.6f,3.3f,-2.2f)-p,56.f,21.f,4.4f)
                       +s.lamp(float3(2.9f,3.4f,1.8f)-p,43.f,18.f,4.2f));
    // Shield the planter from its own reflected pool on the drive.
    if (s.m==Stone) light*=.14f+.86f*smoothstep(42.f,52.f,r2);
    light+=honey*(s.lamp(float3(0,4.32f,0)-(w-hall),68.f,21.f,3.5f)
                 +s.lamp(float3(0,5.42f,0)-(w-canopy),79.f,23.f,4.67f));
    light+=ivory*(s.lamp(float3(-616.44f,18.1f,42.f)-w,54.f,19.f,4.1f)
                 +s.lamp(float3(-593.99f,17.26f,38.41f)-w,66.f,21.f,4.2f)
                 +s.lamp(float3(-578.92f,17.26f,61.28f)-w,74.f,21.f,4.5f)
                 +s.lamp(float3(-588.78f,17.26f,97.39f)-w,77.f,21.f,4.4f));
    return light*fade(2.55f,3.45f,p.y)*smoothstep(-.46f,-.02f,p.y);
}

// Via Marsa Arabia. LandmarksMarsaSpan::kKiosks, with deck heights
// evaluated at their individual stations on the MarsaGrade profile.
inline float3 crossing(float3 world,Surface s) {
    if (world.y>8.65f || (s.m!=Stucco && s.m!=Pavers && s.m!=Tile)) return 0;
    float2 axis=float2(.9490925f,.3149975f);
    float2 q=local(world.xz-float2(-929.09f,-29.49f),axis);
    float u=q.x;
    if (u<12 || u>190 || abs(abs(q.y)-7.94f)>4.7f) return 0;
    float2 station=u<32.81f ? float2(17.8f,0) : u<62.81f ? float2(47.82f,.2016f) :
                   u<89.90f ? float2(77.8f,2.3074f) : u<116.95f ? float2(102,2.3537f) :
                   u<146.925f ? float2(131.9f,.1224f) : u<172.975f ? float2(161.95f,0) : float2(184,0);
    float side=sign(q.y);
    float3 p=float3(u-station.x,world.y-station.y,q.y-side*7.94f);
    if (abs(p.x)>5.5f || p.y<-.4f || p.y>6.14f) return 0;
    s=s.rotate(axis);
    float3 light=honey*s.lamp(float3(0,2.19f,0)-p,6.f,5.3f,1.41f);
    float3 graze=float3(copysign(2.6f,p.x),.59f,-1.59f*side)-p;
    float stone=fade(2.3f,2.53f,max(abs(p.x),abs(p.z)));
    light+=ivory*stone*(s.lamp(graze,3.37f,6.64f,1.71f)*smoothstep(0.f,1.3f,abs(p.x))
           +s.base*(.103f*saturate(dot(s.n,safeUnit(float3(p.x,0,p.z))))));
    return light;
}

// Offset spill bowls, pearl and marker. Water sheets use Paint here,
// so the low garden deliberately accepts only masonry and planting.
inline float3 landing(float3 w,Surface s) {
    if (w.y>8.f || (s.m!=Stone && s.m!=Tile && s.m!=Concrete && s.m!=Leaves && s.m!=Bark)) return 0;
    float3 p=w-float3(-725.56f,1.2f,38.81f);
    float3 light=ivory*(s.lamp(float3(-2.86f,.46f,-.8f)-p,14.f,8.6f,1.7f)
                       +s.lamp(float3(1.41f,.52f,2.49f)-p,9.f,8.f,1.5f));
    light+=honey*s.lamp(float3(-.28f,3.52f,.18f)-p,5.2f,10.7f,1.9f);
    // LandmarksRegis::marker transformed from the hotel frontage.
    light+=ivory*s.lamp(float3(-708.98f,1.13f,42.93f)-w,4.75f,6.9f,1.55f);
    return light;
}

inline float3 illuminate(float3 world,float3 n,float3 eye,float3 base,uint m,float rough,float dist) {
    if (any(abs(world-float3(-735.f,23.f,49.f))>float3(193,24,88))) return 0;
    Surface s={n,eye,base,m,rough};
    if (world.x< -742.f) return crossing(world,s);
    if (world.x< -701.f && world.z>25.f && world.z<51.f) return landing(world,s);
    if (world.y<6.5f || world.x< -723.f) return 0;
    if (m!=Stone && m!=Stucco && m!=Pavers && m!=Metal && m!=Glass &&
        m!=Leaves && m!=Bark && m!=Paint && m!=Concrete) return 0;
    float3 p=world-island;
    if (m==Metal && dot(p.xz,p.xz)<90.f) return falcon(world,s);
    float3 h=world-hall;
    float3 upper=0;
    if (m==Stone || m==Stucco) upper=masonry(world,s);
    if (world.y>35.f && m==Metal) {
        upper+=lantern(world-float3(-554.4724f,39.39f,59.8757f),s,1.059f);
        upper+=lantern(world-float3(-579.22f,39.074f,110.134f),s,.937f);
        upper+=lantern(world-float3(-630.4f,35.578f,6.851f),s,.962f);
    }
    if (p.y<-.5f || p.y>13.4f || world.x< -650 || world.z<11 || world.z>117) return upper;
    float3 light=0;
    if (m==Glass) {
        if (lobbyGlass(world,n)) return entrance(h,s);
        if (p.y>5.61f || world.x< -639.f) return 0;
    } else {
        if (p.y<3.45f && (m==Paint || m==Pavers || m==Stone || m==Concrete || m==Bark))
            light+=courtReturn(world,s);
        light+=garden(p,s);
        if (dot(h.xz,h.xz)<sq(15.f) && h.y<12.15f) light+=entrance(h,s);
        if (world.z>72.f) light+=portico(world,s);
    }
    if (m!=Glass && p.y<13.f && world.x < -601.f) {
        if (world.z<51.f) light+=gallery(world,s,float2(-609.65f,21.4f),float2(-616.44f,42.f));
        if (world.z>62.f) light+=gallery(world,s,float2(-630.65f,72.6f),float2(-639.35f,92.43f));
    }
    if (p.y<9.f) {
        float2 se=hall.xz+normalize(float2(-1,4))*28.145f;
        float2 ne=float2(-576.9f,47.68f);
        if (world.z>76.f) {
            light+=arcade(world,s,hall.xz+normalize(float2(-1,4))*6.565f,se,Lobby);
            light+=arcade(world,s,se,float2(-636,89.5f),South);
        }
        if (world.z<75.f) {
            float2 corner=hall.xz+normalize(float2(-1,4))*(-15.41f)+normalize(float2(4,1))*1.469f;
            light+=arcade(world,s,ne,corner,Rooms);
            float2 nw=float2(-605.46f,32.18f),t=normalize(ne-nw);
            light+=arcade(world,s,nw+t*2.517f,nw+t*23.565f,North);
        }
    }
    // Keep the near bonnet and dashboard trim free of exterior highlights.
    float cabin=m==Paint || (m==Metal && p.y<2.5f) ? smoothstep(2.35f,3.8f,dist) : 1.f;
    return upper+light*(cabin*smoothstep(-.5f,-.07f,p.y));
}
} // namespace regisGlow
