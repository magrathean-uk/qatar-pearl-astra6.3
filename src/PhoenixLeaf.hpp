#pragma once
// Private to Renderer.mm. Paint the first Leaves cell while its bytes are
// still premultiplied in sRGB. See docs/PhoenixLeaf.md for the card aspect.
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <span>

namespace pearl::phoenix {
namespace detail {

constexpr int atlas = 1024, cell = atlas / 2;
constexpr std::uint32_t seed = 0x8040da7eu;
constexpr double bladeWidth = 6.05;

// Use a local stream and double precision up to the final byte conversion.
// Fused multiply-adds on different CPUs can move a float across a byte boundary.
struct Random {
    std::uint32_t state;
    double range(double lo, double hi) noexcept {
        state ^= state << 13;
        state ^= state >> 17;
        state ^= state << 5;
        return lo + (hi-lo) * double(state >> 8) * 0x1p-24;
    }
};

inline double unit(double x) noexcept { return std::clamp(x, 0., 1.); }
inline double smooth(double x) noexcept {
    x = unit(x);
    return x*x*(3-2*x);
}

struct Colour { double r, g, b; };
inline Colour mix(Colour a, Colour b, double t) noexcept {
    return {a.r+(b.r-a.r)*t, a.g+(b.g-a.g)*t, a.b+(b.b-a.b)*t};
}

// Preserve the centre sampled by both the bent stock and the separate
// raised rib at Malaz Court. In these coordinates y increases towards the root.
inline double centre(double y) noexcept {
    double t = (507-y)/500;
    return 256 + 25*t*(1-t)*(t-.5);
}
inline double radius(double y) noexcept {
    double t = y/507;
    return 1.65 + 4.6*t + 5*t*t*t*t;
}

struct Cell {
    std::uint8_t* bytes;

    // Only one texel of edge coverage. Source-over allows the next rank
    // to cross a shaded blade without punching a translucent seam in it.
    void over(int x, int y, Colour c, double light, double coverage) const noexcept {
        if (x < 7 || x >= cell-7 || y < 7 || y >= cell-5 || coverage <= 0) return;
        auto* p = bytes + 4*(y*atlas+x);
        const double a = unit(coverage);
        auto channel = [&](double value, int k) {
            return std::uint8_t(a*std::clamp(value*light, 0., 255.) + (1-a)*p[k] + .5);
        };
        p[0] = channel(c.r,0);
        p[1] = channel(c.g,1);
        p[2] = channel(c.b,2);
        p[3] = std::uint8_t(a*255 + (1-a)*p[3] + .5);
    }

    void shaft() const noexcept {
        for (int y = 30; y < 507; ++y) {
            double r = radius(y), x0 = centre(y);
            Colour bark = mix({185,186,115}, {186,137,76}, smooth((y-360)/143.));
            for (int x = int(x0-r)-1; x <= int(x0+r)+1; ++x) {
                double d = x+.5-x0, u = d/r;
                // Three faces to the stalk with a straw ridge and dark, fibrous edges.
                double ridge = unit(1-std::abs(d+.24*r)*.86);
                double grain = double((x*61 + y/31*13) % 19) / 135;
                double light = .61 + .36*ridge + .34*(1-std::abs(u)) - .115*u + grain;
                over(x,y,bark,light,r+.5-std::abs(d));
            }
        }
    }

    // Sweep along the longer axis. The cross section follows the curve's
    // slope, keeping a steep pinna as substantial as a lateral one.
    void blade(int x, int y, int side, double reach, double rise, double width,
               double bow, double sun, double age, Random& rng) const noexcept {
        bool upright = rise > reach;
        double major = std::max(reach,rise), minor = std::min(reach,rise);
        double roll = rng.range(-.44,.44), twist = rng.range(-.65,.65);
        double kink = rng.range(-.11,.09)*minor;
        double sweep = roll*.42*minor;
        double face = rng.range(0,1) < .64 ? 1. : -1.;
        double dry = rng.range(0,1);
        double end = dry < .10 ? rng.range(.63,.91) : 1.;
        double bleach = end < 1 ? end-.19 : .65 + .46*dry;
        Colour pigment = mix({82,125,87}, {150,158,84}, age);
        for (int k = 0; k < int(major); ++k) {
            double t = (k+.5)/major;
            if (t > end+.05) break;
            double flex = unit((t-.74)/.26);
            double offset = t*(minor+(bow+sweep*(1-2*t))*(1-t)) + kink*flex*flex;
            double slope = (minor + bow*(1-2*t) + sweep*(1-6*t*(1-t)) + 2*kink*flex/.26)/major;
            double scale = std::sqrt(1+slope*slope);
            double axis = upright ? x+side*offset : y-offset;
            // Root constriction, a long straight fold, then a fine point.
            double taper = (.52 + .48*smooth(t*6)) * (1-.30*t-.70*t*t*t*t);
            double r = .5*width*taper*scale;
            double fold = std::clamp(roll+twist*(t-.4),-.72,.72);
            double light = sun*(.61+.38*smooth(t*2.9)+.065*t);
            double straw = smooth((t-bleach)*7);
            double sheen = smooth(1-3.2*std::abs(t-.52+.63*roll));
            Colour colour = mix(pigment, {194,151,85}, straw);
            for (int j = int(axis-r)-1; j <= int(axis+r)+1; ++j) {
                double d = j+.5-axis;
                // Cap the last subpixel strokes by their radius, so tips
                // fade through the cut once instead of leaving stray dots.
                double coverage = std::min(r,r+.5*scale-std::abs(d));
                if (coverage <= 0) continue;
                double u = d/std::max(.5,r);
                if (end < 1 && t > end+.027*u-.021*std::abs(u-fold)) continue;
                // Each folded leaflet has a shaded plane, a light plane
                // and one fine rib. Drift the fold as the blade twists.
                double crease = (u-fold)*r/scale;
                double facet = unit(.5+.81*face*crease);
                double glint = unit(1-.97*std::abs(crease));
                double stripe = unit(1-4*std::abs(u+.62*face));
                double grain = double((j*17+k*31+j*k) % 37)/360;
                double value = .58+(.43+.24*sheen)*facet+.32*glint
                              +.11*stripe-.08*std::abs(u)+grain;
                int px = upright ? j : x+(side < 0 ? -k-1 : k);
                int py = upright ? y-k-1 : j;
                over(px,py,colour,light*value,coverage/scale);
            }
        }
    }

    void rank(int side, bool front) const noexcept {
        Random rng{seed ^ (side < 0 ? 0xc672f19bu : 0u) ^ (front ? 0x6913b56du : 0u)};
        // Group roots are close together. The farther rank makes the long
        // outline, with foreshortened, raised folds crossing it in front.
        int groups = front ? 14 : 29;
        for (int group = 0; group < groups; ++group) {
            double s = (group+rng.range(.22,.78))/groups;
            double y0 = 458-423*s;
            double length = (96+126*smooth(s/.25)) * (1-.15*s-.61*s*s*s*s*s);
            double run = length*rng.range(.90,1.065);
            double rise = run*(.17+.26*s*s+rng.range(-.051,.049));
            // A slight turn exposes more of one distal rank. The stock
            // mirrors this cell, so the fuller side varies around the crown.
            if (side > 0) run *= 1+.14*smooth((s-.28)/.35);
            if (front) {
                run *= rng.range(.30,.68);
                rise += rng.range(12,43);
            }
            double bend = rng.range(.012,.22)*run;
            double tone = rng.range(.86,1.16) + (front ? .09 : 0);
            double warmth = rng.range(.08,.65)+.28*(1-s);
            int count = front ? int(rng.range(1,4)) : int(rng.range(1.3,5.61));
            for (int i = 0; i < count; ++i) {
                double fan = i-.5*(count-1);
                int y = int(y0-fan*3.6 + rng.range(-1,1));
                int x = int(centre(y)+.5+side*radius(y)*(front ? .27+.23*fan : .69+.09*fan));
                double reach = run*rng.range(.77,1.06);
                double advance = rise+fan*2.9+rng.range(-4,4);
                advance = std::clamp(advance, 8., double(y-10)*rng.range(.78,.98));
                double width = bladeWidth*rng.range(.72,1.17)*(1-.26*s*s);
                double bow = bend*rng.range(.62,1.27);
                double sun = tone*rng.range(.81,1.18);
                double age = unit(warmth+rng.range(-.27,.26));
                blade(x,y,side,std::min(reach,239.),advance,width,bow,sun,age,rng);
            }
        }
    }
};
} // namespace detail

inline void paint(std::span<std::uint8_t> pixels, std::size_t side) noexcept {
    using namespace detail;
    if (side != atlas || pixels.size() != atlas*atlas*4) return;
    Cell leaf{pixels.data()};
    for (int y = 0; y < cell; ++y)
        std::memset(pixels.data()+y*atlas*4,0,cell*4);

    // Basal spines, the two ranks of pinnae and the terminal fork. One
    // terminal leaflet continues the rib through the last few texels.
    leaf.shaft();
    Random rng{seed};
    for (int sign : {-1,1}) {
        for (int i = 0; i < 9; ++i) {
            double reach = 21+6*i+rng.range(-6,6);
            double rise = rng.range(10,28);
            int y = 491-6*i+int((rise-19)/4);
            leaf.blade(256+6*sign,y,sign,reach,rise,3.4,5,1,.98,rng);
        }
        leaf.rank(sign,false);
    }
    for (int sign : {-1,1}) leaf.rank(sign,true);
    leaf.blade(256,38,-1,14,26,5,-5,1.12,.4,rng);
    leaf.blade(256,38, 1, 0,30,5, 0,1.12,.4,rng);
}
} // namespace pearl::phoenix
