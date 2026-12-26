in vec2 uv;
out vec4 frag;
uniform sampler2D imageMap,depthMap,colourMap,history;
uniform vec4 previous[4];
uniform vec2 previousJitter;
uniform bool valid;
void main() {
    vec3 c=texture(imageMap,uv).rgb;
    float raw=texture(depthMap,uv).r;
    float z=front.w/max(raw,1.e-7);
    float key=clamp(log2(1.+z)/14.,0.,1.);
    int code=int(texture(colourMap,uv).a*255.+.5);
    int m=code&31;
    if(!valid || raw==0. || m==Water || m==Interior || m==Sign || (code&32)!=0) {
        frag=vec4(c,key);return;
    }
    vec3 oldPoint=rayFor(uv)*z+(eye-previous[3].xyz);
    float oldZ=dot(oldPoint,previous[2].xyz);
    vec2 oldUV=.5+.5*(previousJitter+vec2(dot(oldPoint,previous[0].xyz)/previous[0].w,
        dot(oldPoint,previous[1].xyz)/previous[1].w)/max(.001,oldZ));
    vec4 prior=texture(history,oldUV);
    if(any(greaterThan(abs(oldUV-.5),vec2(.5))) || oldZ<front.w ||
       abs(log2(1.+oldZ)/14.-prior.a)>.005) {frag=vec4(c,key);return;}
    vec3 lo=c, hi=c;
    for(int i=-1;i<=1;i++) for(int j=-1;j<=1;j++) {
        vec3 tap=texture(imageMap,uv+vec2(i,j)*viewport.zw).rgb;
        lo=min(lo,tap);hi=max(hi,tap);
    }
    vec3 last=clamp(prior.rgb,lo-.012,hi+.012);
    float a=m==Leaves?.61:.82;
    a*=1.-.45*smoothstep(.025,.29,abs(luminance(last)-luminance(c)));
    frag=vec4(mix(c,last,a),key);
}
