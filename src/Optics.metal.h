// Current-frame lens response, included after Pearl's projection and display
// helpers. The only inputs from the previous frame are camera parameters.
constant bool useSignedDepth [[function_constant(0)]];

fragment half reduceLight(float4 frag [[position]], constant float4& options [[buffer(2)]],
                          texture2d<half> source [[texture(0)]]) {
    // Four bilinear footprints cover the entire 4x4 box, including a one-pixel
    // glint. Keep a little extra peak energy on the first reduction only.
    uint2 size=uint2(source.get_width(),source.get_height());
    float2 uv=frag.xy/float2((size+3u)/4u);
    float2 d=1.f/float2(size);
    half4 a=source.sample(bilinear,uv-d);
    half4 b=source.sample(bilinear,uv+float2(d.x,-d.y));
    half4 c=source.sample(bilinear,uv+float2(-d.x,d.y));
    half4 e=source.sample(bilinear,uv+d);
    if (options.x==0) return (a.r+b.r+c.r+e.r)*.25h;
    half mean=(a.a+b.a+c.a+e.a)*.25h;
    return mix(mean,max(max(a.a,b.a),max(c.a,e.a)),.24h);
}

fragment half diffuseLight(float4 frag [[position]], constant ViewData& v [[buffer(0)]],
                           texture2d<half> source [[texture(0)]]) {
    // Separable five-tap weights evaluated in one pass with linear filtering.
    // Widen the lobe gently at film resolutions without adding more taps.
    float2 texel=1.f/float2(source.get_width(),source.get_height());
    float2 uv=frag.xy*texel;
    float scale=saturate((v.viewport.y-900.f)/1260.f);
    float2 step=texel*mix(1.12f,1.46f,scale);
    half wing=half(mix(.20f,.34f,scale));
    half centre=1.h-2.h*wing;
    half sum=0;
    for (int y=-1;y<=1;++y) {
        float2 p=uv+float2(0,step.y*y);
        half row=source.sample(bilinear,p).r*centre+
                 (source.sample(bilinear,p-float2(step.x,0)).r+
                  source.sample(bilinear,p+float2(step.x,0)).r)*wing;
        sum+=row*(y==0 ? centre : wing);
    }
    return sum;
}

// Validate the entire footprint of each colour fetch. A single nearest depth
// test would let the other three texels leak cockpit or sky over an edge.
float4 shutterError(float2 uv, float raw, float nearLimit, texture2d<float> signedDepth,
                    depth2d<float> depth, texture2d<float> surface) {
    float4 taps;
    if (useSignedDepth) {
        taps=signedDepth.gather(nearest,uv);
    } else {
        taps=depth.gather(nearest,uv);
        if (raw>0 && (any(taps>nearLimit) || any(surface.gather(nearest,uv,int2(0),component::w)<.5f)))
            return 1;
    }
    return abs(taps-raw);
}

float3 shutterColour(float3 centre, float2 uv, float raw, constant ViewData& v,
                     constant ViewData& old, constant float4& params, texture2d<float> film,
                     texture2d<float> signedDepth, depth2d<float> depth, texture2d<float> surface) {
    // Project P - oldEye, divided by current view depth. This camera-relative
    // form stays accurate far from the origin. At infinity translation cancels.
    float3 rel=rayAt(uv,v)+(v.eyeTime.xyz-old.eyeTime.xyz)*(raw/v.forward.w);
    float3 q=projectScreen(rel,old);
    if (q.z<=max(.001f,raw*old.forward.w/v.forward.w)) return centre;
    float2 shift=(q.xy-old.jitter.xy*old.viewport.zw)-(uv-v.jitter.xy*v.viewport.zw);
    float2 radius=shift*v.viewport.xy*params.y;
    float extent=length(radius);
    if (extent<.34f) return centre;
    radius*=min(1.f,params.z/extent);
    float2 step=radius*v.viewport.zw;
    if (any(min(uv,1-uv)<abs(step)*.84f+.5f*v.viewport.zw)) return centre;
    float strength=smoothstep(.34f,1.12f,extent)*(.62f+.38f*smoothstep(.09f,.46f,length(uv-.5f)));
    // Reject both sides near silhouettes. A unilateral blur would pull
    // resolved subpixel coverage off an edge even when its taps are valid.
    // For subpixel footprints the two offsets share texels. Collapse them
    // to their weighted mean rather than paying for redundant gathers.
    bool shortSpan=extent<1.18f;
    float2 inner=(shortSpan ? .571f : .38f)*step, outer=.84f*step;
    float limit=v.forward.w/3.5f;
    float4 error=max(shutterError(uv-inner,raw,limit,signedDepth,depth,surface),
                     shutterError(uv+inner,raw,limit,signedDepth,depth,surface));
    if (!shortSpan) {
        error=max(error,shutterError(uv-outer,raw,limit,signedDepth,depth,surface));
        error=max(error,shutterError(uv+outer,raw,limit,signedDepth,depth,surface));
    }
    float worst=max(max(error.x,error.y),max(error.z,error.w));
    if (worst>.038f*raw) return centre;
    strength*=1.f-smoothstep(.012f,.038f,worst/max(raw,1.e-8f));
    float3 closePair=film.sample(bilinear,uv-inner).rgb+film.sample(bilinear,uv+inner).rgb;
    if (shortSpan) return centre+strength*(closePair-2*centre)*.325f;
    float3 widePair=film.sample(bilinear,uv-outer).rgb+film.sample(bilinear,uv+outer).rgb;
    return centre+strength*((closePair-2*centre)*.19f+(widePair-2*centre)*.135f);
}

fragment float4 finishOptics(float4 frag [[position]],
        constant ViewData& v [[buffer(0)]], constant ViewData& old [[buffer(1)]],
        constant float4& params [[buffer(2)]], // light gain, half-exposure, maximum radius, unused
        texture2d<float> film [[texture(0)]], depth2d<float> depth [[texture(1)]],
        texture2d<float> surface [[texture(2)]], texture2d<float> signedDepth [[texture(3)]],
        texture2d<half> smallLight [[texture(4)]], texture2d<half> wideLight [[texture(5)]]) {
    float3 centre=edgeFilter(frag,v,film);
    uint2 px=uint2(frag.xy);
    float raw=useSignedDepth ? signedDepth.read(px).r : depth.read(px);
    if (raw<0 || (!useSignedDepth && raw>0 && (raw>v.forward.w/3.5f || surface.read(px).w<.5f)))
        return displayColour(centre,frag.xy);
    float2 uv=frag.xy*v.viewport.zw;
    if (params.y>0)
        centre=shutterColour(centre,uv,raw,v,old,params,film,signedDepth,depth,surface);
    if (params.x>0) {
        // Diffuse only into darker surroundings. The shoulder keeps pale
        // plaster and white road markings textured. Deep blacks stay anchored.
        float l=brightness(centre);
        float response=smoothstep(.045f,.15f,l)*(1.f-smoothstep(.28f,.86f,l));
        float core=smallLight.sample(bilinear,uv).r;
        float wide=wideLight.sample(bilinear,uv).r;
        centre+=params.x*response*(core*float3(.073f,.068f,.061f)+wide*.032f);
    }
    return displayColour(centre,frag.xy);
}
