// Both displays live on the cabin meshes. Their UVs are in metres
// relative to the centre of the glass. Positive Y is up.
@group(2) @binding(1) var streetChart:texture_2d<f32>;

// 3 by 5 LCD glyphs (top row first).
const glyphs = array<u32,17>(
    0x7b6f,0x2c97,0x73e7,0x73cf,0x5bc9,0x79cf,0x79ef,0x7249,0x7bef,0x7bcf,
    0x6b6e,0x6bad,0x5bad,0x5fed,0x12a4,0x5bed,0x0000
);
fn glyph(pos:vec2f,code:u32,unit:f32,pixel:f32)->f32 {
    let xy=vec2f(pos.x,-pos.y)/unit+vec2f(1.5,2.5);
    let p=vec2u(max(xy,vec2f(0.)));
    if(any(xy<vec2f(0.)) || p.x>2 || p.y>4){return 0.;}
    let ink=(glyphs[min(code,16u)]>>(14u-3u*p.y-p.x))&1u;
    let border=abs(fract(xy)-.5);
    let aa=.45*pixel/unit;
    let mask=1.-smoothstep(.485-aa,.485+aa,max(border.x,border.y));
    return f32(ink)*mask;
}
fn speedLCD(p:vec2f,u:f32,px:f32)->f32 {
    let speed=u32(min(999.,scene.instruments.x+.5));
    let tens=(speed/10)%10;
    let shift=select(select(4.,2.,speed>9),0.,speed>99);
    let q=p+vec2f(u*shift,0);
    return glyph(q+vec2f(4.*u,0),select(16u,speed/100,speed>99),u,px)+
           glyph(q,select(16u,tens,speed>9),u,px)+glyph(q-vec2f(4.*u,0),speed%10,u,px);
}
fn unitsLCD(p:vec2f,u:f32,px:f32)->f32 {
    return glyph(p+vec2f(6.*u,0),12,u,px)+glyph(p+vec2f(2.*u,0),13,u,px)
          +glyph(p-vec2f(2.*u,0),14,u,px)+glyph(p-vec2f(6.*u,0),15,u,px);
}
fn dial(p:vec2f,value:f32,rev:bool,pixel:f32)->vec3f {
    let radius=length(p);
    let sweep=PI*1.5;
    let angle=1.25*PI-saturate(value)*sweep;
    let pointer=vec2f(cos(angle),sin(angle));
    let a=fract((1.25*PI-atan2(p.y,p.x))/(2.*PI)+.08)-.08;
    let mark=a*select(26.66667,32.,rev);
    let distanceToTick=abs(fract(mark+.5)-.5)*.0125;
    let major=abs(fract(mark*.25+.5)-.5)<.105;
    let ring=1.-smoothstep(.00028,.00055+pixel,abs(radius-.051));
    let tick=(1.-smoothstep(.00045,.00095+.62*pixel,distanceToTick))
        *smoothstep(select(.043,.039,major),select(.045,.041,major),radius)
        *(1.-smoothstep(.047,.049,radius))*select(0.,1.,a>=-.006 && a<=.756);
    let tint=select(vec3f(.55,.78,.99),vec3f(.99,.058,.025),rev && a>.596);
    let lengthwise=dot(p,pointer);
    let needle=(1.-smoothstep(.00063,.001+.69*pixel,abs(dot(p,vec2f(-pointer.y,pointer.x)))))
       *smoothstep(-.011,-.009,lengthwise)*(1.-smoothstep(.041,.044,lengthwise));
    let hub=1.-smoothstep(.005,.007,radius);
    let edge=vec3f(.028,.115,.305)*exp(-abs(radius-.049)*165.);
    return edge+tint*(.93*tick+.20*ring)+vec3f(1.32,.103,.016)*needle*(1.-hub);
}
fn cluster(p:vec2f,pixel:f32)->vec3f {
    var colour=vec3f(.003,.005,.008);
    if(abs(p.x)>.08) {
        let rev=p.x<0.;
        let q=vec2f(abs(p.x)-.155,p.y);
        return colour+dial(vec2f(select(q.x,-q.x,rev),q.y),
            select(scene.instruments.x/220.,scene.instruments.y/6000.,rev),rev,pixel);
    }
    let ink=speedLCD(p-vec2f(0,.013),.0058,pixel);
    let units=unitsLCD(p+vec2f(0,.010),.0018,pixel);
    let gear=scene.instruments.z;
    let origin=select(select(.008,.016,gear>=10.),0.,gear<0.);
    let mode=glyph(p+vec2f(origin,.034),select(10u,11u,gear<0.),.0035,pixel);
    let step=u32(max(gear,0.));
    let ratio=select(0.,glyph(p+vec2f(origin-.016,.034),select(step,1u,step==10),.0031,pixel),gear>0.)+
        select(0.,glyph(p+vec2f(-.016,.034),0,.0031,pixel),gear>=10.);
    colour+=vec3f(.70,.85,.97)*(ink+.79*units);
    colour+=vec3f(.124,.57,1.02)*(mode+ratio);
    return colour;
}
fn navigationMap(p:vec2f,pixel:f32)->vec3f {
    let point=p-vec2f(-.039,-.019);
    let heading=scene.instruments.w;
    let bearing=vec2f(sin(heading),-cos(heading));
    let right=vec2f(-bearing.y,bearing.x);
    let road=scene.cam.eye.xz+1600.*(point.x*right+point.y*bearing);
    let address=(road+vec2f(4512,3456))/vec2f(8192,6144);
    let field=textureSampleLevel(streetChart,atlasSampler,address,0.).r;
    let gulf=vec3f(.013,.105,.154);
    let urban=vec3f(.027,.04,.061);
    let land=vec3f(.066,.098,.104);
    let ground=mix(mix(gulf,urban,smoothstep(.012,.18,field)),land,smoothstep(.18,.32,field));
    let main=mix(vec3f(.18,.238,.295),vec3f(.69,.648,.456),smoothstep(.61,.98,field));
    let plan=mix(ground,main,smoothstep(.40,.61,field));
    // Live heading arrow and a dark keyline at the camera position.
    let q=vec2f(abs(point.x),point.y);
    let d=max(q.x+.44*q.y-.0056,-q.y-q.x*.36-.0065);
    let arm=1.-smoothstep(-pixel,.52*pixel,d);
    let keyline=1.-smoothstep(.0008,.0029+pixel,d);
    let blue=vec3f(.022,.481,1.42);
    return mix(mix(plan,urban,keyline),blue,arm);
}
fn consoleDisplay(p:vec2f,pixel:f32)->vec3f {
    if(p.x<.078){return navigationMap(p,pixel);}
    let q=p-vec2f(.118,0);
    let speed=speedLCD(q-vec2f(0,.033),.0044,pixel);
    let units=unitsLCD(q-vec2f(0,.012),.0023,pixel);
    let arrow=q+vec2f(0,.034);
    let arc=1.-smoothstep(.0004,.0015+pixel,abs(length(arrow)-.025));
    let heading=scene.instruments.w;
    let north=vec2f(-sin(heading),cos(heading));
    let local=vec2f(dot(arrow,vec2f(-north.y,north.x)),dot(arrow,north));
    let red=1.-smoothstep(.0052,.0055+pixel,abs(local.x)+abs(local.y)*.31);
    let tint=select(vec3f(.315,.424,.521),vec3f(.817,.072,.018),local.y>0.);
    let line=1.-smoothstep(.00043,.00073+pixel,abs(q.y));
    return vec3f(.006,.012,.019)+vec3f(.804,.936,.984)*speed+vec3f(.195,.49,.634)*(units+.41*arc+.24*line)
        +red*tint;
}
fn driverDisplay(uv:vec2f,p:vec3f,span:f32)->vec3f {
    var image=vec3f(0.);
    let pixel=clamp(span,.00015,.004);
    if(uv.x< -34.){image=consoleDisplay(uv+vec2f(36,0),pixel);}
    else {image=cluster(uv+vec2f(32,0),pixel);}
    let view=normalize(p);
    let glint=pow5(1.-abs(dot(view,scene.pane.z.xyz)));
    let ambient=vec3f(.006,.008,.011)+glint*vec3f(.12,.14,.18);
    return select(.75*image+ambient,.255*image,night());
}
