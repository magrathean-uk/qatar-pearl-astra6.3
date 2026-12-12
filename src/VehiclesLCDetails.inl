// LC300 VXR end panels. Coordinates on each half of an end are
// (distance from centre, height, setback). See End in VehiclesLC.inl.
namespace lc300 {
using Line = std::vector<Vec3>;
const Color gunmetal{.114f,.125f,.148f}, ledWhite{.8f,.876f,.972f};
const Line grilleBase{{0,.682f,.014f},{.35f,.684f,.014f},{.484f,.687f,.014f},
                      {.55f,.701f,.014f},{.603f,.731f,.014f}};

Vec3 onEnd(const End& e,Vec3 p) { return e(p.x,p.y,p.z); }

void band(const End& e,Geo& g,Color c,Material m,const Line& a,const Line& b) {
  assert(a.size()==b.size() && a.size()>=2);
  panel(g,int(a.size()),2,e.out(),c,m,[&](int i,int j){return onEnd(e,j?b[i]:a[i]);});
}

// Fold both edges of an aperture back into a recessed inner wall. Unlike a
// black panel on a white cap, these returns remain visible in profile.
void recess(const End& e,Geo& g,const Line& bottom,const Line& top,float depth,Color c,Material m) {
  assert(bottom.size()==top.size() && bottom.size()>=2);
  Line a=bottom,b=top;
  const int last=int(a.size())-1;
  for (int i=0;i<=last;++i) {
    float inset = i==0 && a[i].x>0 ? .009f : i==last ? -.009f : 0;
    a[i] = {a[i].x+inset,a[i].y+.009f,depth};
    b[i] = {b[i].x+inset,b[i].y-.009f,depth};
  }
  band(e,g,seal,Tyre,bottom,a);
  band(e,g,seal,Tyre,b,top);
  for (int k : {0,last}) if (bottom[k].x>0)
    band(e,g,seal,Tyre,{bottom[k],top[k]},{a[k],b[k]});
  band(e,g,c,m,a,b);
}

// A louvre has a deep lower return and a narrow glint on its leading edge.
// Stations follow the curved face and allow the metal to kick up at the ends.
void blade(const End& e,Geo& g,Line top,float height,bool bright) {
  Line lip=top,face=top,under=top;
  for (size_t i=0; i<top.size(); ++i) {
    lip[i].y-=height*.21f; lip[i].z-=.006f;
    face[i].y-=height*.87f; face[i].z-=.004f;
    under[i].y-=height; under[i].z+=bright?.023f:.015f;
  }
  band(e,g,bright?kChrome:gunmetal,bright?Chrome:Metal,lip,top);
  band(e,g,bright?satin:Color{.06f,.072f,.087f},bright?Metal:Tyre,face,lip);
  band(e,g,bright?kSteel:seal,bright?Chrome:Tyre,under,face);
}

void optic(const End& e,Geo& T,float x,float y,float radius,float setback) {
  Vec3 p=e(x,y,setback);
  Vec3 tangent=unit(e(x+.008f,y,setback)-e(x-.008f,y,setback));
  // The lens aims forward even where its housing follows the wing.
  Vec3 n=unit(e.out()+cross(tangent,up)*(.22f*e.side*e.dir));
  // Dished reflector, dark spacer, convex glass and a central light source.
  T.lathe(p,n,{{radius*.76f,-.031f},{radius*1.19f,-.009f},{radius*1.08f,.012f},{radius*.94f,.014f}},
          seal,Tyre,14);
  T.lathe(p,n,{{radius,.0f},{radius,.014f},{radius*.87f,.018f},{radius*.68f,.009f}},
          satin,Chrome,14);
  T.lathe(p,n,{{radius*.7f,.008f},{radius*.59f,.014f},{radius*.33f,.017f},{0,.018f}},
          {.25f,.323f,.39f},Glass,14);
  T.disc(p+n*.0185f,radius*.31f,n,{.64f,.73f,.83f},Lamp,10);
}

void lowerBumper(const End& e,Geo& P,Geo& T) {
  // Downturned corners either side of the centre chin, then the deep centre
  // intake, diagonal struts, outboard fog pockets and the continuous shelf.
  const Line foot{{0,.305f,.046f},{.352f,.304f,.046f},{.51f,.265f,.043f},{.589f,.257f,.038f},
                  {.62f,.257f,.038f},{.771f,.261f,.038f},{.853f,.265f,.036f},{.908f,.268f,.035f},
                  {.94f,.271f,.033f},{corner,.28f,0}};
  Line roll=foot;
  for (Vec3& v : roll) {v.y+=.021f;v.z=.001f;}
  band(e,P,{.78f,.79f,.79f},Paint,foot,roll);
  Line rim{{0,.356f,.005f},{.352f,.355f,.005f},{.508f,.333f,.005f},{.576f,.317f,.005f},
           {.616f,.344f,.005f},{.772f,.35f,.005f},{.85f,.349f,.004f},{.91f,.354f,.004f},
           {.938f,.361f,.006f},{corner,.364f,0}};
  band(e,P,kWhite,Paint,roll,rim);
  const Line crown{{0,.524f,.013f},{.35f,.524f,.013f},{.49f,.523f,.013f},{.515f,.519f,.013f},
                   {.539f,.5f,.013f},{.675f,.489f,.01f},{.826f,.519f,.009f},{.91f,.531f,.01f},
                   {.946f,.512f,.009f},{corner,.526f,0}};
  auto section=[](const Line& line,int first,int last){return Line(line.begin()+first,line.begin()+last+1);};
  recess(e,T,section(rim,0,4),section(crown,0,4),.072f,black,Tyre);
  recess(e,T,section(rim,5,8),section(crown,5,8),.05f,black,Tyre);
  for (int i : {4,8}) band(e,P,kWhite,Paint,section(rim,i,i+1),section(crown,i,i+1));
  for (int i=0;i<3;++i) {
    float y=.39f+i*.052f;
    blade(e,T,{{0,y,.041f},{.394f,y,.04f},{.544f-.018f*i,y+.009f,.037f}},.013f,false);
  }
  for (int i=0;i<2;++i) {
    float y=.39f+i*.053f;
    blade(e,T,{{.742f-.037f*i,y,.006f},{.849f,y+.012f,.022f},{.925f,y+.015f,.023f}},.014f,false);
  }
  // The brow projects past the diagonal strut and tapers to a point.
  band(e,T,seal,Tyre,{{.64f,.485f,.003f},{.696f,.482f,.003f},{.84f,.497f,.003f},{.932f,.492f,.002f}},
                     {{.64f,.49f,.003f},{.696f,.502f,0},{.84f,.533f,0},{.932f,.535f,0}});
  optic(e,T,.885f,.444f,.032f,.019f);
  Line ledge{{0,.566f,.004f},{.35f,.565f,.004f},{.49f,.567f,.004f},{.55f,.568f,.004f},
             {.635f,.57f,.004f},{.724f,.578f,.004f},{.833f,.606f,.009f},{.909f,.613f,.011f},
             {.948f,.616f,.01f},{corner,.618f,0}};
  band(e,P,kWhite,Paint,crown,ledge);
  const Line belt{{0,.628f,.017f},{.35f,.63f,.017f},{.49f,.632f,.017f},{.555f,.635f,.017f},
                  {.626f,.642f,.017f},{.713f,.65f,.017f},{.834f,.669f,.025f},{.908f,.687f,.026f},
                  {.948f,.691f,.024f},{corner,.695f,0}};
  recess(e,T,section(ledge,0,6),section(belt,0,6),.05f,black,Tyre);
  band(e,P,kWhite,Paint,section(ledge,6,9),section(belt,6,9));
  // Painted U-shaped grille cradle, flanked by set-back vertical air intakes.
  Line throat=grilleBase;
  throat.push_back({.709f,.744f,.016f});
  band(e,P,kWhite,Paint,section(belt,0,5),throat);
  band(e,P,kWhite,Paint,{throat[4],throat[5]},{{.638f,.926f,.014f},{.701f,.929f,.014f}});
  const Line vent{{.701f,.929f,.014f},{.872f,.949f,.018f}};
  recess(e,T,{belt[5],belt[6]},vent,.068f,black,Tyre);
  for (int i=0;i<4;++i) {
    float y=.69f+.069f*i;
    blade(e,T,{{.672f+.004f*i,y,.004f},{.748f,y+.008f,.009f},{.84f+.009f*i,y+.024f,.015f}},.025f,false);
  }
  band(e,P,kWhite,Paint,section(belt,6,9),{vent[1],{.91f,.953f,.018f},{.948f,.965f,.018f},{corner,.997f,0}});
}

void grille(const Shell& h,const End& e,Geo& T) {
  // The surround narrows at the foot. The two extra bends on each crossbar
  // reflect the wing separately from the centre of the grille.
  Line top{{0,0,.012f},{.35f,0,.012f},{.516f,0,.012f},{.594f,0,.012f},{.647f,0,.012f}};
  for (Vec3& p:top) p.y=h.noseY(p.x);
  recess(e,T,grilleBase,top,.07f,black,Tyre);
  for (int i=0;i<4;++i) {
    float w=.601f+.013f*i, y=.758f+.114f*i;
    float rise=i==3 ? -.019f : .019f;
    blade(e,T,{{0,y,.012f},{w-.172f,y+.002f,.012f},{w-.127f,y+.004f,.013f},
               {w-.111f,y+.008f,.017f},{w,y+rise,.022f}},i==3?.057f:.052f,true);
    if (i<3) {
      band(e,T,satin,Chrome,{{0,y+.012f,.027f},{w-.13f,y+.013f,.027f},{w,y+.033f,.037f}},
                             {{0,y+.018f,.026f},{w-.13f,y+.019f,.026f},{w,y+.039f,.036f}});
    }
  }
  // The raised rails on both sides of the grille also cover the lamp joints.
  T.pipe({e(.535f,.7f,.012f),e(.603f,.731f,.012f),e(.638f,.926f,.012f),e(.647f,1.113f,.012f)},
         .011f,seal,Tyre,6);
}

void headlamp(const Shell& h,const End& e,Geo& T) {
  const Line foot{{.638f,.926f,.014f},{.701f,.929f,.014f},{.872f,.949f,.018f},
                  {.91f,.953f,.018f},{.948f,.965f,.018f},{corner,.997f,0}};
  Line top{{.647f,0,.012f},{.709f,0,.012f},{.87f,0,.012f},{.91f,0,.012f},
           {.948f,0,.012f},{corner,0,0}};
  for (Vec3& p:top) p.y=h.noseY(p.x);
  // Stepped smoked surround. The main light guide turns up on the outside
  // of the three reflector cells and continues round onto the wing.
  band(e,T,black,Tyre,foot,top);
  band(e,T,{.104f,.138f,.169f},Glass,
       {{.65f,.949f,.008f},{.785f,.96f,.008f},{.877f,.973f,.008f},{.915f,.981f,.007f},{.944f,1.002f,.006f}},
       {{.656f,1.113f,.007f},{.783f,1.121f,.007f},{.878f,1.121f,.007f},{.921f,1.119f,.007f},{.958f,1.108f,.005f}});
  for (int i=0;i<3;++i) {
    float x=.692f+.076f*i, y=1.055f+.006f*i;
    // Chamfered rectangular reflector wells around the round projectors.
    auto rim=[&](int k,float scale,float d) {
      constexpr P2 cuts[]={{-1,-.7f},{-.78f,-1},{.78f,-1},{1,-.7f},
                           {1,.7f},{.78f,1},{-.78f,1},{-1,.7f}};
      P2 a=cuts[k%8];
      return e(x+.036f*scale*a.x,y+.031f*scale*a.y,d);
    };
    for (int k=0;k<8;++k) {
      int a=e.side>0?k+1:k, b=e.side>0?k:k+1;
      T.quad(rim(a,1,-.004f),rim(b,1,-.004f),rim(b,.82f,.004f),rim(a,.82f,.004f),satin,Chrome);
    }
    optic(e,T,x,y,.0235f,.006f);
  }
  Line outer{{.649f,.953f,-.005f},{.786f,.967f,-.006f},{.871f,.978f,-.007f},
             {.907f,.99f,-.008f},{.925f,1.009f,-.008f},{.948f,1.105f,-.009f}};
  Line inner{{.651f,.991f,-.006f},{.785f,1.003f,-.007f},{.859f,1.011f,-.008f},
             {.882f,1.018f,-.008f},{.895f,1.034f,-.009f},{.918f,1.114f,-.01f}};
  band(e,T,ledWhite,Lamp,outer,inner);
  Line lip=outer;
  for (Vec3& v:lip) { v.y-=.01f; v.z+=.005f; }
  band(e,T,kChrome,Chrome,lip,outer);
  band(e,T,satin,Chrome,{{.659f,1.102f,-.001f},{.815f,1.108f,-.001f},{.909f,1.111f,-.001f}},
                         {{.657f,1.113f,0},{.815f,1.12f,0},{.914f,1.121f,0}});
  auto wing = [&](float t,float y){return h.side(e.side,t,y,.003f);};
  Vec3 n{e.side,0,0};
  panel(T,4,2,n,kLcGloss,Glass,[&](int i,int j) {
    float t=std::array{turn,.29f,.342f,.373f}[i];
    return wing(t,j ? 1.14f-.011f*i : .997f+.032f*i);
  });
  band(e,T,{.41f,.46f,.51f},Chrome,{{.933f,1.062f,-.012f},{.955f,1.058f,-.014f},{corner,1.051f,0}},
                                 {{.94f,1.094f,-.012f},{.955f,1.092f,-.014f},{corner,1.082f,0}});
  panel(T,3,2,n,satin,Chrome,[&](int i,int j) {
    return h.side(e.side,turn+.038f*i,1.051f+.016f*i+j*(.031f-.008f*i),.006f);
  });
}

void frontTrim(const Shell& h,Geo& T,const char* number) {
  // Oval radar boss sits proud of the bars. The plate has its own bracket
  // in the lower mouth so that no louvre passes through the numerals.
  const float z=-h.half();
  Face f=frontFace({0,.967f,z-.013f});
  for (int i=0;i<32;++i) {
    float a=2*kPi*i/32,b=2*kPi*(i+1)/32;
    Vec3 l=f.at(.129f*std::cos(a),.089f*std::sin(a)),r=f.at(.129f*std::cos(b),.089f*std::sin(b));
    T.tri(f.c,l,r,black,Glass);
    T.quad(l,l-front*.035f,r-front*.035f,r,black,Tyre);
  }
  toyotaMark(T,f,0,0,.236f);
  T.disc({0,.793f,z+.014f},.018f,front,gunmetal,Glass,12);
  T.box({0,.431f,z+.02f},{.548f,.135f,.039f},seal,Tyre);
  plate(T,{0,.431f,z-.003f},.52f,.11f,-1,number);
}

constexpr Color ruby{.277f,.019f,.032f}, red{.584f,.024f,.036f}, brake{.975f,.067f,.046f};

void tailgate(const Shell& h,const End& e,Geo& P,Geo& T,bool lod) {
  // Form the sill, bumper step, tailgate and licence plate pocket from one
  // section. Inset the centre of the pressing, feathering into the cheeks.
  const std::vector<float> xs = lod ? std::vector<float>{0,.43f,.81f,.928f,corner} :
    std::vector<float>{0,.295f,.36f,.395f,.435f,.463f,.56f,.73f,.819f,.875f,.918f,.952f,corner};
  const std::vector<P2> profile = lod ?
    std::vector<P2>{{.372f,.03f},{.539f,0},{.982f,.022f},{1.254f,.016f}} :
    std::vector<P2>{{.372f,.053f},{.402f,.021f},{.491f,.004f},{.531f,.001f},{.558f,.005f},
                    {.585f,.047f},{.606f,.044f},{.659f,.024f},{.713f,.02f},{.752f,.019f},
                    {.892f,.015f},{.933f,.009f},{.968f,-.005f},{1.115f,-.006f},{1.254f,.013f}};
  panel(P,int(xs.size()),int(profile.size()),rear,kWhite,Paint,[&](int i,int j) {
    float x=xs[i]; auto [y,d]=profile[j];
    if (!lod && j<2) {
      float rise=1-smooth01((x-.79f)/.075f);
      y+=rise*(j==0?.082f:.073f);
    }
    if (!lod && j>=8 && j<=11) {
      float taper=smooth01((x-.337f-.05f*(y-.7f)/.24f)/.074f);
      d+=(1-taper)*(j==8?.013f:.042f);
    }
    return e(x,y,d);
  });
  // Round the last shoulder into the rear screen. The glass sits behind
  // the polished garnish. Terminate at the very same corner as the D-pillar.
  panel(P,int(xs.size()),3,{0,1,1},kWhite,Paint,[&](int i,int j) {
    float x=xs[i];
    Vec3 a=e(x,1.254f,lod?.016f:.013f), b=h.screen(true,e.side*x/corner,0);
    return j==0?a:j==2?b:mix3(a,b,.5f)+Vec3{0,.017f,.015f};
  });
  if (lod) {
    band(e,T,ruby,Lamp,{{.573f,.988f,0},{.875f,.99f,0},{.95f,1.007f,0}},
                        {{.46f,1.211f,0},{.87f,1.212f,0},{.956f,1.195f,0}});
    return;
  }
  // Lower black diffuser and the two narrow reflectors in its outer ends.
  band(e,T,seal,Tyre,{{0,.306f,.055f},{.38f,.31f,.055f},{.72f,.324f,.054f},{.844f,.34f,.046f}},
                     {{0,.462f,.015f},{.38f,.462f,.015f},{.72f,.462f,.015f},{.823f,.457f,.01f}});
  for (float y : {.359f,.389f})
    blade(e,T,{{0,y,.028f},{.335f,y,.028f},{.711f,y+.012f,.027f},{.805f,y+.014f,.033f}},.011f,false);
  band(e,T,black,Tyre,{{.902f,.371f,.008f},{.936f,.372f,.007f},{.95f,.39f,.004f}},
                      {{.866f,.51f,-.007f},{.925f,.52f,-.006f},{.952f,.504f,-.006f}});
  band(e,T,ruby,Lamp,{{.585f,.401f,.004f},{.762f,.401f,.004f}},
                     {{.589f,.419f,.002f},{.758f,.42f,.002f}});
  blade(e,T,{{0,.576f,.014f},{.41f,.575f,.014f},{.764f,.578f,.014f}},.017f,true);
  blade(e,T,{{0,1.289f,.004f},{.415f,1.288f,.004f},{.747f,1.284f,.002f},{.798f,1.28f,.004f}},.027f,true);
  T.pipe({e(.76f,.588f,.023f),e(.808f,.669f,.016f),e(.817f,.899f,.007f),e(.811f,.987f,-.014f)},
          .004f,seal,Tyre,5);
}

void tailLamps(const Shell& h,const End& e,Geo& T,Geo& B) {
  // The lower edge is clear and the lit section makes a dogleg up towards
  // the badge. Wrap the outer optic and its brake overlay onto the quarter.
  Line a{{.565f,.986f,-.008f},{.646f,.984f,-.008f},{.803f,.985f,-.008f},{.885f,.99f,-.008f},
         {.927f,.995f,-.01f},{.953f,1.005f,-.012f},{corner,1.022f,0}};
  Line b{{.454f,1.203f,-.012f},{.601f,1.209f,-.012f},{.801f,1.211f,-.012f},{.88f,1.208f,-.012f},
         {.92f,1.203f,-.014f},{.951f,1.186f,-.02f},{corner,1.166f,0}};
  band(e,T,black,Tyre,a,b);
  band(e,T,ruby,Lamp,{{.548f,1.047f,-.019f},{.65f,1.045f,-.019f},{.797f,1.046f,-.019f},{.87f,1.05f,-.019f},
                      {.925f,1.057f,-.025f},{.953f,1.069f,-.025f},{.969f,1.077f,-.03f}},
                     {{.49f,1.188f,-.02f},{.638f,1.194f,-.02f},{.795f,1.195f,-.02f},{.872f,1.191f,-.02f},
                      {.925f,1.185f,-.026f},{.953f,1.174f,-.033f},{.969f,1.153f,-.035f}});
  Line lower{{.512f,1.17f,-.029f},{.573f,1.053f,-.029f},{.618f,1.052f,-.029f},{.794f,1.053f,-.029f},
             {.874f,1.057f,-.03f},{.919f,1.063f,-.034f},{.947f,1.074f,-.043f}};
  Line upper{{.585f,1.171f,-.029f},{.624f,1.11f,-.029f},{.65f,1.105f,-.029f},{.795f,1.105f,-.029f},
             {.874f,1.11f,-.03f},{.923f,1.116f,-.034f},{.95f,1.122f,-.043f}};
  band(e,T,red,Lamp,lower,upper);
  for (Line* line : {&lower,&upper}) for (Vec3& v:*line) v.z-=.005f;
  band(e,B,brake,Lamp,lower,upper);
  for (int i=0;i<4;++i) {
    float x=.622f+.034f*i;
    band(e,T,red,Lamp,{{x,1.005f,-.021f},{x+.022f,1.005f,-.021f}},
                       {{x,1.027f,-.022f},{x+.022f,1.027f,-.022f}});
    float cx=.843f+.032f*(i%2), cy=1.14f+.028f*(i/2);
    Vec3 p=e(cx,cy,-.028f);
    T.disc(p,.01f,rear,red,Lamp,8);
    B.disc(p+rear*.005f,.01f,rear,brake,Lamp,8);
  }
  band(e,T,kSteel,Chrome,{{.827f,1.008f,-.021f},{.898f,1.012f,-.021f},{.94f,1.022f,-.023f}},
                         {{.827f,1.029f,-.022f},{.898f,1.033f,-.022f},{.941f,1.043f,-.024f}});
  T.pipe({e(.806f,.988f,-.017f),e(.807f,1.11f,-.035f),e(.809f,1.215f,-.021f)},.004f,seal,Tyre,6);
  for (int layer=0; layer<3; ++layer) {
    panel(layer==2?B:T,4,2,{e.side,0,0},layer==0?black:layer==1?red:brake,layer==0?Tyre:Lamp,
          [&](int i,int j){
      float t=h.tail()-.057f*i;
      float y=layer==0 ? (j?1.166f-.012f*i:1.022f+.008f*i) : (j?1.144f-.011f*i:1.071f+.006f*i);
      return h.side(e.side,t,y,.003f+.003f*layer);
    });
  }
}

void spoiler(const Shell& h,Geo& P,Geo& T,Geo& B) {
  auto point=[&](int i,float d,float dy){
    float u=i/8.f-1;
    Vec3 p=h.screen(true,u,1);
    return p+Vec3{0,dy-.015f*u*u,d*(1-.24f*u*u)};
  };
  panel(P,17,4,up,kWhite,Paint,[&](int i,int j){
    return point(i,std::array{0.f,.048f,.138f,.16f}[j],std::array{0.f,.014f,.011f,-.004f}[j]);
  });
  panel(T,17,2,rear,seal,Tyre,[&](int i,int j){return point(i,j?.16f:.144f,j?-.004f:-.051f);});
  panel(T,17,2,{0,-1,0},seal,Tyre,[&](int i,int j){return point(i,j?.144f:0,j?-.051f:-.042f);});
  for (int side : {0,16})
    panel(P,4,2,{side?1.f:-1.f,0,0},kWhite,Paint,[&](int i,int j){
      if (j) return point(side,std::array{0.f,.048f,.138f,.16f}[i],std::array{0.f,.014f,.011f,-.004f}[i]);
      return point(side,.048f*i,-.042f-.003f*i);
    });
  for (int layer=0;layer<2;++layer)
    panel(layer?B:T,13,2,rear,layer?brake:ruby,Lamp,[&](int i,int j){
      return point(i+2,.164f+.005f*layer,j?-.013f:-.034f);
    });
}

void mirror(const Shell& h,float sx,Geo& T) {
  // Taper the cap and indicator around the leading edge. The outer mirror
  // face is ordinary chrome and does not use the cabin reflection UVs.
  Vec3 mount=h.side(sx,1.82f,1.255f);
  T.beam(mount-Vec3{sx*.041f,0,0},mount+Vec3{sx*.091f,.092f,0},.068f,.087f,seal,Tyre);
  Vec3 centre{sx*1.07f,1.383f,mount.z};
  auto cap=[&](int i,int j) {
    float a=2*kPi*i/16;
    float scale=std::array{.16f,.75f,.977f,1.f,.96f,.881f}[j];
    float dx=std::cos(a), dy=std::sin(a);
    return centre+Vec3{sx*scale*.111f*dx,scale*(.077f*dy+.012f*dx),
                       std::array{-.104f,-.084f,-.044f,.018f,.047f,.05f}[j]-.018f*dx*scale};
  };
  for (int i=0;i<16;++i) {
    bool dark=i>=8;
    for (int j=0;j<5;++j) {
      bool chrome=!dark && j<4, indicator=i==8 && (j==1 || j==2);
      Vec3 a=cap(i,j),b=cap(i+1,j),c=cap(i+1,j+1),d=cap(i,j+1);
      Color col=indicator?ledWhite:chrome?satin:seal;
      Material mat=indicator?Lamp:chrome?Chrome:Tyre;
      if (sx>0) T.quad(a,b,c,d,col,mat); else T.quad(b,a,d,c,col,mat);
    }
    Vec3 a=cap(i,5),b=cap(i+1,5);
    T.tri(centre+rear*.052f,sx>0?a:b,sx>0?b:a,kSteel,Chrome);
    a=cap(i,0); b=cap(i+1,0);
    T.tri(centre+front*.105f,sx>0?b:a,sx>0?a:b,satin,Chrome);
  }
}

void calliper(Geo& T,Vec3 wc) {
  // Put the fixed bridge high over the disc so the swept front spokes
  // clear it at steering lock. It is part of the body, never a spinning decal.
  float sx=wc.x>0 ? 1.f:-1.f;
  auto casting=[&](int i,bool outer,float x) {
    float a=-.146f+i*.114f;
    float r=outer ? .208f-.008f*std::abs(i-3) : .122f+.006f*std::abs(i-3);
    return wc+Vec3{sx*x,r*std::cos(a),r*std::sin(a)};
  };
  for (int j=0;j<3;++j) {
    Vec3 n=j==0 ? Vec3{sx,0,0} : Vec3{0,.98f,.2f}*(j==1?1.f:-1.f);
    panel(T,7,2,n,j==0 ? Color{.48f,.432f,.364f}:gunmetal,Metal,[&](int i,int k){
      return casting(i,j==0 ? k : j==1,j!=0 && !k ? -.039f : .024f);
    });
  }
  for (int end : {0,6})
    panel(T,2,2,end?rear:front,gunmetal,Metal,[&](int i,int j) {return casting(end,i,j?.024f:-.039f);});
}

void distantNose(const Shell& h,const End& e,Geo& P,Geo& T) {
  Line a{{0,.305f,.04f},{.59f,.261f,.04f},{.856f,.265f,.036f},{.93f,.27f,.034f},{corner,.28f,0}};
  Line b{{0,.548f,.012f},{.59f,.549f,.012f},{.856f,.55f,.012f},{.93f,.56f,.012f},{corner,.58f,0}};
  Line c{{0,.934f,.014f},{.635f,.934f,.014f},{.856f,.95f,.014f},{.93f,.96f,.014f},{corner,.997f,0}};
  Line d=c;
  for (Vec3& v:d) {v.y=h.noseY(v.x);v.z=.012f;}
  band(e,P,kWhite,Paint,a,b);
  band(e,T,seal,Tyre,{b[0],b[1],b[2]},{c[0],c[1],c[2]});
  band(e,P,kWhite,Paint,{b[2],b[3],b[4]},{c[2],c[3],c[4]});
  band(e,T,seal,Tyre,{c[0],c[1]},{d[0],d[1]});
  band(e,T,kSteel,Metal,{c[1],c[2],c[3],c[4]},{d[1],d[2],d[3],d[4]});
  band(e,T,black,Tyre,{{0,.35f,0},{.598f,.33f,0}},{{0,.515f,0},{.53f,.515f,0}});
  for (float y : {.742f,.857f,.972f,1.084f})
    band(e,T,kSteel,Metal,{{0,y-.04f,0},{.58f,y-.034f,0}},{{0,y,0},{.58f,y+.006f,0}});
  band(e,P,kWhite,Paint,{{0,.631f,.005f},{.612f,.634f,.005f},{.695f,.646f,.005f}},
                       {{0,.682f,.005f},{.607f,.711f,.005f},{.692f,.723f,.005f}});
  band(e,T,ledWhite,Lamp,{{.651f,.954f,0},{.876f,.972f,0},{.928f,.991f,0}},
                        {{.651f,.991f,0},{.857f,1.008f,0},{.927f,1.091f,0}});
}

void body(const Spec& s,bool lod,Geo& P,Geo& T,Geo& B,const char* number) {
  Shell h{s};
  for (float sx : {-1.f,1.f}) {
    quarterPanels(h,sx,lod,P,T);
    cabinSide(h,sx,lod,P,T);
    End nose{h.half(),sx,-1}, aft{h.half(),sx,1};
    tailgate(h,aft,P,T,lod);
    if (lod) distantNose(h,nose,P,T);
    else {
      lowerBumper(nose,P,T);
      grille(h,nose,T);
      headlamp(h,nose,T);
      tailLamps(h,aft,T,B);
      mirror(h,sx,T);
    }
  }
  bonnet(h,lod,P,T);
  windscreen(h,false,lod,P,T);
  windscreen(h,true,lod,P,T);
  roof(h,lod,P,T);
  T.box({0,.371f,0},{1.28f,.177f,s.L-.31f},black,Tyre);
  for (int i=0;i<4;++i) {
    Vec3 wc=wheelCentre(s,i);
    if (lod) {
      Vec3 axis{i%2 ? 1.f:-1.f,0,0};
      T.tube(wc-axis*.1325f,wc+axis*.1325f,s.wr,kTyre,Tyre,10);
      T.disc(wc+axis*.135f,.254f,axis,{.36f,.38f,.4f},Metal,10);
    } else calliper(T,wc);
  }
  if (lod) return;
  frontTrim(h,T,number);
  spoiler(h,P,T,B);
  T.roundedBox({0,.391f,h.half()-.027f},{.145f,.113f,.036f},.016f,seal,Tyre,0,1);
  Face f=rearFace({0,0,h.half()+.009f});
  toyotaMark(T,f,0,1.121f,.169f);
  text(T,f,"LAND CRUISER",0,1.004f,.036f,.029f,.058f,.005f,.005f,true,kChrome,Chrome);
  End gate{h.half(),1,1};
  Vec3 tangent=unit(gate(.71f,.912f)-gate(.57f,.912f));
  Face badge{gate(.64f,.912f,.004f),tangent,up,cross(tangent,up)};
  text(T,badge,"VXR",0,0,.033f,.024f,.04f,.005f,.004f,true,kSteel,Chrome);
  T.box({0,.929f,h.half()-.027f},{.26f,.016f,.031f},seal,Tyre);
  T.disc({.061f,.928f,h.half()-.009f},.012f,rear,kSteel,Glass,10);
  plate(T,{0,.818f,h.half()-.044f},.52f,.11f,1,number);
}
} // namespace lc300
