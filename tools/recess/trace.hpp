#pragma once
#include "io.hpp"
#include <algorithm>
#include <tuple>

namespace pearl::recess {
constexpr float radius = 2.2f;

inline float axis(Vec3 p, int k) { return k == 0 ? p.x : k == 1 ? p.y : p.z; }
inline float reciprocal(float x) {
    return std::abs(x) < 1e-18f ? std::copysign(1e18f, x) : 1.f / x;
}

struct Box {
    Vec3 lo{1e30f,1e30f,1e30f}, hi{-1e30f,-1e30f,-1e30f};
    void add(Vec3 p) {
        lo = {std::min(lo.x,p.x), std::min(lo.y,p.y), std::min(lo.z,p.z)};
        hi = {std::max(hi.x,p.x), std::max(hi.y,p.y), std::max(hi.z,p.z)};
    }
    float entry(Vec3 o, Vec3 inv) const {
        Vec3 a = lo-o, b = hi-o;
        float x = a.x*inv.x, y = a.y*inv.y, z = a.z*inv.z;
        float X = b.x*inv.x, Y = b.y*inv.y, Z = b.z*inv.z;
        float first = std::max({0.f, std::min(x,X), std::min(y,Y), std::min(z,Z)});
        float last = std::min({std::max(x,X), std::max(y,Y), std::max(z,Z)});
        return first <= last ? first : radius;
    }
};

struct Triangle {
    Vec3 a, ab, ac, normal;
    Vec3 centre() const { return a + (ab+ac)*(1.f/3.f); }

    // Two-sided. Test the original receiver plane too, so a nearly coincident
    // finish or the back of a duplicated face cannot darken a flat wall.
    void intersect(Vec3 p, Vec3 n, Vec3 o, Vec3 d, float& best) const {
        Vec3 h = cross(d, ac);
        float det = dot(ab, h);
        if (std::abs(det) < 1e-12f) return;
        Vec3 s = o-a;
        float inv = 1.f/det, u = dot(s, h)*inv;
        if (u < 0 || u > 1) return;
        Vec3 q = cross(s, ab);
        float v = dot(d, q)*inv;
        if (v < 0 || u+v > 1) return;
        float t = dot(ac, q)*inv;
        if (t <= .0015f || t >= best) return;
        if (std::abs(dot(normal,n)) > .999f && std::abs(dot(p-a,normal)) < .009f) return;
        best = t;
    }
};

class Tree {
    struct Node { Box box; uint32_t first = 0, count = 0; };
    std::vector<Node> nodes;
    std::vector<Triangle> faces;

    void split(uint32_t index, uint32_t first, uint32_t count) {
        Box centres;
        for (uint32_t i = first; i < first+count; ++i) {
            const auto& f = faces[i];
            auto& box = nodes[index].box;
            box.add(f.a); box.add(f.a+f.ab); box.add(f.a+f.ac);
            centres.add(f.centre());
        }
        if (count <= 6) {
            nodes[index].first = first;
            nodes[index].count = count;
            return;
        }
        auto span = centres.hi - centres.lo;
        int k = span.x > span.y ? 0 : 1;
        if (span.z > axis(span, k)) k = 2;
        auto begin = faces.begin() + first;
        std::nth_element(begin, begin + count/2, begin + count, [k](const auto& a, const auto& b) {
            return axis(a.centre(), k) < axis(b.centre(), k);
        });
        uint32_t child = uint32_t(nodes.size());
        nodes[index].first = child;
        nodes.resize(child+2);
        split(child, first, count/2);
        split(child+1, first+count/2, count-count/2);
    }
public:
    explicit Tree(std::vector<Triangle> triangles) : faces(std::move(triangles)) {
        nodes.reserve(faces.size()/2 + 1);
        nodes.emplace_back();
        split(0, 0, uint32_t(faces.size()));
    }

    float nearest(Vec3 p, Vec3 n, Vec3 origin, Vec3 d) const {
        Vec3 inv{reciprocal(d.x), reciprocal(d.y), reciprocal(d.z)};
        // Median splits, <2^21 triangles per mesh, at most one deferred sibling
        // per level. Visit nearer children first to prune behind the first hit.
        struct Visit { uint32_t index; float distance; };
        Visit stack[32];
        int top = 0;
        float best = radius;
        stack[top++] = {0, nodes[0].box.entry(origin,inv)};
        while (top) {
            auto visit = stack[--top];
            if (visit.distance >= best) continue;
            auto& node = nodes[visit.index];
            if (node.count) {
                for (uint32_t i = node.first; i < node.first+node.count; ++i)
                    faces[i].intersect(p,n,origin,d,best);
            } else {
                auto j = node.first;
                Visit l{j, nodes[j].box.entry(origin,inv)};
                Visit r{j+1, nodes[j+1].box.entry(origin,inv)};
                if (l.distance > r.distance) std::swap(l,r);
                if (r.distance < best) stack[top++] = r;
                if (l.distance < best) stack[top++] = l;
            }
        }
        return best;
    }
};

// Equal-area disk strata lifted to a cosine-weighted hemisphere. Diametrical
// pairs keep straight edges balanced. One pattern for the whole mesh avoids
// random per-vertex brightness differences on repeated mouldings.
inline std::vector<Vec3> hemisphere(unsigned samples) {
    std::vector<Vec3> result;
    for (unsigned j = 0; j < samples/2; ++j) {
        float r2 = (2*j+1.f)/samples;
        double angle = 2.399963229728653 * j;
        float x = float(std::sqrt(r2)*std::cos(angle)), y = float(std::sqrt(r2)*std::sin(angle));
        float z = std::sqrt(1-r2);
        result.push_back({x,y,z});
        result.push_back({-x,-y,z});
    }
    return result;
}

struct Support {
    Vec3 inward{}, surface{};
    float footprint2 = 0, inset = .018f;
    void merge(const Support& other) {
        inward += other.inward;
        surface += other.surface;
        footprint2 = std::max(footprint2, other.footprint2);
        inset = std::min(inset, other.inset);
    }
};

inline uint8_t probe(const Tree& tree, const Point& vertex, Support s, const std::vector<Vec3>& rays) {
    Vec3 p = vertex.p, n = unit(vertex.n);
    Vec3 x = unit(cross(std::abs(n.y) < .95f ? Vec3{0,1,0} : Vec3{1,0,0}, n));
    Vec3 y = cross(n,x);
    // Nudge towards the face interior at an edge. With a normal offset alone,
    // rays at a perfect right angle start *on* the adjoining wall and miss it.
    // Bias and coplanar rejection use the actual receiving surface. The
    // shading normal can be tilted even across a completely flat triangle.
    Vec3 plane = length(s.surface) > 1e-8f ? unit(s.surface) : n;
    Vec3 tangent = s.inward - plane*dot(s.inward,plane);
    Vec3 o = p + plane*.006f;
    if (length(tangent) > .0001f) o += unit(tangent)*s.inset;
    float covered = 0;
    for (auto r : rays) {
        float t = tree.nearest(p,plane,o,x*r.x + y*r.y + n*r.z)/radius;
        covered += (1-t)*(1-t)*(1+2*t);
    }
    // A vertex cannot encode a sub-metre contact across a huge triangle.
    // Fade on area and span, including long slivers and their shared corners.
    float weight = 1.f / (1.f + s.footprint2/(radius*radius));
    return uint8_t(std::lround(255.f*std::clamp(1.f-weight*covered/rays.size(), 0.f, 1.f)));
}

inline void bake(Record& record, const std::vector<Vec3>& rays) {
    const auto& m = record.mesh;
    record.bytes.assign(m.v.size(), 255);
    std::vector<Support> support(m.v.size());
    std::vector<Triangle> triangles;
    triangles.reserve(m.i.size()/3);
    for (size_t i = 0; i < m.i.size(); i += 3) {
        const auto* idx = m.i.data()+i;
        if (!opaque(m.v[idx[0]].mat) || !opaque(m.v[idx[1]].mat) || !opaque(m.v[idx[2]].mat)) continue;
        Vec3 a = m.v[idx[0]].p, b = m.v[idx[1]].p, c = m.v[idx[2]].p;
        Vec3 face = cross(b-a,c-a);
        float twiceArea = length(face);
        if (twiceArea < 1e-8f) continue;
        Vec3 normal = face/twiceArea;
        triangles.push_back({a,b-a,c-a,normal});
        Vec3 e[] = {b-a,c-b,a-c};
        float span2 = std::max({dot(e[0],e[0]),dot(e[1],e[1]),dot(e[2],e[2])});
        float footprint2 = std::max(.5f*twiceArea, .0625f*span2);
        float inset = .2f*twiceArea/std::sqrt(span2);
        for (auto& edge : e) edge = unit(edge);
        // Boundary vectors from the two incident edges cancel across internal
        // diagonals. This also works at a UV seam after merging supports.
        for (int j = 0; j < 3; ++j) {
            Vec3 surface = dot(face,m.v[idx[j]].n) < 0 ? -face : face;
            support[idx[j]].merge({cross(normal, e[j]+e[(j+2)%3]), surface, footprint2, inset});
        }
    }
    if (triangles.empty()) return;
    Tree tree(std::move(triangles));
    std::vector<uint32_t> order;
    for (uint32_t i = 0; i < support.size(); ++i)
        if (support[i].footprint2 > 0) order.push_back(i);
    auto point = [&](uint32_t i) {
        auto& v = m.v[i];
        return std::tie(v.p.x,v.p.y,v.p.z,v.n.x,v.n.y,v.n.z);
    };
    std::stable_sort(order.begin(), order.end(), [&](auto a, auto b){ return point(a) < point(b); });
    for (size_t first = 0; first < order.size();) {
        size_t last = first+1;
        Support s = support[order[first]];
        while (last < order.size() && point(order[first]) == point(order[last]))
            s.merge(support[order[last++]]);
        auto value = probe(tree, m.v[order[first]], s, rays);
        ++record.probes;
        for (; first < last; ++first) record.bytes[order[first]] = value;
    }
}
} // namespace pearl::recess
