in vec2 uv;
out vec4 frag;
uniform sampler2D imageMap;
uniform bool filtering;
void main() {
    vec2 dx=vec2(viewport.z,0),dy=vec2(0,viewport.w);
    vec3 c=texture(imageMap,uv).rgb;
    vec3 a=texture(imageMap,uv-dx).rgb,b=texture(imageMap,uv+dx).rgb;
    vec3 d=texture(imageMap,uv-dy).rgb,e=texture(imageMap,uv+dy).rgb;
    vec3 average=(a+b+d+e)*.25;
    vec3 low=min(c,min(min(a,b),min(d,e))), high=max(c,max(max(a,b),max(d,e)));
    float contrast=luminance(high-low);
    if(contrast>.055) {
        vec2 grad=vec2(luminance(e-d),luminance(a-b));
        vec2 dir=grad/max(.05,length(grad));
        vec3 pair=(texture(imageMap,uv+.52*dir*viewport.zw).rgb+
                   texture(imageMap,uv-.52*dir*viewport.zw).rgb)*.5;
        c=mix(c,pair,(filtering?.88:.58)*smoothstep(.055,.21,contrast));
    } else c=clamp(c+(c-average)*.22,low,high);
    if(night){
        vec3 glow=vec3(0.);
        for(int i=0;i<8;i++) {
            float arg=float(i)*2.4;
            vec3 tap=texture(imageMap,uv+vec2(cos(arg),sin(arg))*viewport.zw*(1.+float(i)*1.41)).rgb;
            glow+=tap*smoothstep(.60,.91,luminance(tap));
        }
        c+=glow*.046;
    }
    vec2 q=uv*2.-1.;
    c*=1.-.057*dot(q,q);
    c+=vec3((hash12(gl_FragCoord.xy)-.5)/255.);
    frag=vec4(c,1.);
}
