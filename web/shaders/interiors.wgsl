// The atlas holds sixteen independent interiors. Clamp the footprint at
// both mip levels to avoid the neighbouring tenant washing into the glass.
fn gallery(room:u32,local:vec2f,size:f32)->vec3f {
    let cell=vec2f(f32(room&3u),f32(room>>2u));
    let lod=clamp(log2(max(.01,size*256.)),0.,8.);
    let inset=clamp(exp2(ceil(lod))/512.,.006,.5);
    let st=(cell+clamp(local,vec2f(inset),vec2f(1.-inset)))*.25;
    return textureSampleLevel(sheets,atlasSampler,st,3,lod).rgb;
}
// Addresses in Shopfronts.hpp. Use the instance foot, never a fragment
// position or screen coordinate. Both panes stay with the bay on LOD change.
fn medinaBay(foot:vec2f)->u32 {
    if(any(abs(foot-vec2f(88,222))>vec2f(14,25))){return 0u;}
    let addresses=array(vec2f(97,220),vec2f(98,232),vec2f(99,239),
                        vec2f(100,245),vec2f(77,199),vec2f(78,206));
    for(var i=0u;i<6u;i++){
        if(all(abs(foot-addresses[i])<vec2f(.61))){return i+1u;}
    }
    return 0u;
}
fn nearestBorder(q:vec2f)->f32 {
    return min(min(q.x,q.y),min(1.-q.x,1.-q.y));
}
fn rect(q:vec2f,centre:vec2f,radius:vec2f,s:f32)->f32 {
    let d=abs(q-centre)-radius;
    return 1.-smoothstep(-s,s,max(d.x,d.y));
}
fn roomSlope(p:vec3f,n:vec3f)->vec2f {
    let x=normalize(cross(vec3f(0,1,0),n));
    let v=vec2f(dot(x,p),dot(cross(x,n),p));
    let d=dot(n,p);
    return v*inverseSqrt(max(.00001,d*d+.035*dot(p,p)));
}
// Trace a real box behind the shopfront. The image plane is recessed, the
// lit side returns and soffit meet it at a stable edge, and the near plane
// carries displays, stone sills and curtains in front of the backdrop.
fn shopWindow(key:u32,pane:vec2f,slope:vec2f,span:f32,dist:f32)->vec3f {
    let room=key&15u;
    let seed=(key>>4u)&255u;
    let bay=key>>12u;
    let close=bay!=0u && dist<100.;
    let depth=select(vec2f(.075,.063),vec2f(.32,.26),bay!=0u);
    let offset=slope*depth;
    let back=pane+offset;
    let edge=nearestBorder(back);
    let reach=select(-pane,1.-pane,offset>=vec2f(0))/select(offset,vec2f(.00001),abs(offset)<vec2f(.00001));
    let t=clamp(min(reach.x,reach.y),0.,1.);
    let hit=pane+offset*t;
    let at=.5+(back-.5)*(.944-.016*f32(seed&3u));
    let picture=gallery(room,vec2f(select(at.x,1.-at.x,(seed&4u)!=0u),at.y),span);
    let vignette=.63+.37*smoothstep(0.,.09,edge);
    let light=smoothstep(.41,.91,picture.r)*smoothstep(.06,.44,picture.r-picture.b);
    var interior=picture*(.84+.026*f32((seed>>3u)&7u)+.34*light)*vignette;
    let pixel=clamp(span,.001,.09);
    let cavity=vec3f(.11,.074,.056);
    var reveal=cavity;
    if(close) {
        let dye=hash(vec2f(f32(bay),f32(seed)));
        let amber=vec3f(.82,.55,.28);
        let cream=vec3f(.74,.642,.51);
        let timber=vec3f(.37,.237,.126);
        let paint=mix(cream,timber,dye);
        let floorLight=smoothstep(.22,.81,t);
        let seams=1.-smoothstep(.004,.017,abs(fract(t*3.+.5)-.5));
        // Recessed floor, with a low reflection of the interior.
        if(reach.y<reach.x && hit.y>.5) {
            let floorTint=mix(cream*.53,timber,.45);
            let reflection=gallery(room,vec2f(hit.x,clamp(.81-(1.-t)*.61,.15,.97)),span*1.8);
            reveal=mix(floorTint,reflection,.29)*(.60+.40*floorLight);
        } else if(reach.y<reach.x) {
            let downlight=length((vec2f(fract(hit.x*2.),t)-.5)*vec2f(1.5,.8));
            reveal=paint*.42+amber*(exp(-downlight*11.)+.62*(1.-smoothstep(.031,.048,downlight)));
        } else {
            let lining=smoothstep(.018,.04,hit.y)*(1.-smoothstep(.91,.95,hit.y));
            reveal=mix(timber*.36,paint,lining)*(.39+.38*floorLight)*(1.-.23*seams);
            reveal+=amber*.24*exp(-abs(t-.86)*15.);
        }
    }
    var wall=mix(reveal,interior,smoothstep(-pixel,pixel,edge));
    if(close) {
        let near=pane+offset*.28;
        let border=nearestBorder(near);
        let visible=smoothstep(0.,pixel,border)*(1.-smoothstep(66.,100.,dist));
        let sill=rect(near,vec2f(.5,.98),vec2f(.51,.055),pixel);
        let groove=rect(near,vec2f(.5,.935),vec2f(.49,.003),pixel);
        var dressing=wall;
        if(bay==1u || bay==5u) {
            // Folded fabric behind the silk shop and florist windows.
            let side=min(near.x,1.-near.x);
            let edgeX=.081+.057*smoothstep(.0,.85,abs(near.y-.67)*1.3);
            let folds=sin(side*138.+.44*sin(near.y*3.14));
            let cloth=select(vec3f(.76,.55,.38),vec3f(.54,.25,.18),bay==5u)*(.66+.23*folds);
            dressing=mix(wall,cloth,1.-smoothstep(edgeX-pixel,edgeX+pixel,side));
        } else {
            // Hanging lights are a separate plane in front of the seating.
            let p=vec2f(fract(near.x*2.)-.5,near.y-.17);
            let cable=rect(p,vec2f(0,-.10),vec2f(.0025,.10),pixel);
            let shade=1.-smoothstep(.046-pixel,.046+pixel,length(p*vec2f(.61,1.2)));
            let cone=saturate(.14-length(p*vec2f(.6,1.7)));
            dressing=mix(dressing,vec3f(.08,.058,.04),cable);
            dressing=mix(dressing,vec3f(.92,.63,.32)*(.74+.32*step(.015,p.y)),shade);
            dressing+=vec3f(.79,.50,.22)*cone;
        }
        dressing=mix(dressing,vec3f(.41,.345,.27),sill);
        dressing=mix(dressing,vec3f(.89,.69,.39),groove);
        wall=mix(wall,dressing,visible);
    }
    let seal=1.-smoothstep(-.006,.009,nearestBorder(pane));
    return mix(wall,cavity,seal)*select(.78,1.,night());
}
// The six door leaves share a single vestibule, in the measured east face
// of LandmarksArrival.hpp. Position the doors on the actual glazing plane.
fn vestibuleLocal(w:vec3f)->vec3f {
    let q=w.xz-vec2f(-585.,82.25);
    return vec3f(dot(q,vec2f(-.2425356,.9701425)),w.y-12.45,
                 dot(q,vec2f(-.9701425,-.2425356)));
}
fn vestibule(q:vec3f,slope:vec2f,span:f32)->vec3f {
    let eye=vec2f(q.x,2.632-q.y);
    let across=eye+slope*.93;
    let lane=round(across.x/3.089);
    let pane=vec2f((across.x-lane*3.089)/3.089+.5,across.y/2.9+.047);
    let room=select(5u,4u,lane==0.);
    var c=gallery(room,pane,span)*vec3f(.87,.78,.656);
    let strip=abs(abs(pane.x-.5)-.43);
    let glow=vec3f(.92,.643,.307);
    c+=glow*exp(-strip*25.)*.25;
    c=mix(c,glow,1.-smoothstep(.003,.014,strip));
    let near=eye+slope*.29;
    let p=vec2f(abs(fract(near.x/3.089+.5)-.5),near.y/2.5);
    let mat=rect(p,vec2f(.0,.97),vec2f(.325,.057),max(.004,span));
    c=mix(c,vec3f(.20,.119,.088),mat);
    let logo=rect(p,vec2f(.0,.55),vec2f(.36,.009),max(.002,span));
    c=mix(c,vec3f(.78,.65,.45),logo*.62);
    let bevel=smoothstep(.00,.036,min(abs(p.x-.37),abs(p.y-.99)));
    return c*(.77+.23*bevel)*select(.72,1.,night());
}

// Warm homes and cooler offices. Each quad in Geo uses the same leading
// vertex for both triangles. A flat key from that surveyed corner stays
// attached through camera motion and the water reflection.
fn paneAddress(p:vec3f,n:vec3f,uv:vec2f,tint:vec3f,m:u32,fixed:bool)->u32 {
    if(!night() || !fixed || (m!=Facade && m!=Glass)){return 0u;}
    if(m==Glass && (uv.x>=1024. || abs(n.y)>.22 || p.y<3.15 || tint.g<.024 || tint.g>.49)){return 0u;}
    let a=bitcast<vec3u>(vec3i(floor(p*2.+.371)));
    return 1u | ((a.x*0x8da6b343u) ^ (a.z*0xd8163841u) ^ (a.y*0xcb1ab31fu));
}
fn roomRandom(seed:u32,cell:vec2i)->vec2f {
    var k=seed ^ (bitcast<u32>(cell.x)*0x8da6b343u) ^ (bitcast<u32>(cell.y)*0xd8163841u);
    k=(k^(k>>16u))*0x7feb352du;
    k=(k^(k>>15u))*0x846ca68bu;
    k^=k>>16u;
    return vec2f(f32(k&65535u),f32(k>>16u))/65536.;
}
fn homeLight(seed:u32,cell:vec2i,office:bool)->vec3f {
    let r=roomRandom(seed,cell);
    let tint=select(vec3f(1.,.675,.365),vec3f(.67,.87,1.),r.y<select(.18,.62,office));
    let power=fract(4.73*r.y);
    return tint*select(0.,.26+.73*power*power,r.x<select(.235,.38,office));
}
fn linearColour(c:vec3f)->vec3f {
    return select(c/12.92,pow((max(c,vec3f(0.))+.055)/1.055,vec3f(2.4)),c>vec3f(.04045));
}
fn encodeColour(v:vec3f)->vec3f {
    let c=max(vec3f(0.),v);
    return select(12.92*c,1.055*pow(c,vec3f(1./2.4))-.055,c>vec3f(.0031308));
}
fn roomRadiance(key:u32,atlas:bool,uv:vec2f,pix:vec2f,base:vec3f)->vec3f {
    let bay=select(uv/vec2f(3.92,3.48),uv*2.,atlas);
    let span=max(vec2f(.0001),select(pix/vec2f(3.92,3.48),pix*2.,atlas));
    let cell=select(vec2i(floor(bay)),vec2i(0),atlas);
    let office=!atlas && ((key>>5u)&3u)==0u;
    let f=fract(bay);
    let edge=min(f,1.-f);
    let frame=smoothstep(vec2f(.017)-span*.45,vec2f(.073)+span*.45,edge);
    let far=smoothstep(.6,1.58,select(min(span.x,span.y),max(span.x,span.y),atlas));
    let strength=homeLight(key,cell,office);
    let trim=.36+.64*frame.x*frame.y;
    let wall=select((.4+.53*base)*(.58+.44*f.y+.51*smoothstep(.73,.83,f.y)),.095+base*1.24,atlas);
    var result=wall*strength*(trim*.84);
    // Integrate adjacent bays at a frame boundary. Do not turn the entire
    // strip on and off when a window becomes smaller than a screen pixel.
    if(!atlas && max(span.x,span.y)>.08 && far<1.){
        let d=vec2i(sign(f-.5));
        let weight=saturate(.5-edge/span);
        let hor=mix(strength,homeLight(key,cell+vec2i(d.x,0),office),weight.x);
        let vert=mix(homeLight(key,cell+vec2i(0,d.y),office),homeLight(key,cell+d,office),weight.x);
        let filtered=mix(hor,vert,weight.y)*(.4+.53*base)*.72;
        result=mix(result,filtered,smoothstep(.08,.25,max(span.x,span.y)));
    }
    if(far>0.) {
        let block=bay/vec2f(4,3);
        let width=span/vec2f(4,3);
        let r=roomRandom(key,vec2i(floor(block)));
        let delta=abs(fract(block)-(.28+.44*r));
        let pin=saturate(.5+(.16-delta)/width)*saturate(.32/width);
        let distant=select(vec3f(1.,.63,.31),vec3f(.62,.84,1.),r.x>.79);
        result=mix(result,distant*(.009+(.17+.39*r.y)*pin.x*pin.y),far);
    }
    return result;
}

// Daytime rooms. Derivatives recover the two physical pane axes from the
// (padded) atlas quadrant. Only the view through the window moves. The anchors
// of the linen stay at the same address between triangles, LODs and cameras.
fn residentialPane(tint:vec3f,uv:vec2f,p:vec3f,dx:vec2f,dy:vec2f,
                   wx:vec3f,wy:vec3f)->vec3f {
    let world=p+scene.cam.eye.xyz;
    let st=fract(uv*2.);
    let span=(abs(dx)+abs(dy))*2.;
    let det=dx.x*dy.y-dx.y*dy.x;
    let home=uv.y<.5 && world.y>2.7;
    let close=home && abs(det)>1.e-12 && length(p)<145.;
    var sampleUV=uv;
    var folds=vec3f(0.);
    var closed=0.;
    if(close) {
        let horizontal=(wx*dy.y-wy*dx.y)/det;
        let vertical=(wy*dx.x-wx*dy.x)/det;
        let centre=world+.5*(horizontal*(.5-st.x)+vertical*(.5-st.y));
        let a=dot(centre,vec3f(1.656,2.878,.912));
        let b=dot(centre,vec3f(.385,.898,-1.94));
        let choice=smoothstep(-.41,.61,sin(a)*.54+cos(b)*.46);
        let filterWidth=span.y+.023;
        closed=smoothstep(-filterWidth,filterWidth,1.47*choice-.15-st.y);
        let crisp=1.-smoothstep(.025,.155,span.x);
        let ripple=sin(st.x*40.+sin(a))*crisp;
        let thread=cos(st.x*94.+.83*ripple)*(1.-smoothstep(.012,.064,span.x));
        let warm=.5+.5*sin(b);
        let fibre=mix(vec3f(.38,.405,.386),vec3f(.51,.478,.38),warm);
        let turned=1.-.17*smoothstep(.32,.5,abs(st.x-.5));
        let pleats=.88+.111*ripple+.048*thread+.073*cos(b);
        let shade=.943-.13*cos(st.y*192.)*(1.-smoothstep(.006,.039,span.y));
        folds=fibre*mix(pleats,shade,step(.5,uv.x))*turned;
        let fade=1.-smoothstep(88.,145.,length(p));
        closed*=fade;
        // The photographed room lies behind the reveal. Clip its parallax
        // to the individual quadrant so the neighbouring room cannot bleed.
        let side=normalize(horizontal);let up=normalize(vertical);
        let slope=vec2f(dot(side,p),dot(up,p));
        let normalDistance=abs(dot(p,cross(side,up)));
        let shift=slope*inverseSqrt(max(.0001,normalDistance*normalDistance+.18*dot(slope,slope)));
        let border=vec2f(clamp(max(span.x,span.y)*.27,.007,.22));
        let local=clamp(st+shift*vec2f(.042,.022)*fade,border,1.-border);
        sampleUV=.5*(floor(uv*2.)+local);
    }
    let detail=textureSampleGrad(sheets,atlasSampler,sampleUV,2,dx,dy).rgb;
    var base=linearColour(tint)*linearColour(detail);
    if(home) {
        base=base*vec3f(.77,.86,.81)+vec3f(.015,.034,.027);
        base=mix(base,folds,closed*.83);
    }
    return encodeColour(base);
}
