#pragma once
#include "world/CanyonAppearance.hpp"
#include <algorithm>
#include <map>

namespace dw {
// A bank can require two bisections while its dry neighbour needs none.
// Record the shared points in world coordinates after float conversion.
// Never round nearby corners together or move an existing shelf.
class CanyonSurfaceCuts {
    using Point=std::array<float,3>;
    using Edge=std::pair<Point,Point>;
    std::map<Edge,Vector3> cuts;
    const size_t stride;
    std::vector<unsigned char> affected;

    static Point point(Vector3 p) { return {p.x,p.z,p.y}; }
    static Edge edge(Vector3 a,Vector3 b) {
        auto p=point(a),q=point(b);
        return p<q ? Edge{p,q} : Edge{q,p};
    }

    void split(CanyonAppearance &mesh,CanyonSurfaceTriangle face) const {
        for(int i=0;i<3;++i) {
            const int next=(i+1)%3;
            const auto cut=cuts.find(edge(face.vertices[i],face.vertices[next]));
            if(cut==cuts.end())continue;
            // Keep the winding, tint and both untouched edges. Check each
            // half again for a quarter point or a cut on a different side.
            auto other=face;
            face.vertices[next]=cut->second;
            other.vertices[i]=cut->second;
            split(mesh,face);
            split(mesh,other);
            return;
        }
        mesh.triangles.push_back(face);
    }

public:
    explicit CanyonSurfaceCuts(const CanyonTerrain &grid)
        : stride(grid.width-1),affected(stride*(grid.depth-1)) {}

    void insert(size_t cell,Vector3 a,Vector3 b,Vector3 middle) {
        const auto key=edge(a,b);
        if(point(middle)==key.first || point(middle)==key.second)return;
        cuts.emplace(key,middle);
        // The opposite facet is in this source cell or shares a grid edge.
        affected[cell]=1;
        if(cell%stride)affected[cell-1]=1;
        if(cell%stride+1<stride)affected[cell+1]=1;
        if(cell>=stride)affected[cell-stride]=1;
        if(cell+stride<affected.size())affected[cell+stride]=1;
    }

    bool keep(size_t cell,Vector3 a,Vector3 b,Vector3 c) {
        // Far from the origin, shelf intersections can round to a vertical
        // face. Its footprint is zero but the face still closes the cliff.
        const auto u=sub(b,a),v=sub(c,a);
        if(double(u.x)*v.z!=double(u.z)*v.x || double(u.x)*v.y!=double(u.y)*v.x ||
           double(u.z)*v.y!=double(u.y)*v.z)return true;
        // A genuinely collinear face has no surface. Keep its middle
        // vertex on the long edge of the opposite face instead.
        std::array<Vector3,3> line{a,b,c};
        std::sort(line.begin(),line.end(),[](Vector3 p,Vector3 q){return point(p)<point(q);});
        insert(cell,line.front(),line.back(),line[1]);
        return false;
    }

    void apply(CanyonAppearance &mesh,std::vector<CanyonSurfaceTriangle> &scratch) const {
        if(cuts.empty())return;
        scratch.clear();
        scratch.swap(mesh.triangles);
        mesh.triangles.reserve(scratch.size()+cuts.size());
        for(size_t cell=0;cell<affected.size();++cell) {
            const auto first=mesh.cellOffsets[cell],last=mesh.cellOffsets[cell+1];
            mesh.cellOffsets[cell]=mesh.triangles.size();
            if(affected[cell]) {
                for(auto i=first;i<last;++i)split(mesh,scratch[i]);
            } else mesh.triangles.insert(mesh.triangles.end(),scratch.begin()+first,scratch.begin()+last);
        }
        mesh.cellOffsets.back()=mesh.triangles.size();
    }
};
}
