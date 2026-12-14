#pragma once
#include "DistrictsRoofs.hpp"
#include "QanatParkingDoor.hpp"

namespace pearl::districts {

// Individual street elevations use the same joinery, consoles and LODs as the
// rest of the island. All dimensions below are local to the reusable bay.
struct Quarter : Elevation {
    using Elevation::Elevation;

    // q318 and q326. The diamond sits behind the round reveal, with the
    // glazing in front of its centre and behind the raised stone ring.
    void gate() {
        constexpr Color cream{.973f,.918f,.796f};
        relief(0,.015f,width,.315f,.077f,limestone);
        relief(0,4.025f,width,.132f,.092f,cream);
        relief(0,4.163f,width,.237f,.205f,ivory);
        if (near) for (int j=-9;j<=9;++j)
            face(.231f*j,4.054f,.103f,.091f,.098f,{.727f,.581f,.412f},Tile);
        for (float s : {-1.f,1.f}) {
            float x=s*1.949f;
            relief(x,.085f,.57f,2.596f,.115f,cream);
            relief(x,2.535f,.687f,.089f,.163f,limestone);
            relief(x,2.612f,.73f,.101f,.196f,ivory);
            if (near) for (int k=1;k<=6;++k) face(x,.29f+k*.355f,.569f,.012f,.12f,limestone);
        }
        if (type==Bay::GateEye) {
            constexpr Vec3 c{0,3.33f,0}, axis{0,0,1};
            g.obox(c+axis*.049f,{.865f,.865f,.113f},cream,Stucco,0,0,pi*.25f);
            g.disc(c+axis*.117f,.345f,axis,{.147f,.228f,.223f},Glass,24);
            if (!far) g.lathe(c,axis,{{.475f,0},{.475f,.12f},{.429f,.147f},{.413f,.207f},
                {.365f,.207f},{.327f,.157f},{.327f,.112f}},ivory,Stucco,near?32:16);
        } else if (type==Bay::GatePortal) {
            arch(0,2.665f,.752f,.724f,.179f,ivory,limestone,ArchShape::Round,.212f);
            relief(0,.159f,1.514f,2.501f,.038f,bronze,Wood);
            for (float s : {-1.f,1.f}) {
                relief(.856f*s,.095f,.221f,2.567f,.18f,ivory);
                relief(.376f*s,.171f,.742f,2.471f,.067f,cream,Wood);
                if (near) for (float y : {.309f,1.274f})
                    relief(.376f*s,y,.604f,y<1?.814f:1.248f,.093f,ivory,Wood,.066f);
            }
            if (near) {
                for (int k=-6;k<=6;++k)
                    face(k*.105f,2.68f,.083f,.71f*std::sqrt(1-k*k/49.f),.101f,cream);
                relief(.083f,1.063f,.034f,.233f,.143f,bronze,Metal,.069f);
            }
            relief(0,.065f,1.899f,.141f,.282f,limestone,Stone);
        } else {
            for (float x : {-.674f,.674f}) window(x,1.182f,.906f,1.335f,x<0?1:-1);
            relief(0,1.042f,2.741f,.126f,.331f,ivory);
        }
    }

    void lowerWall() {
        if (type==Bay::ArcDoors) {
            for (float x : {-2.f,0.f,2.f}) {
                window(x,.213f,1.436f,2.335f,x==0?-1:0);
                arch(x,2.65f,.723f,.96f,.136f,chalk,pane,ArchShape::Round,.225f,true,true);
                if (!far) relief(x,.216f,1.366f,.61f,.124f,bronze,Wood,.054f);
            }
        } else if (type!=Bay::Plinth) {
            // Alternating solid yellow panels, pierced vents and narrow access doors.
            for (float x : {-3.176f,-1.076f,1.076f,3.176f}) relief(x,.051f,.235f,3.928f,.107f,chalk);
            if (type==Bay::Service) {
                louvre(-2.12f,1.109f,1.48f,2.632f,true);
                louvre(-2.12f,.457f,1.48f,.408f,true);
                relief(0,.065f,1.175f,2.886f,.06f,bronze,Wood);
                if (!far) {
                    relief(.428f,1.256f,.05f,.261f,.14f,limestone,Metal);
                    // The small access hatches in v02-1057 have a lamp and a
                    // narrow escutcheon, with the switches on the wall beside.
                    relief(0,3.05f,.408f,.147f,.126f,bronze,Metal);
                    face(0,3.067f,.331f,.079f,.133f,ivory,Paint);
                    relief(-.725f,1.445f,.136f,.292f,.098f,limestone,Metal);
                    if (near) {
                        face(-.725f,1.521f,.091f,.156f,.104f,iron,Metal);
                        face(.428f,1.144f,.101f,.432f,.07f,limestone,Metal);
                        for (float x : {-.588f,.588f})
                            relief(x,.34f,.058f,2.65f,.082f,umber,Wood);
                    }
                }
            }
        }
        relief(0,.014f,width,.323f,.155f,ivory,Stone);
        relief(0,3.908f,width,.492f,.26f,ivory);
        if (!far) relief(0,4.272f,width,.12f,.363f,chalk);
    }

    // The three-door canal stack has almost wall-wide slabs and a rhythm
    // of square piers aligned with the trumeaux between the arched lights.
    void deck() {
        bool black=type==Bay::CanalIron;
        balcony(.168f,6.31f,1.88f,black);
        if (far) return;
        relief(0,-.042f,6.39f,.066f,1.934f,chalk);
        for (float x : {-.951f,.951f}) {
            console(x,-.064f,1.88f,.118f);
            if (!black) g.box({x,.602f,1.761f},{.217f,.874f,.213f},chalk);
        }
    }

    void planter() {
        g.cone({},{0,.423f,0},.172f,.262f,clay,Tile,8);
        g.tube({0,.36f,0},{0,.453f,0},.285f,copper,Tile,10);
        for (int k=0;k<6;++k) {
            Vec3 d=right(k*2.4f), span=cross(d,up)*.412f;
            Vec3 foot=up*.377f, tip=foot+d*(k%2?.405f:.218f)+up*(.61f+.082f*k);
            g.quadUV(foot-span,foot+span,tip+span,tip-span,{.92f,.953f,.867f},Leaves,
                     2.505f,.495f,2.995f,.005f);
        }
    }

    // q300, v02-1049/1057. The canopies only shade groups of three low
    // windows. Full-height blank spandrels separate these groups.
    void canalside() {
        bool rosePair=type==Bay::RosePair;
        bool corso=type==Bay::Shade || type==Bay::HighSill;
        for (int j=0;j<rows;++j) {
            bool top=j==rows-1;
            float y=j*floorPitch;
            if (type==Bay::HighSill && j==0) {
                relief(0,y+1.64f,width,.065f,.106f,ivory);
                continue;
            }
            int n=corso?3:2;
            for (int i=0;i<n;++i) {
                float x=(i-(n-1)*.5f)*(rosePair?3.117f:1.917f);
                float h=top?2.312f:2.063f;
                int swatch=(j*3+i*2+int(type))%7;
                window(x,y+.275f,1.197f,h,swatch<4?swatch%2:swatch==4?-1:-3,chalk,Plaster);
                if (!rosePair && !top) {
                    arch(x,y+2.438f,.607f,.583f,.124f,chalk,salmon);
                    if (corso && !j) awning(x,y+2.995f,1.777f,{.699f,.417f,.449f},true);
                } else if (rosePair && !far && top) pediment(x,y+2.711f,1.625f);
            }
            if (j) relief(0,y-.097f,width,.167f,.209f,chalk);
        }
        cornice(rows*floorPitch,!rosePair);
    }

    // The garden walls at the bends are blind. The narrow openings are
    // recessed between pilasters on the street and bridge-facing returns.
    void villa() {
        if (type==Bay::GardenPair)
            for (float x : {-1.12f,1.12f}) window(x,.468f,1.218f,2.074f,1,ivory,Plaster);
        if (type!=Bay::Garden && type!=Bay::GardenPair) for (int j=0;j<rows;++j) {
            float y=j*floorPitch;
            bool timber=type==Bay::Timber, arches=type==Bay::Venetian;
            bool loggia=type==Bay::Recessed;
            int n=timber || loggia?2:3;
            for (int i=0;i<n;++i) {
                float x=(i-(n-1)*.5f)*(n==2?3.203f:1.891f);
                float h=arches?1.914f:2.137f;
                window(x,y+.28f,1.195f,h,(i+j)%3-1,chalk,Plaster);
                if (arches) {
                    arch(x,y+2.299f,.6f,.642f,.162f,ivory,pane,ArchShape::Round,.259f,true,true);
                    if (!far) arch(x,y+2.236f,.816f,.71f,.122f,chalk,{},ArchShape::Round,.507f,false);
                } else if (loggia || (type==Bay::Juliet && j && i!=1)) {
                    float w=loggia?2.312f:1.494f;
                    Color returnWall=loggia?Color{.732f,.369f,.297f}:limestone;
                    for (float s : {-1.f,1.f}) {
                        float u=x+s*w*.5f;
                        relief(u,y+.137f,.163f,2.579f,.643f,returnWall);
                        face(u,y+.137f,.174f,2.579f,.651f,chalk);
                    }
                    relief(x,y+2.708f,w+.207f,.165f,.686f,ivory);
                    relief(x,y+.074f,w+.204f,.129f,.742f,ivory);
                    if (!far) rail({x-w*.46f,y+.191f,.59f},{x+w*.46f,y+.191f,.59f},true);
                } else if (!far && (!j || i==1)) pediment(x,y+2.537f,1.612f);
                if (timber && !far) for (float s : {-1.f,1.f}) {
                    float sx=x+s*1.092f;
                    relief(sx,y+.278f,.51f,h,.144f,{.242f,.19f,.157f},Wood);
                    if (near) for (int k=0;k<12;++k)
                        face(sx,y+.37f+.162f*k,.406f,.032f,.15f,bronze,Wood);
                }
            }
            relief(0,y-.04f,width,.139f,.223f,ivory);
            if (arches && !far) for (int i=0;i<4;++i) {
                Vec3 p{1.891f*(i-1.5f),y+.187f,.431f};
                g.lathe(p,up,{{.144f,0},{.141f,.18f},{.091f,.26f},{.087f,1.839f},
                         {.131f,1.927f},{.15f,2.076f}},ivory,Stucco,near?10:5);
            }
            if (arches || (type==Bay::Juliet && !j)) balcony(y+.174f,5.88f,arches?.848f:.598f,false);
            if (type==Bay::Juliet && j && !far) {
                relief(0,y+.136f,1.958f,.134f,.786f,ivory);
                relief(0,y+.247f,1.833f,.679f,.748f,limestone,Stucco,.602f);
                relief(0,y+.886f,1.904f,.094f,.784f,chalk,Stucco,.58f);
            }
        }
        cornice(rows*floorPitch,true);
    }

    Geo build() {
        if (type>=Bay::GateEye && type<=Bay::GateWindow) gate();
        else if (type>=Bay::Panels && type<=Bay::Plinth) lowerWall();
        else if (type>=Bay::Pair && type<=Bay::HighSill) canalside();
        else if (type>=Bay::Juliet && type<=Bay::Garden) villa();
        else if (type==Bay::CanalDeck || type==Bay::CanalIron) deck();
        else if (type==Bay::Planter) planter();
        else if (type==Bay::Parking || type==Bay::Access) parking::build(*this);
        else return Elevation::build();
        return std::move(g);
    }
};

// The two gate roofs have separate ridges. Run clay rolls up the actual
// four hip planes, shortening each one where it meets the diagonal cap.
inline void gateRoof(Geo& shell,Geo& trim,Ring p,Vec3 centre,float spring) {
    if (length(p[1]-p[0])<length(p[2]-p[1])) std::rotate(p.begin(),p.begin()+1,p.end());
    for (Vec3& v:p) v=centre+(v-centre)*1.103f+up*spring;
    Vec3 s=(p[0]+p[3])*.5f, t=(p[1]+p[2])*.5f;
    float f=std::min(.48f,.44f*length(p[0]-p[3])/length(t-s));
    Vec3 a=s+(t-s)*f+up*1.281f, b=t+(s-t)*f+up*1.281f;
    Vec3 peaks[]{a,b,b,a};
    constexpr Color tile{.767f,.482f,.352f};
    trim.tube(a,b,.097f,tile,Tile,8);
    for (int i=0;i<4;++i) {
        int j=(i+1)%4;
        Vec3 v=p[i], w=p[j], u=peaks[i], r=peaks[j];
        shell.tri(v,w,r,clay,Tile);
        if (i%2==0) shell.tri(v,r,u,clay,Tile);
        trim.tube(v,u,.095f,tile,Tile,8);
        int n=int(length(w-v)/.205f);
        float hip=i%2?.5f:f;
        // The noses of the overlapping courses run between the raised rolls.
        for (int k=1;k<8;++k) {
            float x=k*.125f;
            Vec3 edge=v+(u-v)*x, end=w+(r-w)*x;
            Vec3 lift=up*.028f;
            trim.quad(edge,end,end+lift,edge+lift,clay*.84f,Tile);
            trim.quad(edge+lift,end+lift,end+(r-w)*.026f,edge+(u-v)*.026f,tile,Tile);
        }
        for (int k=0;k<n;++k) {
            float x=(k+.5f)/n;
            Vec3 foot=v+(w-v)*x;
            Vec3 crest=x<=hip?v+(u-v)*(x/hip):x>=1-hip?w+(r-w)*((1-x)/hip):u+(r-u)*((x-hip)/(1-2*hip));
            trim.tube(foot,crest,.064f,tile*(.949f+.021f*(k%4)),Tile,7);
        }
    }
}
} // namespace pearl::districts
