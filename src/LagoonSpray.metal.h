#pragma once
// Three aerating plumes in Porto Arabia lagoon 151543355 (docs/LagoonSpray.md).
// The shared block is plain preprocessor data for LagoonSpray.hpp and Metal.
// The Metal part resolves ballistic strands and airborne mist in develop,
// clipped by that pixel's own depth, and adds foam and expanding rings where
// the visible surface is the lagoon water at the foot. No buffers or passes.
#define LAGOON_SPRAY_FLAG (1u<<11)
#define LAGOON_SPRAY_LEVEL (-.32f)
#define LAGOON_SPRAY_X0 (-1209.882f)
#define LAGOON_SPRAY_Z0 (-167.7f)
#define LAGOON_SPRAY_X1 (-1195.491f)
#define LAGOON_SPRAY_Z1 (-181.375f)
#define LAGOON_SPRAY_X2 (-1179.628f)
#define LAGOON_SPRAY_Z2 (-195.591f)
#define LAGOON_SPRAY_H0 (6.4f)
#define LAGOON_SPRAY_H1 (7.3f)
#define LAGOON_SPRAY_H2 (6.8f)
#define LAGOON_SPRAY_FADE_START (220.f)
#define LAGOON_SPRAY_FADE_END (300.f)

#ifdef __METAL_VERSION__
namespace lagoonSpray {
constant uint flag = LAGOON_SPRAY_FLAG;
constant float level = LAGOON_SPRAY_LEVEL;
constant float2 sites[3] = {float2(LAGOON_SPRAY_X0,LAGOON_SPRAY_Z0),
                            float2(LAGOON_SPRAY_X1,LAGOON_SPRAY_Z1),
                            float2(LAGOON_SPRAY_X2,LAGOON_SPRAY_Z2)};
constant float crests[3] = {LAGOON_SPRAY_H0,LAGOON_SPRAY_H1,LAGOON_SPRAY_H2};
constant float gravity = 9.81f;
// Over 2 s, maximum drift plus the parcel's sqrt(8) radius is 5.65 m.
constant float reach = 5.7f;
constant float turn = 6.2831853f;

inline uint mix32(uint x) {
    x ^= x>>16; x *= 0x7feb352du; x ^= x>>15; x *= 0x846ca68bu; x ^= x>>16;
    return x;
}
inline float unit01(uint h) { return float(h>>8)*(1.f/16777216.f); }
inline float2 bearing(float angle) { return float2(cos(angle),sin(angle)); }

// Smooth value noise, in the travelling parcel's frame. Independent lattice
// corners keep the vertical streaks from forming a repeating interference grid.
inline float fleck(float3 p) {
    uint3 cell = as_type<uint3>(int3(floor(p)));
    uint key = cell.x + 277u*cell.y + 11311u*cell.z;
    float3 f = smoothstep(0.f,1.f,fract(p));
    float4 row;
    for (uint j=0; j<4; ++j) {
        uint k = key + 277u*(j&1u) + 11311u*(j>>1u);
        row[j] = mix(unit01(mix32(k)),unit01(mix32(k+1u)),f.x);
    }
    return mix(mix(row.x,row.y,f.y),mix(row.z,row.w,f.y),f.z);
}

struct Spray { float strands, glints, veil; };

// Orthogonal projection onto the plane normal to the ray. Keep the small
// residual vector instead of subtracting two nearly equal squared distances.
inline float3 across(float3 p, float3 d) { return p-d*dot(p,d); }

// a is flight time as a fraction of the time to the apex. Each stream starts
// at b and follows b + a*r + a*(2-a)*up. Solve first along its projected
// chord, then refine on the local tangent, including the nozzle flutter.
inline Spray plume(int i, float3 b, float3 d, float t1, float time, float pixel) {
    Spray out = {0,0,0};
    float H = crests[i];
    float3 base = across(b,d);
    float3 vertical = across(float3(0,1,0),d);
    float span = max(.0001f,length(d.xz));
    float h = -dot(base,vertical)/span;
    float side = abs(dot(b.xz,float2(-d.z,d.x)))/span;
    float phase = 1.71f*float(i);
    // Bound the widening fan separately from the much broader falling veil.
    float fan = .55f+2.f*smoothstep(.12f,.9f,(h+2.55f*abs(d.y))/(H*span));
    if (side<fan && h> -2.55f*abs(d.y)-.5f && h<H*span+2.55f*abs(d.y)+.9f) {
        for (int j=0; j<18; ++j) {
            uint seed = mix32(uint(19*i+j+1));
            float u = unit01(seed), v = unit01(mix32(seed+230u));
            float height = H*(.80f+.24f*v);
            float2 dir = bearing(phase+2.399963f*float(j)+.27f*u);
            float2 r = dir*(j<3 ? .10f+.23f*u : 1.08f+.63f*u);
            float3 up = vertical*height;
            float3 radial = across(float3(r.x,0,r.y),d);
            float3 chord = radial+1.16f*up;
            float c = dot(base,chord), k = dot(radial+2.f*up,chord);
            float denom = k+sqrt(max(0.f,k*k+4.f*c*dot(up,chord)));
            float a = saturate(-2.f*c/max(denom,.00001f));
            float flight = sqrt(2.f*height/gravity);
            float emit = time-flight*a;
            float sway = .085f*sin(turn*((1.3f+.61f*u)*emit+v))
                       + .041f*sin(turn*((3.7f+v)*emit+u));
            r += a*float2(.13f,.04f)+sway*float2(-dir.y,dir.x);
            radial = across(float3(r.x,0,r.y),d);
            float3 tangent = radial+2.f*(1.f-a)*up;
            float3 miss = base+a*(radial+(2.f-a)*up);
            a = clamp(a-dot(miss,tangent)/max(dot(tangent,tangent),.001f),0.f,1.f);
            miss = base+a*(radial+(2.f-a)*up);
            float width = .016f+.006f*a;
            float sigma = sqrt(width*width+pixel*pixel*.23f);
            float spread = sigma+.19f*a*a;
            float q = dot(miss,miss);
            if (q>7.f*spread*spread || a>=.97f) continue;
            float t = dot(b,d)+a*(dot(r,d.xz)+(2.f-a)*height*d.y);
            float clearance = min(t,t1-t);
            if (clearance<=-spread) continue;
            float clip = smoothstep(-sigma,sigma,clearance);
            // Carry the crests of the small waves and their glints upwards
            // with the strand, using the time this water left the nozzle.
            emit = time-flight*a;
            float surge = .5f+.5f*sin(turn*((3.4f+u)*emit+v));
            float bead = .5f+.5f*sin(turn*((10.f+3.2f*v)*emit+u)+surge);
            float breakup = smoothstep(.06f,.45f,a);
            float weight = exp(-q/(sigma*sigma))*(width/sigma)*clip*(1.f-smoothstep(.46f,.88f,a));
            out.strands += weight*(.15f-.15f*breakup+.12f*surge+.085f*bead);
            out.glints += weight*surge*bead*bead*smoothstep(0.f,.17f,a);
            // The fine spray broadens along the flight path. The transverse
            // coordinates follow each jet, the long axis follows emission.
            float grain = fleck(float3(miss.xz*32.f+float2(u,v)*37.f,emit*27.f));
            float drops = mix(.47f,grain*grain*1.7f,1.f-smoothstep(.023f,.090f,pixel));
            out.veil += .215f*exp(-q/(spread*spread))*smoothstep(-spread,spread,clearance)*breakup*drops*
                        (1.f-smoothstep(.83f,.97f,a));
        }
    }

    // Droplets spread and slow as they leave the jets. Staggered births,
    // independent heights and a shared breeze keep the crest irregular.
    constexpr int parcels = 22;
    for (int j=0; j<parcels; ++j) {
        float cycle = .5f*time+float(j)/float(parcels)+.37f*float(i);
        float age = 2.f*fract(cycle);
        uint seed = mix32(uint(int(floor(cycle)))*2891336453u ^ uint(j+1)*747796405u ^ uint(i+1)*1181783497u);
        float u = unit01(seed), v = unit01(mix32(seed+1u));
        float top = H*(.69f+.32f*u);
        float apex = sqrt(2.f*top/gravity);
        float a = .34f+age, fall = a-apex;
        float y = top-.5f*gravity*fall*fall;
        if (fall>0.f) {
            constexpr float vt = 3.1f;
            y = top-vt*fall+vt*vt/gravity*(1.f-exp(-gravity*fall/vt));
        }
        float2 dir = bearing(phase+2.399963f*float(j)+.8f*v);
        float2 x = dir*(.38f+.64f*v)*a + float2(.105f,.04f)*a*a;
        float3 centre = b+float3(x.x,y,x.y);
        float t = dot(centre,d);
        float3 local = d*t-centre;
        float s = .245f+.345f*age;
        float q = dot(local,local)/(s*s);
        if (q>8.f || t>t1+1.6f*s || t< -1.6f*s) continue;
        float clip = smoothstep(-1.6f*s,1.6f*s,min(t,t1-t));
        float w = smoothstep(0.f,.38f,age)*(1.f-smoothstep(1.05f,2.f,age));
        float3 p = local + float3(u,v,v+u)*9.f;
        float coarse = fleck(p*3.3f);
        // Tip streaks outwards on the rise and reverse their slope as the
        // drops fall. Coordinates stay attached to this packet of water.
        p.xz += local.y*dir*mix(-.17f,.29f,smoothstep(-.22f,.29f,fall));
        float fine = fleck(p*float3(36,10,36));
        float texture = .25f+1.25f*coarse+(fine-.5f)*1.33f*(1.f-smoothstep(.02f,.08f,pixel));
        out.veil += .45f*w*clip*exp(-q)*max(.02f,texture);
    }
    return out;
}

// The disturbance lives entirely on the water. View foreshortening supplies
// the ellipse. Filter the small waves over the grazing ray's water footprint.
inline float disturbance(float2 p, float time, int i, float footprint) {
    float rho = length(p);
    float phase = 1.83f*float(i);
    float drift = rho-.92f*time;
    float r = rho+.068f*sin(dot(p,float2(2.1f,3.7f))+1.4f*time+phase);
    float patch = mix(fleck(float3(p*4.5f,.93f*time+phase)),.5f,smoothstep(.25f,1.f,footprint));
    float foam = (.042f+.16f*patch)*(1.f-smoothstep(1.1f,2.13f,r));
    float width = sqrt(.31f*.31f+.10f*footprint*footprint);
    float rim = (r-1.64f-.13f*sin(4.f*time+phase))/width;
    foam += (.13f+.14f*patch)*exp(-rim*rim)*(.31f/width);
    float wave = .5f+.5f*cos(5.4f*drift+phase);
    float ripples = wave*wave + .35f*(.5f+.5f*cos(11.7f*(r-1.24f*time)+phase));
    return (foam+.044f*ripples/(1.f+footprint*footprint*2.f))*(1.f-smoothstep(2.f,7.8f,rho));
}

// scene: developed linear radiance at this pixel; raw: reversed depth (0 sky);
// material: gMaterial of the visible surface, or Count for sky.
inline float3 apply(float3 scene, float2 uv, float raw, uint material, constant ViewData& v) {
    if (!(v.pad0&flag)) return scene;
    float3 eye = v.eyeTime.xyz;
    if (!all(isfinite(eye))) return scene;
    float2 centre = float2(LAGOON_SPRAY_X1,LAGOON_SPRAY_Z1)-eye.xz;
    float far = length(centre);
    if (far>=LAGOON_SPRAY_FADE_END+28.f) return scene;
    float3 ray = rayAt(uv,v);
    float scale = length(ray);
    float3 d = ray/scale;
    float t1 = raw>0 ? eyeDepth(raw,v)*scale : 1.e5f;
    float time = v.eyeTime.w;
    float angle = 2.f*v.up.w*v.viewport.w/scale;
    float jets = 0.f, glints = 0.f, veil = 0.f, foam = 0.f;
    float3 hit = d*t1;
    for (int i=0; i<3; ++i) {
        float3 b = float3(sites[i].x-eye.x,level-eye.y,sites[i].y-eye.z);
        float fade = 1.f-smoothstep(LAGOON_SPRAY_FADE_START,LAGOON_SPRAY_FADE_END,length(b.xz));
        if (fade<=0.f) continue;
        if (raw>0 && material==Water && abs(hit.y-b.y)<.2f) {
            float2 p = hit.xz-b.xz;
            if (dot(p,p)<64.f)
                foam += fade*disturbance(p,time,i,angle*t1/max(.025f,abs(d.y)));
        }
        // Clip to the cylinder before any stream or parcel work. A vertical
        // top-down ray may already be inside its side wall.
        float lo = 0.f, hi = t1;
        float a2 = dot(d.xz,d.xz), bh = dot(b.xz,d.xz);
        float edge = dot(b.xz,b.xz)-reach*reach;
        if (a2>1.e-8f) {
            float disc = bh*bh-a2*edge;
            if (disc<=0.f) continue;
            float root = sqrt(disc);
            lo = max(lo,(bh-root)/a2); hi = min(hi,(bh+root)/a2);
        } else if (edge>0.f) continue;
        float ylo = b.y-.3f, yhi = b.y+crests[i]+1.6f;
        if (abs(d.y)>1.e-5f) {
            float ya = ylo/d.y, yb = yhi/d.y;
            lo = max(lo,min(ya,yb)); hi = min(hi,max(ya,yb));
        } else if (ylo>0.f || yhi<0.f) continue;
        if (hi<=lo) continue;
        Spray m = plume(i,b,d,t1,time,angle*length(b));
        if (m.strands+m.veil<=1.e-5f) continue;
        // Fade each site's coverage, including optically dense overlapping
        // jets. The remaining background transmittance multiplies along d.
        jets += (1.f-jets)*fade*(1.f-exp(-2.6f*m.strands));
        glints += (1.f-glints)*fade*(1.f-exp(-m.glints));
        veil += (1.f-veil)*fade*(1.f-exp(-1.75f*m.veil));
    }
    if (jets+veil+foam<=1.e-5f) return scene;
    bool dark = (v.pad0&(1u<<10))!=0;
    float3 sun = v.sun.xyz;
    float mu = dot(d,sun);
    float g = .62f;
    float hg = (1.f-g*g)/pow(max(1.f+g*g-2.f*g*mu,1.e-3f),1.5f)*.0796f;
    float day = dark ? 0.f : smoothstep(-.04f,.18f,sun.y);
    float3 sky = mix(float3(.092f,.107f,.13f),float3(.32f,.408f,.51f),day);
    float3 beam = float3(1.04f,.98f,.87f)*day*sqrt(saturate(sun.y+.05f));
    float3 mist = sky+beam*(.16f+.58f*hg);
    float3 water = sky+beam*(.28f+.72f*hg);
    float3 out = mix(scene,water,min(foam,.22f));
    out = mix(out,mist,.58f*veil);
    out = mix(out,water,.42f*jets);
    return out+beam*(.115f+.10f*hg)*glints;
}
} // namespace lagoonSpray
#endif
