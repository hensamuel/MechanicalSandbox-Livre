#include "workshop_detail.hpp"
#include <unordered_set>
#include <unordered_map>
#include <algorithm>
#include <cmath>
namespace msl::app {
using namespace detail;
namespace {
Vec3 vadd(Vec3 a,Vec3 b){return {a.x+b.x,a.y+b.y,a.z+b.z};}
Vec3 sub(Vec3 a,Vec3 b){return {a.x-b.x,a.y-b.y,a.z-b.z};}
Vec3 mul(Vec3 a,double s){return {a.x*s,a.y*s,a.z*s};}
double get(Vec3 a,int i){return i==0?a.x:i==1?a.y:a.z;}
void set(Vec3& a,int i,double v){if(i==0)a.x=v;else if(i==1)a.y=v;else a.z=v;}
using Matrix=std::array<Vec3,3>;
Vec3 vapply(const Matrix& a,Vec3 v){return vadd(vadd(mul(a[0],v.x),mul(a[1],v.y)),mul(a[2],v.z));}
Matrix multiply(const Matrix& a,const Matrix& b){return {vapply(a,b[0]),vapply(a,b[1]),vapply(a,b[2])};}
Matrix basis(Vec3 r){double x=std::cos(r.x),X=std::sin(r.x),y=std::cos(r.y),Y=std::sin(r.y),z=std::cos(r.z),Z=std::sin(r.z);Matrix rx{{{1,0,0},{0,x,X},{0,-X,x}}},ry{{{y,0,-Y},{0,1,0},{Y,0,y}}},rz{{{z,Z,0},{-Z,z,0},{0,0,1}}};return multiply(ry,multiply(rx,rz));}
Vec3 euler(const Matrix& a){double x=std::asin(std::clamp(-a[2].y,-1.,1.));if(std::abs(std::cos(x))>.000001)return {x,std::atan2(a[2].x,a[2].z),std::atan2(a[0].y,a[1].y)};return {x,std::atan2(-a[0].z,a[0].x),0};}
}
std::string Workshop::transform_group(const std::vector<int>& ids,Vec3 offset,Vec3 rotation,double scale,int align_axis){
 if(ids.empty()||!vec_ok(offset)||!vec_ok(rotation)||!bounded(scale,.01,100)||align_axis < -1||align_axis>2)return "Transformação inválida.";
 State next=state_;std::unordered_set<int> keep(ids.begin(),ids.end());Vec3 center{};size_t count=0;
 for(auto& p:next.parts)if(keep.contains(p.id)){if(p.edit_locked)return "Seleção contém peça bloqueada.";center=vadd(center,p.position);++count;}
 if(count!=keep.size())return "Seleção inválida.";center=mul(center,1./count);auto rot=basis(rotation);
 for(auto& p:next.parts)if(keep.contains(p.id)){auto point=p.position;if(align_axis>=0)set(point,align_axis,get(center,align_axis));p.position=vadd(vadd(center,vapply(rot,mul(sub(point,center),scale))),offset);p.rotation=euler(multiply(rot,basis(p.rotation)));p.scale*=scale;}
 if(scale!=1)for(auto& l:next.links)if(keep.contains(l.a)&&keep.contains(l.b)){l.length*=scale;l.runtime_length=0;l.joint.pivot=mul(l.joint.pivot,scale);if(l.kind=="slider"){l.joint.lower*=scale;l.joint.upper*=scale;}}
 return replace(std::move(next));
}
bool Workshop::translate(const std::vector<int>& ids,Vec3 offset){return transform_group(ids,offset,{},1).empty();}
bool Workshop::rotate_group(const std::vector<int>& ids,int axis,double rad){if(axis<0||axis>2||!std::isfinite(rad))return false;Vec3 rotation{};set(rotation,axis,rad);return transform_group(ids,{},rotation,1).empty();}
std::string Workshop::lock_group(const std::vector<int>& ids,bool locked){if(ids.empty())return "Seleção vazia.";State next=state_;std::unordered_set<int> keep(ids.begin(),ids.end());size_t count=0;for(auto& p:next.parts)if(keep.contains(p.id)){p.edit_locked=locked;++count;}if(count!=keep.size())return "Seleção inválida.";return replace(std::move(next));}
std::string Workshop::pattern(const std::vector<int>& ids,Vec3 spacing,int copies,int mirror_axis,std::vector<int>& inserted){
 if(ids.empty()||copies<1||copies>8||mirror_axis< -1||mirror_axis>2||!vec_ok(spacing))return "Padrão inválido.";
 auto original=assembly(ids);if(original.parts.empty()||original.parts.size()!=std::unordered_set<int>(ids.begin(),ids.end()).size())return "Seleção inválida.";
 if(state_.parts.size()+original.parts.size()*copies>max_parts||state_.links.size()+original.links.size()*copies>max_links)return "Padrão excede limites.";
 State next=state_;int id=next_id_;Vec3 center{};std::vector<int> added;for(auto& p:original.parts)center=vadd(center,p.position);center=mul(center,1./original.parts.size());
 for(int i=1;i<=copies;++i){std::unordered_map<int,int> map;for(auto p:original.parts){if(id>=2147483646)return "Limite de IDs.";map[p.id]=id;p.id=id++;p.edit_locked=false;
     if(mirror_axis>=0){set(p.position,mirror_axis,2*get(center,mirror_axis)-get(p.position,mirror_axis));auto m=basis(p.rotation);for(int col=0;col<3;++col){if(col==mirror_axis)m[col]=mul(m[col],-1);set(m[col],mirror_axis,-get(m[col],mirror_axis));}p.rotation=euler(m);}
     p.position=vadd(p.position,mul(spacing,i));added.push_back(p.id);next.parts.push_back(std::move(p));}
   for(auto l:original.links){l.a=map.at(l.a);l.b=map.at(l.b);l.runtime_length=0;if(mirror_axis>=0){set(l.joint.pivot,mirror_axis,-get(l.joint.pivot,mirror_axis));if(l.joint.axis!=mirror_axis&&(l.kind=="hinge"||l.kind=="servo_joint")){double lo=l.joint.lower;l.joint.lower=-l.joint.upper;l.joint.upper=-lo;}}next.links.push_back(std::move(l));}
 }
 auto err=replace(std::move(next));if(err.empty())inserted=std::move(added);return err;
}
}
