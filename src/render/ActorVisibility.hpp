#pragma once
#include "core/Types.hpp"
#include "raymath.h"
#include "rlgl.h"

namespace dw {
// Necessary plane tests for a box and its extrusion away from the sun.
// False positives are intentional: no terrain-height assumption, occlusion
// heuristic or restriction to actors in the current room is involved.
class ActorVisibility {
  public:
    ActorVisibility(const Camera3D &camera,int width,int height,float marginPixels=64) {
        const double near=rlGetCullDistanceNear(),far=rlGetCullDistanceFar();
        const double aspect=double(std::max(1,width))/std::max(1,height);
        const double top=camera.projection==CAMERA_PERSPECTIVE?near*std::tan(camera.fovy*.5*DEG2RAD):camera.fovy*.5;
        const auto projection=camera.projection==CAMERA_PERSPECTIVE
            ?MatrixFrustum(-top*aspect,top*aspect,-top,top,near,far)
            :MatrixOrtho(-top*aspect,top*aspect,-top,top,near,far);
        const auto m=MatrixMultiply(GetCameraMatrix(camera),projection);
        const Vector4 rows[]{{m.m0,m.m4,m.m8,m.m12},{m.m1,m.m5,m.m9,m.m13},
                             {m.m2,m.m6,m.m10,m.m14},{m.m3,m.m7,m.m11,m.m15}};
        for(int axis=0;axis<3;++axis)for(int side=0;side<2;++side) {
            const float expansion=axis==2?1:1+2*marginPixels/std::max(1,axis?height:width);
            const auto r=rows[axis],w=rows[3];const float sign=side?1.f:-1.f;
            planes_[size_t(axis*2+side)]={w.x*expansion+r.x*sign,w.y*expansion+r.y*sign,
                                        w.z*expansion+r.z*sign,w.w*expansion+r.w*sign};
        }
    }
    bool camera(Box box) const{return intersects(box,{});}
    bool shadow(Box box,Vector3 sun) const {
        // 4x4 PCF has <.45 world-unit radial support at the largest shadow
        // map span (256/2048 texels). One unit also covers numeric tolerance.
        box.min=sub(box.min,{1,1,1});box.max=add(box.max,{1,1,1});
        return intersects(box,mul(sun,-1));
    }
  private:
    std::array<Vector4,6> planes_{};
    bool intersects(Box box,Vector3 ray) const {
        double low=0,high=std::numeric_limits<double>::infinity();
        for(const auto &p:planes_) {
            const double support=p.w+p.x*(p.x>=0?box.max.x:box.min.x)
                +p.y*(p.y>=0?box.max.y:box.min.y)+p.z*(p.z>=0?box.max.z:box.min.z);
            const double slope=p.x*ray.x+p.y*ray.y+p.z*ray.z;
            if(!std::isfinite(support)||!std::isfinite(slope))return true;
            if(slope==0){if(support<-.001)return false;}
            else if(slope>0)low=std::max(low,(-.001-support)/slope);
            else high=std::min(high,(-.001-support)/slope);
        }
        return low<=high;
    }
};
}
