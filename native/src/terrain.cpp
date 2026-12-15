#include "terrain.hpp"
#include <algorithm>
#include <array>
#include <cmath>
namespace msl {
namespace {
struct V {float x,y,z;};
struct C {float r,g,b;};
double smooth(double a,double b,double x) noexcept {
    double t=std::clamp((x-a)/(b-a),0.0,1.0); return t*t*(3-2*t);
}
double river(double z) noexcept {return -27+std::sin(z*0.055)*8;}
double lake(double x,double z) noexcept {return std::hypot((x-62)/16,(z+42)/12);}
bool hole(double x,double z) noexcept {
    return (std::abs(z)<4 && ((x>19&&x<27)||(x>53&&x<61))) ||
        (x>=24&&x<48&&z>=24&&z<48);
}
C rgb(unsigned n) noexcept {return {float((n>>16)&255)/255,float((n>>8)&255)/255,float(n&255)/255};}
C color(double x,double z,double y) noexcept {
    unsigned hex=0x778e58;
    if(lake(x,z)<1.2) hex=y>-.1?0xa49a73:0x667b73;
    else if(std::abs(x-river(z))<10) hex=y>-.35?0xa49a73:0x667b73;
    else if(x>23&&x<57&&std::abs(z)<15) hex=0x7f8075;
    else if(y>3.5) hex=0x879078;
    auto c=rgb(hex);
    const float t=float(std::sin(x*.18+z*.27)*.035);
    auto shade=[t](float v){return t>=0?v+(1-v)*t:v*(1+t);};
    return {shade(c.r),shade(c.g),shade(c.b)};
}
V sub(V a,V b) noexcept {return {a.x-b.x,a.y-b.y,a.z-b.z};}
V normal(V a,V b,V c) noexcept {
    auto u=sub(c,a),v=sub(b,a);
    V n{u.y*v.z-u.z*v.y,u.z*v.x-u.x*v.z,u.x*v.y-u.y*v.x};
    float len=std::sqrt(n.x*n.x+n.y*n.y+n.z*n.z);
    return len>0?V{n.x/len,n.y/len,n.z/len}:V{0,1,0};
}
}
double height(double x,double z) noexcept {
    double hills=(std::sin(x*.08)*std::cos(z*.07)*2.7+std::sin(z*.14+x*.025)*1.3+2)
        *smooth(12,40,std::hypot(x,z));
    double hill=8*std::max(0.,1-std::abs(x-40)/20)*std::max(0.,1-std::abs(z)/16);
    if(x>=16&&x<=64&&std::abs(z)<7) hills=0;
    auto bank=std::abs(x-river(z));
    if(bank<11) return std::lerp(-2.5,hills,smooth(4.8,11,bank));
    auto l=lake(x,z);
    if(l<1.3) return std::lerp(-3.,hills+hill,smooth(.62,1.3,l));
    return hills+hill;
}
namespace {
uint32_t hash_grid(int x,int z,uint32_t seed) noexcept {uint32_t h=seed^uint32_t(x)*0x9e3779b9u^uint32_t(z)*0x85ebca6bu;h^=h>>16;h*=0x7feb352du;h^=h>>15;h*=0x846ca68bu;return h^(h>>16);}
double noise(double x,double z,uint32_t seed) noexcept {int a=int(std::floor(x)),b=int(std::floor(z));double u=x-a,v=z-b;u=u*u*(3-2*u);v=v*v*(3-2*v);auto sample=[&](int i,int j){return double(hash_grid(i,j,seed))/2147483648.-1;};return std::lerp(std::lerp(sample(a,b),sample(a+1,b),u),std::lerp(sample(a,b+1),sample(a+1,b+1),u),v);}
}
double seeded_height(double x,double z,uint32_t seed) noexcept {
    double base=height(x,z);
    // Preserve legacy mine access, water beds and spawn; blend smoothly outside.
    double mine=std::max(smooth(24,34,std::abs(x-36)),smooth(12,22,std::abs(z-36)));
    double tunnel=std::max(smooth(24,34,std::abs(x-40)),smooth(9,19,std::abs(z)));
    double mask=mine*tunnel*smooth(12,30,std::hypot(x,z))*smooth(8,16,std::abs(x-river(z)))*smooth(1.1,1.8,lake(x,z));
    return base+mask*(9*noise(x/70,z/70,seed)+3*noise(x/24,z/24,seed^0xa5a5a5a5u)+noise(x/8,z/8,seed^0x31415926u));
}
uint32_t sector_local(msl_sector key,const std::array<float,169>& edits,msl_vertex* out,bool procedural,uint32_t seed) noexcept {
    std::array<V,169> grid{}; std::array<C,169> colors{};
    for(int i=0;i<13;++i) for(int j=0;j<13;++j) {
        int x=key.x+i*2,z=key.z+j*2,k=i*13+j;
        float y=float((procedural?seeded_height(x,z,seed):height(x,z))+edits[k]);
        grid[k]={float(x),y,float(z)}; colors[k]=color(x,z,y);
    }
    uint32_t n=0;
    for(int i=0;i<12;++i) for(int j=0;j<12;++j) {
        if(hole(key.x+i*2+1,key.z+j*2+1)) continue;
        int a=i*13+j,b=a+13,c=a+1,d=b+1;
        for(auto t: {std::array{a,b,c},std::array{b,d,c}}) {
            V norm=normal(grid[t[0]],grid[t[1]],grid[t[2]]);
            for(auto k:t) {
                auto v=grid[k]; auto col=colors[k];
                out[n++]={v.x,v.y,v.z,norm.x,norm.y,norm.z,col.r,col.g,col.b,1};
            }
        }
    }
    return n;
}
uint32_t sector(msl_sector key,const Heights& edits,msl_vertex* out,bool procedural,uint32_t seed) noexcept {
    std::array<float,169> local{};
    for(int i=0;i<13;++i)for(int j=0;j<13;++j)local[i*13+j]=edits[(key.x+i*2-world_min)/2*side+(key.z+j*2-world_min)/2];
    return sector_local(key,local,out,procedural,seed);
}
}
