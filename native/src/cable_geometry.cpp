#include "msl/cable_geometry.hpp"
#include <algorithm>
#include <cmath>
#include <limits>
namespace msl::app {
namespace {
constexpr double tau=6.283185307179586;
Vec3 add(Vec3 a,Vec3 b){return {a.x+b.x,a.y+b.y,a.z+b.z};}
Vec3 sub(Vec3 a,Vec3 b){return {a.x-b.x,a.y-b.y,a.z-b.z};}
Vec3 mul(Vec3 a,double s){return {a.x*s,a.y*s,a.z*s};}
double dot(Vec3 a,Vec3 b){return a.x*b.x+a.y*b.y+a.z*b.z;}
Vec3 cross(Vec3 a,Vec3 b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
double norm(Vec3 a){return std::sqrt(dot(a,a));}
Vec3 unit(Vec3 a){double n=norm(a);return n>1e-9?mul(a,1/n):Vec3{};}
bool finite(Vec3 a){return std::isfinite(a.x)&&std::isfinite(a.y)&&std::isfinite(a.z);}
PulleyContact contact(Vec3 previous,Vec3 next,const PulleyGuide& g){
    PulleyContact fallback{g.center,g.center,0,1,false};auto axis=unit(g.axis);
    if(!finite(previous)||!finite(next)||!finite(g.center)||!finite(axis)||norm(axis)<.9||!std::isfinite(g.radius)||g.radius<.01)return fallback;
    auto p=sub(previous,g.center),q=sub(next,g.center);
    if(std::abs(dot(p,axis))>std::max(.3,g.radius)||std::abs(dot(q,axis))>std::max(.3,g.radius))return fallback;
    p=sub(p,mul(axis,dot(p,axis)));q=sub(q,mul(axis,dot(q,axis)));double a=norm(p),b=norm(q),r=g.radius;if(a<=r+.001||b<=r+.001)return fallback;
    auto make=[&](Vec3 z,double n,int sign){auto u=unit(z),v=cross(axis,u);double k=r/n;return add(g.center,mul(add(mul(u,k),mul(v,sign*std::sqrt(std::max(0.,1-k*k)))),r));};
    double best=std::numeric_limits<double>::infinity();PulleyContact result=fallback;
    for(int i:{-1,1})for(int j:{-1,1}){
        auto a=make(p,norm(p),i),b=make(q,norm(q),j);auto va=unit(sub(a,g.center)),vb=unit(sub(b,g.center));
        auto tangent_a=cross(axis,va),tangent_b=cross(axis,vb);
        int direction=dot(sub(a,previous),tangent_a)>=0?1:-1;
        if(dot(sub(next,b),tangent_b)*direction<=0)continue;
        double angle=std::atan2(dot(axis,cross(va,vb)),dot(va,vb))*direction;angle=std::fmod(angle+tau,tau);
        double length=norm(sub(a,previous))+r*angle+norm(sub(next,b));
        if(length<best){best=length;result={a,b,angle,direction,true};}
    }
    return result;
}
}
CableRoute routed_cable(Vec3 start,Vec3 end,const std::vector<PulleyGuide>& guides){
    CableRoute out;if(guides.size()>12||!finite(start)||!finite(end)){out.tangent=false;return out;}
    for(auto& g:guides)out.contacts.push_back({g.center,g.center,0,1,false});
    // Bounded relaxation between successive tangent points; no unbounded iteration.
    for(int k=0;k<5;++k)for(size_t i=0;i<guides.size();++i){
        auto prev=i?out.contacts[i-1].exit:start,next=i+1<guides.size()?out.contacts[i+1].entry:end;out.contacts[i]=contact(prev,next,guides[i]);
    }
    auto prev=start;for(size_t i=0;i<guides.size();++i){auto& c=out.contacts[i];out.length+=norm(sub(c.entry,prev))+c.wrap*guides[i].radius;prev=c.exit;out.tangent=out.tangent&&c.tangent;}out.length+=norm(sub(end,prev));return out;
}
std::vector<Vec3> route_polyline(Vec3 start,Vec3 end,const std::vector<PulleyGuide>& guides,const CableRoute& route){
    std::vector<Vec3> out{start};if(guides.size()!=route.contacts.size()){out.push_back(end);return out;}
    for(size_t i=0;i<guides.size();++i){auto& g=guides[i];auto& c=route.contacts[i];out.push_back(c.entry);
        if(c.tangent&&c.wrap>.001){auto u=unit(sub(c.entry,g.center)),v=cross(unit(g.axis),u);int n=std::clamp(int(std::ceil(c.wrap/.20)),1,32);
            for(int j=1;j<=n;++j){double a=c.direction*c.wrap*j/n;out.push_back(add(g.center,mul(add(mul(u,std::cos(a)),mul(v,std::sin(a))),g.radius)));}}
        else if(norm(sub(c.exit,c.entry))>1e-8)out.push_back(c.exit);
    }out.push_back(end);return out;
}
std::vector<double> span_tensions(double tension,const std::vector<PulleyGuide>& guides,const CableRoute& route,bool reeling){
    std::vector<double> result(guides.size()+1,std::max(0.,tension));if(route.contacts.size()!=guides.size())return result;
    auto attenuation=[&](size_t i){return std::exp(-std::clamp(guides[i].friction,0.,1.)*route.contacts[i].wrap);};
    if(reeling)for(size_t i=0;i<guides.size();++i)result[i+1]=result[i]*attenuation(i);
    else for(size_t i=guides.size();i>0;--i)result[i-1]=result[i]*attenuation(i-1);
    return result;
}
}
