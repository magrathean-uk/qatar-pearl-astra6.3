#pragma once

// Private to Night.metal.h. Coordinates are in bays, light is linear.
namespace paneFilter {
constant float3 warm = float3(1,.675f,.365f);
constant float3 cool = float3(.67f,.87f,1);

struct Room { float3 tint; float strength; };
inline Room room(int2 cell, bool office) {
    float2 r = hashGrid(cell,65536);
    float3 tint = r.y<(office ? .62f : .18f) ? cool : warm;
    return {tint,r.x<(office ? .38f : .235f) ? .26f+.73f*sq(fract(r.y*4.73f)) : 0.f};
}
inline float3 energy(int2 cell, bool office) {
    Room r = room(cell,office);
    return r.tint*r.strength;
}

// Integral of a smoothstep starting at zero, with transition length d.
inline float ramp(float x, float d) {
    float t = saturate(x/d);
    return d*t*t*t*(1.f-.5f*t)+max(x-d,0.f);
}
// Zeroth and first moments of one frame edge, for the storey's linear rise.
inline float2 edge(float x, float start) {
    float t = saturate((x-start)/.056f);
    float a = ramp(x-start,.056f);
    float b = .056f*.056f*sq(t*t)*(.75f-.4f*t)
            + .5f*max(x-start-.056f,0.f)*(x-start+.056f);
    return float2(a,start*a+b);
}
// Cumulative area from the start of a cell. Components are the whole
// pane and its inset. The ceiling strip is fully on before the upper rim.
inline float2 area(float x, bool vertical) {
    float2 end = edge(x,.927f);
    float2 frame = edge(x,.017f)-end;
    if (!vertical) return float2(x,frame.x);
    float ceiling = ramp(x-.73f,.10f);
    return float2(x*(.58f+.22f*x)+.51f*ceiling,
                  .58f*frame.x+.44f*frame.y+.51f*(ceiling-end.x));
}

struct Axis { float2 first, full, last; int offset, count; };
// Only the endpoints need evaluating. All intervening cells have equal
// coverage. Clip at the known lower corner of a metre-mapped strip.
inline Axis coverage(float f, float width, int cell, bool vertical) {
    float halfSpan = .5f*max(width,.001f);
    float lo = f-halfSpan, hi = f+halfSpan;
    if (cell>=0) lo = max(lo,-float(cell));
    int start = int(floor(lo)), end = int(ceil(hi))-1;
    float inv = 1.f/(hi-lo);
    float2 whole = area(1.f,vertical);
    float2 left = area(lo-start,vertical), right = area(hi-end,vertical);
    return {((start==end ? right : whole)-left)*inv,whole*inv,right*inv,start,end-start+1};
}
inline float3 line(int2 cell, int2 along, bool office, Axis x, float2 y) {
    y *= float2(.36f,.64f);
    float3 sum = energy(cell,office)*dot(x.first,y);
    if (x.count>1) sum += energy(cell+along*(x.count-1),office)*dot(x.last,y);
    if (x.count>2) {
        float3 inside = energy(cell+along,office);
        if (x.count>3) inside += energy(cell+2*along,office);
        if (x.count>4) inside += energy(cell+3*along,office);
        sum += inside*dot(x.full,y);
    }
    return sum;
}
inline float3 filter(int2 seed, int2 cell, bool office, float2 f, float2 pix) {
    // Spend the same small budget along either grazing direction. At
    // most 5x2 cells when one axis is fine, 3x3 when both are coarse.
    float limit = 4.f-2.f*smoothstep(.5f,1.f,min(pix.x,pix.y));
    Axis x = coverage(f.x,min(pix.x,limit),cell.x,false);
    Axis y = coverage(f.y,min(pix.y,limit),cell.y,true);
    int2 p = seed+cell+int2(x.offset,y.offset);
    bool vertical = pix.y>pix.x;
    Axis a = vertical ? y : x, b = vertical ? x : y;
    int2 along = vertical ? int2(0,1) : int2(1,0);
    float3 sum = line(p,along,office,a,b.first);
    if (b.count>1) sum += line(p+along.yx*(b.count-1),along,office,a,b.last);
    if (b.count>2) sum += line(p+along.yx,along,office,a,b.full);

    // Only one axis can exceed the budget before full cluster mode.
    float width = max(pix.x,pix.y);
    if (width>limit) {
        float2 resolved = b.first;
        if (b.count>1) resolved += b.last;
        if (b.count>2) resolved += b.full;
        float profile = dot(resolved*area(1.f,vertical),float2(.36f,.64f));
        // Integrals of strength over r.y in [0, cool cutoff] and [0, 1].
        float blue = office ? .3058173f : .0785498f;
        float3 mean = (office ? .38f : .235f)*(blue*cool+(.4857916f-blue)*warm);
        // Independent rooms give a variance inversely proportional to
        // width. Match that variance as the resolved support shrinks.
        sum = mix(mean*profile,sum,sqrt(limit/width));
    }
    return max(sum,float3(0));
}
} // namespace paneFilter
