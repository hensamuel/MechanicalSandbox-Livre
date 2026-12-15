#pragma once
#include "msl/workshop.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>
namespace msl::app {
// Short hemispherical ray bake for static components. Ambient visibility is
// independent of the sun direction and remains compatible with day/night.
struct BakeBox {Vec3 center,size;};
inline bool ray_box(Vec3 p,Vec3 dir,const BakeBox& box,double radius){
 double lo=.025,hi=radius;double origin[]={p.x,p.y,p.z},v[]={dir.x,dir.y,dir.z},center[]={box.center.x,box.center.y,box.center.z},size[]={box.size.x,box.size.y,box.size.z};
 for(int i=0;i<3;++i){double a=center[i]-size[i]*.5,b=center[i]+size[i]*.5;if(std::abs(v[i])<1e-8){if(origin[i]<a||origin[i]>b)return false;continue;}a=(a-origin[i])/v[i];b=(b-origin[i])/v[i];if(a>b)std::swap(a,b);lo=std::max(lo,a);hi=std::min(hi,b);if(hi<lo)return false;}return true;
}
inline std::vector<float> bake_ambient(const std::vector<BakeBox>& boxes){
 constexpr std::array<Vec3,9> rays{{{0,1,0},{.707,.707,0},{-.707,.707,0},{0,.707,.707},{0,.707,-.707},{.577,.577,.577},{-.577,.577,.577},{.577,.577,-.577},{-.577,.577,-.577}}};
 std::vector<float> out(boxes.size(),1);for(size_t i=0;i<boxes.size();++i){auto& b=boxes[i];Vec3 p{b.center.x,b.center.y+b.size.y*.5+.04,b.center.z};int blocked=0;for(auto dir:rays){for(size_t j=0;j<boxes.size();++j){if(i==j)continue;auto& o=boxes[j];if(std::abs(o.center.x-p.x)>6+o.size.x*.5||std::abs(o.center.z-p.z)>6+o.size.z*.5)continue;if(ray_box(p,dir,o,6)){++blocked;break;}}}out[i]=float(1-.48*blocked/rays.size());}return out;
}
}
