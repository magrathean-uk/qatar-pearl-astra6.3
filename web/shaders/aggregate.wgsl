// Same two layers of fractured stone in 1.25 metres as Aggregate.metal.h.
// Generate once on the device. At runtime the road needs a single filtered
// sample. RG stores the micro-slope, BA the height and polished mineral.
@group(0) @binding(0) var field:texture_storage_2d<rgba8unorm,write>;

fn permute(s:u32)->u32 {
    let v=((s>>((s>>28u)+4u))^s)*277803737u;
    return (v>>22u)^v;
}
fn digits(v:u32)->vec4f {
    return vec4f((vec4u(v)>>vec4u(0,8,16,24))&vec4u(255))/255.;
}
fn lay(binder:vec4f,uv:vec2f,count:i32)->vec4f {
    var bed=binder;
    let x=uv*f32(count);
    let pitch=1250./f32(count);
    let grid=vec2i(floor(x));
    for(var b=-1;b<=1;b++){for(var a=-1;a<=1;a++){
        let cell=grid+vec2i(a,b);
        let wrap=(cell+count)%vec2i(count);
        let key=u32(wrap.x+wrap.y*count+count*count);
        let shape=permute(key*747796405u+2891336453u);
        let d=digits(shape);
        let shift=x-vec2f(cell)-d.xy;
        let width=.32+.29*d.z;
        let height=width*(.61+.37*d.w);
        if(dot(shift,shift)>width*width+height*height){continue;}
        let cut=permute(shape+0xac73e129u);
        let edges=digits(cut);
        let angle=3.14159265*edges.x;
        let axis=vec2f(cos(angle),sin(angle));
        let side=vec2f(-axis.y,axis.x);
        let r=dot(axis,shift);
        let t=dot(side,shift);
        var gap=width-abs(r);
        var outward=vec2f(select(-1.,1.,r>=0.),0.);
        if(height-abs(t)<gap) {
            gap=height-abs(t);
            outward=vec2f(0.,select(-1.,1.,t>=0.));
        }
        let k=.70710678;
        let bevelA=width*(.69+.41*edges.y)-k*abs(r+t);
        let bevelB=height*(.74+.46*edges.z)-k*abs(r-t);
        if(bevelA<gap) { gap=bevelA; outward=vec2f(select(-k,k,r+t>=0.)); }
        if(bevelB<gap) { gap=bevelB; outward=vec2f(1.,-1.)*select(-k,k,r-t>=0.); }
        if(gap<=0.){ continue; }
        let face=digits(permute(cut+0x3fd2a537u));
        let tilt=.082*(face.xy-.5);
        let top=.043+.026*face.z-dot(shift,tilt);
        let slope=.44*gap;
        let above=pitch*min(top,slope);
        if(above<=bed.z){continue;}
        let mineral=.13+.86*face.w;
        let rim=.44*(axis*outward.x+side*outward.y);
        bed=select(vec4f(rim,above,.73*mineral),vec4f(tilt,above,mineral),top<=slope);
    }}
    return bed;
}
@compute @workgroup_size(8,8)
fn seedAggregate(@builtin(global_invocation_id) id:vec3u) {
    let size=textureDimensions(field);
    if(any(id.xy>=size)){return;}
    let uv=(vec2f(id.xy)+.5)/vec2f(size);
    let gravel=lay(vec4f(0.,0.,0.,.32),uv,100);
    let chip=lay(gravel,uv,250);
    textureStore(field,id.xy,vec4f(.5+chip.xy,chip.z/1.28,chip.w));
}
