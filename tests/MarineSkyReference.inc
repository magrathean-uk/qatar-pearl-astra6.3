// Lead trial blueRim20g, verbatim (fixture for tests/native-marinesky.sh).
// Expects skyL, alt, cosS, sun, clearDay and rough in scope, as in sceneSky.
    if(clearDay>0.0f) {
        float facing=smoothstep(.18f,.93f,cosS);
        float highSun=smoothstep(.45f,.705f,sun.y);
        float reach=1.f-exp(-alt*28.0000f);
        float3 low=float3(0.2090f,0.3440f,0.3570f)+float3(0.0560f,0.1260f,0.2400f)*reach+facing*float3(.018f,-.056f,.075f);
        float cloudLift=smoothstep(0.1310f,0.2440f,alt);
        float3 mid=mix(float3(1.1200f,1.1170f,1.1610f),float3(0.5800f,0.5120f,1.2000f),facing);
        float3 top=mix(mid,float3(0.4040f,0.5210f,0.8050f),(1.f-facing)*highSun*smoothstep(0.3270f,0.5010f,alt));
        float3 base=float3(2.18f,2.17f,2.743f)*exp(-alt*11.8f)+float3(.27f,.47f,.835f)*(1.f-exp(-alt*11.8f));
        float3 contrast=clamp(skyL/base,.35f,1.76f)-1.f;
        float3 slope=low*(1.f+0.3590f*contrast);
        float3 corrected=mix(slope,skyL*top,cloudLift);
        float match=clearDay*(1.f-smoothstep(.39f,.89f,rough));
        skyL=mix(skyL,corrected,match);
    }
