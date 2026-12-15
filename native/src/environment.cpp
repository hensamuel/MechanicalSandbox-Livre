#include "msl/environment.hpp"
#include <algorithm>
#include <cmath>

namespace msl::app {
namespace {
bool protected_vertex(int x,int z){return (x>=16&&x<=64&&std::abs(z)<9)||(x>=24&&x<=48&&z>=24&&z<=48);}
bool inside(VoxelKey p){return p[0]>=0&&p[0]<12&&p[1]>=0&&p[1]<7&&p[2]>=0&&p[2]<12;}
double vertex_height(const TerrainState& s,int x,int z){auto it=s.edits.find({x,z});return msl_height_at(x,z)+(it==s.edits.end()?0:it->second);}
double river_x(double z){return -27+std::sin(z*.055)*8;}
double lake_ratio(double x,double z){return std::hypot((x-62)/16,(z+42)/12);}
using F3=std::array<float,3>;
F3 add(F3 a,F3 b){return {a[0]+b[0],a[1]+b[1],a[2]+b[2]};}
F3 scale(F3 a,float s){return {a[0]*s,a[1]*s,a[2]*s};}
F3 cross(F3 a,F3 b){return {a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0]};}
void emit(std::vector<msl_vertex>& out,F3 p,F3 n,F3 col,float alpha=1){out.push_back({p[0],p[1],p[2],n[0],n[1],n[2],col[0],col[1],col[2],alpha});}
void quad(std::vector<msl_vertex>& out,F3 a,F3 b,F3 c,F3 d,F3 n,F3 col,float alpha=1){
    // Godot clockwise front winding. a,b,c,d form a quad in the intended order.
    for(auto p:{a,b,c,a,c,d})emit(out,p,n,col,alpha);
}
}
std::string validate_terrain(const TerrainState& s){
    if(s.mode<0||s.mode>4||s.edits.size()>9409||s.removed.size()>1008)return "Terreno inválido.";
    for(auto [k,v]:s.edits)if(k[0]<-96||k[0]>96||k[1]<-96||k[1]>96||k[0]%2||k[1]%2||protected_vertex(k[0],k[1])||!std::isfinite(v)||v< -12||v>6)return "Edição de terreno inválida.";
    for(auto k:s.removed)if(k[1]<=0||!initial_solid(k))return "Escavação inválida.";
    return {};
}
double surface_height(const TerrainState& s,double x,double z){
    if(s.mode!=4)return 0;
    int x0=int(std::floor(x/2))*2,z0=int(std::floor(z/2))*2;
    double u=(x-x0)/2,v=(z-z0)/2,a=vertex_height(s,x0,z0),b=vertex_height(s,x0+2,z0),c=vertex_height(s,x0,z0+2),d=vertex_height(s,x0+2,z0+2);
    return u+v<=1?a+(b-a)*u+(c-a)*v:d+(c-d)*(1-u)+(b-d)*(1-v);
}
std::vector<SectorKey> all_sectors(){std::vector<SectorKey> keys;for(int x=-96;x<96;x+=24)for(int z=-96;z<96;z+=24)keys.push_back({x,z});return keys;}
std::vector<SectorKey> sculpt(TerrainState& s,double x,double z,double r,double amount){
    if(s.mode!=4||!std::isfinite(x)||!std::isfinite(z)||!std::isfinite(r)||!std::isfinite(amount)||r<=0||r>32||std::abs(x)>128||std::abs(z)>128)return {};
    std::set<SectorKey> changed;
    for(int a=std::max(-96,int(std::ceil((x-r)/2))*2);a<=std::min(96,int(std::floor((x+r)/2))*2);a+=2)
        for(int b=std::max(-96,int(std::ceil((z-r)/2))*2);b<=std::min(96,int(std::floor((z+r)/2))*2);b+=2){
            double dist=std::hypot(a-x,b-z);if(dist>=r||protected_vertex(a,b))continue;
            auto key=SectorKey{a,b};auto it=s.edits.find(key);double old=it==s.edits.end()?0:it->second;
            double next=std::clamp(old+amount*(1-dist/r),-12.,6.);
            if(std::abs(next-old)<1e-10)continue;
            if(std::abs(next)<1e-10)s.edits.erase(key);else s.edits[key]=next;
            int sx=int(std::floor(a/24.))*24,sz=int(std::floor(b/24.))*24;
            for(int i:{sx-24,sx})for(int j:{sz-24,sz})if(i>=-96&&i<96&&j>=-96&&j<96&&a>=i&&a<=i+24&&b>=j&&b<=j+24)changed.insert({i,j});
        }
    return {changed.begin(),changed.end()};
}
bool initial_solid(VoxelKey p){
    if(!inside(p))return false;auto [x,y,z]=p;
    if(y==0)return true;
    if((y==4||y==5)&&(((z==5||z==6)&&x<=9)||((x==7||x==8)&&z>=5)))return false;
    return y<=5+(x>=5&&x<=9&&z>=3&&z<=9?1:0);
}
bool occupied(const TerrainState& s,VoxelKey p){return initial_solid(p)&&!s.removed.contains(p);}
bool carve(TerrainState& s,VoxelKey p){return s.mode==4&&p[1]>0&&occupied(s,p)&&s.removed.insert(p).second;}
std::vector<VoxelKey> mine_chunks(){std::vector<VoxelKey> keys;for(int x=0;x<12;x+=4)for(int y=0;y<7;y+=4)for(int z=0;z<12;z+=4)keys.push_back({x,y,z});return keys;}
std::vector<msl_vertex> mine_mesh(const TerrainState& s,VoxelKey chunk){
    std::vector<msl_vertex> out;
    if(chunk[0]<0||chunk[0]>=12||chunk[1]<0||chunk[1]>=7||chunk[2]<0||chunk[2]>=12||chunk[0]%4||chunk[1]%4||chunk[2]%4)return out;
    constexpr std::array<VoxelKey,6> dirs={VoxelKey{1,0,0},{-1,0,0},{0,1,0},{0,-1,0},{0,0,1},{0,0,-1}};
    for(int x=chunk[0];x<std::min(chunk[0]+4,12);++x)for(int y=chunk[1];y<std::min(chunk[1]+4,7);++y)for(int z=chunk[2];z<std::min(chunk[2]+4,12);++z){
        if(!occupied(s,{x,y,z}))continue;
        for(auto dir:dirs){
            if(occupied(s,{x+dir[0],y+dir[1],z+dir[2]}))continue;
            F3 n{float(dir[0]),float(dir[1]),float(dir[2])},helper=dir[1]?F3{1,0,0}:F3{0,1,0};
            F3 u=cross(helper,n),v=cross(n,u),center=add(F3{25.f+2*x,-7.f+2*y,25.f+2*z},n);
            F3 a=add(add(center,scale(u,-1)),scale(v,-1)),b=add(add(center,scale(u,-1)),v),c=add(add(center,u),v),d=add(add(center,u),scale(v,-1));
            F3 col=y>=5?F3{.59f,.57f,.53f}:F3{.47f,.46f,.43f};
            quad(out,a,b,c,d,n,col);
        }
    }
    return out;
}
WaterSample base_water(const TerrainState& s,double x,double z){
    if(s.mode!=4||std::abs(x)>96||std::abs(z)>96)return {};
    if(lake_ratio(x,z)<1&&surface_height(s,x,z)<-.1)return {true,-.1,0,0};
    if(std::abs(x-river_x(z))<=5.8&&surface_height(s,x,z)<-.35){double vx=std::cos(z*.055)*.44;double len=std::hypot(vx,1.);return {true,-.35,vx*2.2/len,2.2/len};}
    return {};
}
std::vector<msl_vertex> base_water_mesh(){
    std::vector<msl_vertex> out;F3 n{0,1,0},c{.18f,.48f,.66f};
    for(int z=-96;z<96;z+=2){
        float a=float(river_x(z)),b=float(river_x(z+2));
        quad(out,{a-5.8f,-.35f,float(z)},{a+5.8f,-.35f,float(z)},{b+5.8f,-.35f,float(z+2)},{b-5.8f,-.35f,float(z+2)},n,c,.73f);
    }
    for(int i=0;i<64;++i){
        double a=6.283185307179586*i/64,b=6.283185307179586*(i+1)/64;
        emit(out,{62,-.1f,-42},n,c,.73f);emit(out,{float(62+16*std::cos(a)),-.1f,float(-42+12*std::sin(a))},n,c,.73f);emit(out,{float(62+16*std::cos(b)),-.1f,float(-42+12*std::sin(b))},n,c,.73f);
    }return out;
}
}
