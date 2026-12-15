#include "msl/environment.hpp"
#include <algorithm>
#include <cmath>
#include <random>

namespace msl::app {
namespace {
bool protected_vertex(int x,int z){return (x>=16&&x<=64&&std::abs(z)<9)||(x>=24&&x<=48&&z>=24&&z<=48);}
bool inside(VoxelKey p){return p[0]>=0&&p[0]<12&&p[1]>=0&&p[1]<7&&p[2]>=0&&p[2]<12;}
double vertex_height(const TerrainState& s,int x,int z){auto it=s.edits.find({x,z});return (s.generator==1?msl_seeded_height_at(x,z,uint32_t(s.seed)):msl_height_at(x,z))+(it==s.edits.end()?0:it->second);}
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
int seed_from_text(std::string_view value){
    uint32_t numeric=0;bool digits=!value.empty();for(unsigned char c:value){if(c<'0'||c>'9'){digits=false;break;}if(numeric>(2147483647u-(c-'0'))/10){digits=false;break;}numeric=numeric*10+c-'0';}
    if(digits)return int(numeric);
    uint32_t hash=2166136261u;for(unsigned char c:value){hash^=c;hash*=16777619u;}return int(hash&0x7fffffffu);
}
int random_world_seed() noexcept {try{std::random_device entropy;return int(uint32_t(entropy())&0x7fffffffu);}catch(...){return -1;}}
std::string validate_terrain(const TerrainState& s){
    if(s.generator<0||s.generator>1||s.seed<0||(s.radius!=0&&(s.generator!=1||!s.wide||(s.radius!=192&&s.radius!=384&&s.radius!=768))))return "Gerador ou semente inválidos.";
    int extent=world_radius(s);if(s.mode<0||s.mode>4||s.edits.size()>terrain_edit_budget(s)||s.removed.size()>1008||s.scenery_damage.size()>(s.radius?16384u:1024u))return "Terreno inválido.";
    for(auto [k,v]:s.edits)if(k[0]<-extent||k[0]>extent||k[1]<-extent||k[1]>extent||k[0]%2||k[1]%2||protected_vertex(k[0],k[1])||!std::isfinite(v)||v< -12||v>6)return "Edição de terreno inválida.";
    for(auto k:s.removed)if(k[1]<=0||!initial_solid(k))return "Escavação inválida.";
    if(s.climate_profile<0||s.climate_profile>1||(s.climate_profile&&s.generator!=1)||(s.regional_caves&&s.generator!=1)||s.regional_removed.size()>65536)return "Cavernas regionais inválidas.";
    for(auto k:s.regional_removed)if(!regional_mineable(s,k))return "Escavação regional inválida.";
    for(auto& [k,v]:s.scenery_damage)if(k.size()>64||!std::isfinite(v)||v<0||v>1)return "Dano de cenário inválido.";
    return validate_water(s);
}
double surface_height(const TerrainState& s,double x,double z){
    if(s.mode!=4)return 0;
    int x0=int(std::floor(x/2))*2,z0=int(std::floor(z/2))*2;
    double u=(x-x0)/2,v=(z-z0)/2,a=vertex_height(s,x0,z0),b=vertex_height(s,x0+2,z0),c=vertex_height(s,x0,z0+2),d=vertex_height(s,x0+2,z0+2);
    return u+v<=1?a+(b-a)*u+(c-a)*v:d+(c-d)*(1-u)+(b-d)*(1-v);
}
std::vector<SectorKey> all_sectors(bool wide){int e=wide?192:96;std::vector<SectorKey> keys;for(int x=-e;x<e;x+=24)for(int z=-e;z<e;z+=24)keys.push_back({x,z});return keys;}
std::vector<SectorKey> region_sectors(double x,double z,int radius,bool wide){return region_sectors(x,z,radius,wide?192:96);}
std::vector<SectorKey> region_sectors(double x,double z,int radius,int e){if(e!=96&&e!=192&&e!=384&&e!=768)return {};std::vector<SectorKey> keys;if(!std::isfinite(x)||!std::isfinite(z)||radius<0||radius>8)return keys;int a=int(std::floor(std::clamp(x,double(-e),double(e-1))/24))*24,b=int(std::floor(std::clamp(z,double(-e),double(e-1))/24))*24;for(int i=a-radius*24;i<=a+radius*24;i+=24)for(int j=b-radius*24;j<=b+radius*24;j+=24)if(i>=-e&&i<e&&j>=-e&&j<e)keys.push_back({i,j});return keys;}
StreamPlan plan_stream(bool wide,double x,double z,int quality,const std::vector<StreamAnchor>& machines){return plan_stream(wide?192:96,x,z,quality,machines);}
StreamPlan plan_stream(int extent,double x,double z,int quality,const std::vector<StreamAnchor>& machines){
    StreamPlan p;int r=quality==2?1:2,vr=quality==2?3:quality==1?4:5;
    auto add=[&](std::set<SectorKey>& target,double a,double b,int n){for(auto k:region_sectors(a,b,std::clamp(n,0,8),extent))target.insert(k);};
    add(p.physical,x,z,r);add(p.visual,x,z,vr);add(p.retain,x,z,vr+1);
    for(auto a:machines){int ar=std::clamp(int(std::ceil(std::max(0.,a.radius)/24)),1,8);add(p.physical,a.x,a.z,ar);add(p.physical,a.x+std::clamp(a.vx*1.2,-96.,96.),a.z+std::clamp(a.vz*1.2,-96.,96.),ar);}
    p.visual.insert(p.physical.begin(),p.physical.end());p.retain.insert(p.visual.begin(),p.visual.end());p.priority.assign(p.visual.begin(),p.visual.end());
    std::stable_sort(p.priority.begin(),p.priority.end(),[&](auto a,auto b){if(p.physical.contains(a)!=p.physical.contains(b))return p.physical.contains(a);return std::hypot(a[0]+12-x,a[1]+12-z)<std::hypot(b[0]+12-x,b[1]+12-z);});return p;
}
std::vector<msl_vertex> terrain_lod(const std::vector<msl_vertex>& full,SectorKey key,int stride){
    if(stride!=2&&stride!=3&&stride!=4)return full;
    // Keep openings and edited edge samples exact. Never bridge holes with low LOD.
    if(full.size()!=864)return full;
    std::array<msl_vertex,169> grid{};std::array<bool,169> present{};
    for(auto v:full){int x=int(std::lround(v.x-key[0]))/2,z=int(std::lround(v.z-key[1]))/2;if(x<0||x>12||z<0||z>12)return full;grid[x*13+z]=v;present[x*13+z]=true;}
    if(std::find(present.begin(),present.end(),false)!=present.end())return full;
    std::vector<msl_vertex> out;auto tri=[&](msl_vertex a,msl_vertex b,msl_vertex c){F3 u{c.x-a.x,c.y-a.y,c.z-a.z},v{b.x-a.x,b.y-a.y,b.z-a.z};auto n=cross(u,v);float len=std::sqrt(n[0]*n[0]+n[1]*n[1]+n[2]*n[2]);if(len>1e-8f)for(auto q:{a,b,c}){q.nx=n[0]/len;q.ny=n[1]/len;q.nz=n[2]/len;out.push_back(q);}};
    auto at=[&](int a,int b){return grid[a*13+b];};
    for(int x=0;x<12;x+=stride)for(int z=0;z<12;z+=stride){
        if(x==0||z==0||x+stride==12||z+stride==12){
            // Perimeter uses all original edge vertices; fan from interior center.
            std::vector<msl_vertex> edge;for(int i=0;i<stride;i+=z==0?1:stride)edge.push_back(at(x+i,z));for(int i=0;i<stride;i+=x+stride==12?1:stride)edge.push_back(at(x+stride,z+i));for(int i=0;i<stride;i+=z+stride==12?1:stride)edge.push_back(at(x+stride-i,z+stride));for(int i=0;i<stride;i+=x==0?1:stride)edge.push_back(at(x,z+stride-i));
            auto mid=at(x+stride/2,z+stride/2);for(size_t i=0;i<edge.size();++i)tri(mid,edge[i],edge[(i+1)%edge.size()]);
        }else{tri(at(x,z),at(x+stride,z),at(x,z+stride));tri(at(x+stride,z),at(x+stride,z+stride),at(x,z+stride));}
    }
    return out.size()<full.size()?out:full;
}
std::vector<ScenerySpec> sector_scenery(const TerrainState& s,SectorKey key){
    std::vector<ScenerySpec> out;std::mt19937 rng(uint32_t(s.seed)^(uint32_t(key[0])*73856093u)^(uint32_t(key[1])*19349663u));std::uniform_real_distribution<double> dist(2,22),scale(.7,1.4);
    for(int i=0;i<3;++i){double x=key[0]+dist(rng),z=key[1]+dist(rng),size=scale(rng);std::string id=std::to_string(key[0])+":"+std::to_string(key[1])+":"+std::to_string(i);
        if((std::abs(x)<12&&std::abs(z)<12)||(x>=16&&x<=64&&std::abs(z)<10)||(x>=22&&x<=50&&z>=22&&z<=50)||base_water(s,x,z).present||regional_entrance(s,x,z)||std::abs(x-river_x(z))<11)continue;
        auto it=s.scenery_damage.find(id);double damage=it==s.scenery_damage.end()?0:it->second;if(damage>=1)continue;
        out.push_back({id,x,surface_height(s,x,z),z,size,damage,i!=0});
    }return out;
}
std::vector<VoxelKey> affected_mine_chunks(VoxelKey key){
    std::set<VoxelKey> chunks;for(auto d:std::array<VoxelKey,7>{{{0,0,0},{1,0,0},{-1,0,0},{0,1,0},{0,-1,0},{0,0,1},{0,0,-1}}}){auto q=key;for(int i=0;i<3;++i)q[i]+=d[i];if(!inside(q))continue;for(int& n:q)n=n/4*4;chunks.insert(q);}return {chunks.begin(),chunks.end()};
}
std::vector<SectorKey> sculpt(TerrainState& s,double x,double z,double r,double amount){
    if(s.mode!=4||!std::isfinite(x)||!std::isfinite(z)||!std::isfinite(r)||!std::isfinite(amount)||r<=0||r>32||std::abs(x)>world_radius(s)+32||std::abs(z)>world_radius(s)+32)return {};
    int extent=world_radius(s);std::set<SectorKey> changed;
    for(int a=std::max(-extent,int(std::ceil((x-r)/2))*2);a<=std::min(extent,int(std::floor((x+r)/2))*2);a+=2)
        for(int b=std::max(-extent,int(std::ceil((z-r)/2))*2);b<=std::min(extent,int(std::floor((z+r)/2))*2);b+=2){
            double dist=std::hypot(a-x,b-z);if(dist>=r||protected_vertex(a,b))continue;auto cave=regional_cave(s,{int(std::floor(a/24.))*24,int(std::floor(b/24.))*24});if(cave.present&&a>=cave.sector[0]+6&&a<=cave.sector[0]+20&&b>=cave.sector[1]&&b<=cave.sector[1]+22)continue;
            auto key=SectorKey{a,b};auto it=s.edits.find(key);double old=it==s.edits.end()?0:it->second;
            double next=std::clamp(old+amount*(1-dist/r),-12.,6.);
            if(std::abs(next-old)<1e-10)continue;
            if(std::abs(next)<1e-10)s.edits.erase(key);else s.edits[key]=next;
            int sx=int(std::floor(a/24.))*24,sz=int(std::floor(b/24.))*24;
            for(int i:{sx-24,sx})for(int j:{sz-24,sz})if(i>=-extent&&i<extent&&j>=-extent&&j<extent&&a>=i&&a<=i+24&&b>=j&&b<=j+24)changed.insert({i,j});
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
namespace {
uint32_t mine_hash(uint32_t x){x^=x>>16;x*=0x7feb352du;x^=x>>15;x*=0x846ca68bu;x^=x>>16;return x;}
}
SectorKey regional_sector(VoxelKey p){return {int(std::floor(p[0]/12.))*24,int(std::floor(p[2]/12.))*24};}
RegionalCave regional_cave(const TerrainState& s,SectorKey k){
    RegionalCave cave{false,k,0};int e=world_radius(s);
    if(!s.regional_caves||s.mode!=4||s.generator!=1||k[0]%24||k[1]%24||k[0]<-e||k[0]>=e||k[1]<-e||k[1]>=e||(std::abs(k[0])<96&&std::abs(k[1])<96))return cave;
    uint32_t hash=mine_hash(uint32_t(s.seed)^uint32_t(k[0])*73856093u^uint32_t(k[1])*19349663u^0x5ab9e31du);
    if(hash%11)return cave;
    double low=1e9,high=-1e9;
    for(int a=6;a<=20;a+=2)for(int b=2;b<=22;b+=2){double x=k[0]+a,z=k[1]+b;if(std::abs(x-river_x(z))<14||lake_ratio(x,z)<1.4)return cave;double h=msl_seeded_height_at(x,z,uint32_t(s.seed));low=std::min(low,h);high=std::max(high,h);}
    if(high-low>3.5)return cave;
    cave.present=true;cave.floor=low-6.2;return cave;
}
bool regional_entrance(const TerrainState& s,double x,double z){if(!s.regional_caves||!std::isfinite(x)||!std::isfinite(z)||std::abs(x)>world_radius(s)||std::abs(z)>world_radius(s))return false;auto c=regional_cave(s,{int(std::floor(x/24))*24,int(std::floor(z/24))*24});return c.present&&x>=c.sector[0]+8&&x<c.sector[0]+12&&z>=c.sector[1]+2&&z<c.sector[1]+12;}
bool regional_inside(const TerrainState& s,double x,double y,double z){if(!s.regional_caves||!std::isfinite(x)||!std::isfinite(y)||!std::isfinite(z)||std::abs(x)>world_radius(s)||std::abs(z)>world_radius(s))return false;auto c=regional_cave(s,{int(std::floor(x/24))*24,int(std::floor(z/24))*24});if(!c.present||y<c.floor-.1||y>surface_height(s,x,z)+.2)return false;double a=x-c.sector[0],b=z-c.sector[1];return (a>=8&&a<=12&&b>=2&&b<=12)||(a>=8&&a<=18&&b>=12&&b<=20&&y<=c.floor+4);}
namespace {
bool regional_initial(const RegionalCave& c,VoxelKey p){
    if(!c.present)return false;int a=p[0]-c.sector[0]/2,b=p[2]-c.sector[1]/2,y=p[1];
    if(a<3||a>9||b<6||b>10||y<0||y>3)return false;
    if(y==0||y==3)return true;
    if(b==6&&(a==4||a==5))return false;
    if(a==3||a==9||b==6||b==10)return true;
    // Interior deposits are surrounded by accessible floor; the outer shell stays intact.
    return (a>=7&&b==8)||(a==8&&b==9);
}
bool regional_internal(const RegionalCave& c,VoxelKey p){int a=p[0]-c.sector[0]/2,b=p[2]-c.sector[1]/2;return p[1]>0&&p[1]<3&&a>3&&a<9&&b>6&&b<10&&regional_initial(c,p);}
}
bool regional_mineable(const TerrainState& s,VoxelKey p){if(p[0]<-384||p[0]>383||p[2]<-384||p[2]>383||p[1]<1||p[1]>2)return false;return regional_internal(regional_cave(s,regional_sector(p)),p);}
bool regional_rock_at(const TerrainState& s,double x,double y,double z,VoxelKey& p){
    if(!s.regional_caves||!std::isfinite(x)||!std::isfinite(y)||!std::isfinite(z)||std::abs(x)>world_radius(s)||std::abs(z)>world_radius(s))return false;
    auto c=regional_cave(s,{int(std::floor(x/24))*24,int(std::floor(z/24))*24});if(!c.present||y<c.floor||y>=c.floor+4)return false;
    p={int(std::floor(x/2)),int(std::floor((y-c.floor)/2))+1,int(std::floor(z/2))};return regional_internal(c,p)&&!s.regional_removed.contains(p);
}
bool carve_regional(TerrainState& s,VoxelKey p){return regional_mineable(s,p)&&s.regional_removed.size()<65536&&s.regional_removed.insert(p).second;}
MineResource regional_resource(const TerrainState& s,VoxelKey p){uint32_t hash=mine_hash(uint32_t(s.seed)^uint32_t(p[0])*73856093u^uint32_t(p[1])*83492791u^uint32_t(p[2])*19349663u);return MineResource(hash%4);}
void append_regional_cave(const TerrainState& s,SectorKey k,std::vector<msl_vertex>& out){
    auto c=regional_cave(s,k);if(!c.present)return;
    std::vector<msl_vertex> surface;surface.reserve(out.size()+1500);
    for(size_t i=0;i+2<out.size();i+=3){double x=(out[i].x+out[i+1].x+out[i+2].x)/3.,z=(out[i].z+out[i+1].z+out[i+2].z)/3.;if(x>=k[0]+8&&x<k[0]+12&&z>=k[1]+2&&z<k[1]+12)continue;surface.insert(surface.end(),out.begin()+i,out.begin()+i+3);}out.swap(surface);
    F3 stone{.49f,.47f,.42f},dark{.39f,.38f,.35f};auto pt=[](double x,double y,double z){return F3{float(x),float(y),float(z)};};
    auto ramp=[&](double x,double z){double t=std::clamp((z-k[1]-2)/10.,0.,1.);return std::lerp(surface_height(s,x,k[1]+2),c.floor,t);};
    for(int a=8;a<12;a+=2)for(int b=2;b<12;b+=2){double x=k[0]+a,z=k[1]+b;quad(out,pt(x,ramp(x,z),z),pt(x+2,ramp(x+2,z),z),pt(x+2,ramp(x+2,z+2),z+2),pt(x,ramp(x,z+2),z+2),{0,1,0},stone);}
    for(int a:{8,12})for(int b=2;b<12;b+=2){double x=k[0]+a,z=k[1]+b;quad(out,pt(x,ramp(x,z),z),pt(x,ramp(x,z+2),z+2),pt(x,surface_height(s,x,z+2),z+2),pt(x,surface_height(s,x,z),z),{a==8?1.f:-1.f,0,0},dark);}
    for(int a=8;a<12;a+=2){double x=k[0]+a,z=k[1]+12;quad(out,pt(x,c.floor+4,z),pt(x+2,c.floor+4,z),pt(x+2,surface_height(s,x+2,z),z),pt(x,surface_height(s,x,z),z),{0,0,-1},stone);}
    auto occupied=[&](VoxelKey p){return regional_initial(c,p)&&!s.regional_removed.contains(p);};
    constexpr std::array<VoxelKey,6> dirs={VoxelKey{1,0,0},{-1,0,0},{0,1,0},{0,-1,0},{0,0,1},{0,0,-1}};
    for(int a=3;a<=9;++a)for(int b=6;b<=10;++b)for(int y=0;y<4;++y){VoxelKey p{k[0]/2+a,y,k[1]/2+b};if(!occupied(p))continue;F3 col=stone;if(regional_internal(c,p)){switch(regional_resource(s,p)){case MineResource::coal:col={.30f,.29f,.27f};break;case MineResource::copper:col={.67f,.42f,.28f};break;case MineResource::iron:col={.65f,.57f,.48f};break;default:break;}}
        for(auto dir:dirs){if(occupied({p[0]+dir[0],p[1]+dir[1],p[2]+dir[2]}))continue;F3 normal{float(dir[0]),float(dir[1]),float(dir[2])},helper=dir[1]?F3{1,0,0}:F3{0,1,0};F3 u=cross(helper,normal),v=cross(normal,u),center=add(pt(2*p[0]+1,c.floor+2*y-1,2*p[2]+1),normal);quad(out,add(add(center,scale(u,-1)),scale(v,-1)),add(add(center,scale(u,-1)),v),add(add(center,u),v),add(add(center,u),scale(v,-1)),normal,col);}
    }
}
MineResource mine_resource(const TerrainState& s,VoxelKey p){
    if(!inside(p)||p[1]==0)return MineResource::stone;
    uint32_t hash=mine_hash(uint32_t(s.seed)^uint32_t(p[0]/2)*73856093u^uint32_t(p[1]/2)*83492791u^uint32_t(p[2]/2)*19349663u);
    unsigned v=hash%100;
    return v<20?MineResource::coal:v<35?MineResource::copper:v<49?MineResource::iron:MineResource::stone;
}
std::vector<VoxelKey> generate_mine_galleries(TerrainState& s){
    std::vector<VoxelKey> added;if(s.mode!=4)return added;
    uint32_t hash=mine_hash(uint32_t(s.seed));
    auto corridor=[&](int x,int z){for(int y:{4,5}){VoxelKey k{x,y,z};if(carve(s,k))added.push_back(k);}};
    // The existing two-block-high central hall is the access trunk.
    // Only carve under the six-layer hill, keeping the roof and bedrock.
    const int north=5+int(hash%2),south=5+int((hash>>2)%2);
    for(int z=3;z<=5;++z)corridor(north,z);
    for(int z=6;z<=9;++z)corridor(south,z);
    for(int x=north;x<=int(8+((hash>>4)&1));++x)corridor(x,3);
    for(int x=south;x<=7;++x)corridor(x,9);
    if((hash>>6)&1)for(int z=3;z<=5;++z)corridor(9,z);
    // A side chamber opening off the southern branch.
    if((hash>>7)&1){corridor(5,8);corridor(6,8);}
    return added;
}
std::vector<VoxelKey> collapse(TerrainState& s,size_t limit){
    if(s.mode!=4||limit==0)return {};std::array<uint8_t,1008> solid{},supported{};std::array<VoxelKey,1008> queue{};size_t head=0,tail=0;std::vector<VoxelKey> fallen;
    auto index=[](VoxelKey q){return (q[0]*7+q[1])*12+q[2];};
    for(int x=0;x<12;++x)for(int y=0;y<7;++y)for(int z=0;z<12;++z)solid[index({x,y,z})]=occupied(s,{x,y,z});
    for(int x=0;x<12;++x)for(int z=0;z<12;++z){VoxelKey q{x,0,z};supported[index(q)]=1;queue[tail++]=q;}
    constexpr std::array<VoxelKey,6> dirs={VoxelKey{1,0,0},{-1,0,0},{0,1,0},{0,-1,0},{0,0,1},{0,0,-1}};
    while(head<tail){auto p=queue[head++];for(auto d:dirs){auto q=p;for(int i=0;i<3;++i)q[i]+=d[i];if(!inside(q))continue;int j=index(q);if(solid[j]&&!supported[j]){supported[j]=1;queue[tail++]=q;}}}
    for(int y=1;y<7&&fallen.size()<limit;++y)for(int x=0;x<12&&fallen.size()<limit;++x)for(int z=0;z<12&&fallen.size()<limit;++z){VoxelKey q{x,y,z};if(solid[index(q)]&&!supported[index(q)]&&carve(s,q))fallen.push_back(q);}return fallen;
}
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
            F3 col=y>=5?F3{.59f,.57f,.53f}:F3{.47f,.46f,.43f};switch(mine_resource(s,{x,y,z})){case MineResource::coal:col={.30f,.29f,.27f};break;case MineResource::copper:col={.67f,.42f,.28f};break;case MineResource::iron:col={.65f,.57f,.48f};break;default:break;}
            quad(out,a,b,c,d,n,col);
        }
    }
    return out;
}
WaterSample base_water(const TerrainState& s,double x,double z){
    if(s.mode!=4||std::abs(x)>world_radius(s)||std::abs(z)>world_radius(s))return {};
    if(lake_ratio(x,z)<1&&surface_height(s,x,z)<-.1)return {true,-.1,0,0};
    if(std::abs(x-river_x(z))<=5.8&&surface_height(s,x,z)<-.35){double vx=std::cos(z*.055)*.44;double len=std::hypot(vx,1.);return {true,-.35,vx*2.2/len,2.2/len};}
    return {};
}
std::vector<msl_vertex> base_water_mesh(bool wide){return base_water_mesh(wide?192:96);}
std::vector<msl_vertex> base_water_mesh(int extent){
    std::vector<msl_vertex> out;F3 n{0,1,0},c{.18f,.48f,.66f};
    for(int z=-extent;z<extent;z+=2){
        float a=float(river_x(z)),b=float(river_x(z+2));
        quad(out,{a-5.8f,-.35f,float(z)},{a+5.8f,-.35f,float(z)},{b+5.8f,-.35f,float(z+2)},{b-5.8f,-.35f,float(z+2)},n,c,.73f);
    }
    for(int i=0;i<64;++i){
        double a=6.283185307179586*i/64,b=6.283185307179586*(i+1)/64;
        emit(out,{62,-.1f,-42},n,c,.73f);emit(out,{float(62+16*std::cos(a)),-.1f,float(-42+12*std::sin(a))},n,c,.73f);emit(out,{float(62+16*std::cos(b)),-.1f,float(-42+12*std::sin(b))},n,c,.73f);
    }return out;
}
namespace {
bool surface_valid(SectorKey k,int extent){int e=extent/2;double x=k[0]*2+1,z=k[1]*2+1;return k[0]>=-e&&k[0]<e&&k[1]>=-e&&k[1]<e&&!(x>=16&&x<=64&&std::abs(z)<9)&&!(x>=24&&x<48&&z>=24&&z<48);}
bool cave_valid(SectorKey k){return k[0]>=0&&k[0]<22&&k[1]>=0&&k[1]<4;}
bool mine_valid(const TerrainState& s,VoxelKey k){return inside(k)&&!occupied(s,k);}
template<class Map,class K> double amount(const Map& m,K k){auto i=m.find(k);return i==m.end()?0:i->second;}
bool finite_between(double v,double lo,double hi){return std::isfinite(v)&&v>=lo&&v<=hi;}
SectorKey surface_cell(double x,double z){return {int(std::floor(x/2)),int(std::floor(z/2))};}
SectorKey cave_cell(double x,double z){return {int(std::floor((x-18)/2)),int(std::floor((z+4)/2))};}
VoxelKey mine_cell(double x,double y,double z){return {int(std::floor((x-24)/2)),int(std::floor((y+8)/2)),int(std::floor((z-24)/2))};}
int mine_index(VoxelKey k){return (k[0]*7+k[1])*12+k[2];}
VoxelKey mine_key(int i){return {i/84,(i/12)%7,i%12};}
void water_face(std::vector<msl_vertex>& out,double x,double y,double z){
    float a=float(x),b=float(y),c=float(z);
    quad(out,{a-1,b,c-1},{a+1,b,c-1},{a+1,b,c+1},{a-1,b,c+1},{0,1,0},{.18f,.48f,.66f},.73f);
}
}
std::string validate_water(const TerrainState& s){
    auto& w=s.water;if(!finite_between(w.rainfall_mm_min,0,120)||!finite_between(w.rain_input,0,1e12)||!finite_between(w.source_input,0,1e12)||!finite_between(w.source_output,0,1e12)||w.surface.size()>2048||w.cave.size()>88||w.mine.size()>1008)return "Água excede limites.";
    for(auto [k,v]:w.surface)if(!surface_valid(k,world_radius(s))||!finite_between(v,0,24))return "Célula de superfície inválida.";
    for(auto [k,v]:w.cave)if(!cave_valid(k)||!finite_between(v,0,14))return "Célula de caverna inválida.";
    for(auto [k,v]:w.mine)if(!mine_valid(s,k)||!finite_between(v,0,8))return "Célula de mina inválida.";
    return {};
}
double add_water(TerrainState& s,double x,double y,double z,double volume){
    if(s.mode!=4||!s.water.enabled||!finite_between(x,-world_radius(s),world_radius(s))||!finite_between(z,-world_radius(s),world_radius(s))||!finite_between(y,-20,50)||!finite_between(volume,0,1000000))return 0;
    auto& w=s.water;
    auto mine=mine_cell(x,y,z);if(w.underground&&mine_valid(s,mine)){
        double old=amount(w.mine,mine),moved=std::min(volume,8-old);
        if(moved>0){if(old==0)w.mine_order.push_back(mine);w.mine[mine]=old+moved;}return moved;
    }
    auto cave=cave_cell(x,z);if(w.underground&&cave_valid(cave)&&y>=-.1&&y<3.6){
        double old=amount(w.cave,cave),moved=std::min(volume,14-old);if(moved>0)w.cave[cave]=old+moved;return moved;
    }
    auto k=surface_cell(x,z);if(regional_entrance(s,x,z)||!surface_valid(k,world_radius(s))||base_water(s,k[0]*2+1,k[1]*2+1).present||(!w.surface.contains(k)&&w.surface.size()>=2048))return 0;
    double old=amount(w.surface,k),moved=std::min(volume,(24-old)*4);if(moved>0)w.surface[k]=old+moved/4;return moved;
}
double transfer_water(TerrainState& s,double ax,double ay,double az,double bx,double by,double bz,double volume){
    if(s.mode!=4||!s.water.enabled||!finite_between(volume,0,1000000)||!finite_between(ax,-world_radius(s),world_radius(s))||!finite_between(az,-world_radius(s),world_radius(s))||!finite_between(ay,-20,50))return 0;
    if(!finite_between(bx,-world_radius(s),world_radius(s))||!finite_between(bz,-world_radius(s),world_radius(s))||!finite_between(by,-20,50))return 0;
    auto sample=sample_water(s,ax,ay,az);if(!sample.present||ay>sample.height)return 0;
    auto& w=s.water;
    auto mine=mine_cell(ax,ay,az);auto cave=cave_cell(ax,az);auto surface=surface_cell(ax,az);
    int type=0;double available=0;
    if(w.underground&&mine_valid(s,mine)){type=1;available=amount(w.mine,mine);if(mine==mine_cell(bx,by,bz))return 0;}
    else if(w.underground&&cave_valid(cave)&&ay>=-.1&&ay<3.6){type=2;available=amount(w.cave,cave);if(cave==cave_cell(bx,bz)&&by>=-.1&&by<3.6)return 0;}
    else if(base_water(s,ax,az).present){type=3;available=volume;}
    else{type=4;available=amount(w.surface,surface)*4;if(surface==surface_cell(bx,bz))return 0;}
    double request=std::min(volume,available);if(request<=0)return 0;
    bool destination_fixed=base_water(s,bx,bz).present&&by>=surface_height(s,bx,bz);if(type==3&&destination_fixed)return 0;double moved=destination_fixed?request:add_water(s,bx,by,bz,request);
    if(moved<=0)return 0;if(type==3)w.source_input=std::min(1e12,w.source_input+moved);if(destination_fixed)w.source_output=std::min(1e12,w.source_output+moved);
    if(type==1){w.mine[mine]=std::max(0.,w.mine[mine]-moved);if(w.mine[mine]==0)w.mine.erase(mine);}
    else if(type==2){w.cave[cave]=std::max(0.,w.cave[cave]-moved);if(w.cave[cave]==0)w.cave.erase(cave);}
    else if(type==4){w.surface[surface]=std::max(0.,w.surface[surface]-moved/4);if(w.surface[surface]==0)w.surface.erase(surface);}
    return moved;
}
double water_volume(const TerrainState& s){
    double sum=0;for(auto [k,v]:s.water.surface)sum+=v*4;for(auto [k,v]:s.water.cave)sum+=v;for(auto [k,v]:s.water.mine)sum+=v;return sum;
}
bool step_water(TerrainState& s,msl_context* ctx,double dt){
    if(!ctx||!finite_between(dt,0,1))return false;
    if(s.mode!=4||!s.water.enabled||dt==0)return true;
    if(!validate_water(s).empty())return false;
    auto w=s.water;double rain=w.rain?w.rainfall_mm_min*dt/60000:0;
    std::set<SectorKey> active;auto cell=[&](SectorKey k){if(surface_valid(k,world_radius(s))&&active.size()<2048&&!regional_entrance(s,k[0]*2+1,k[1]*2+1))active.insert(k);};
    // Wet cells take precedence. Neighbouring dry cells are bounded by the ABI.
    for(auto [k,v]:w.surface)if(v>0)cell(k);
    for(auto [k,v]:w.surface)if(v>0)for(int x=-1;x<=1;++x)for(int z=-1;z<=1;++z)cell({k[0]+x,k[1]+z});
    for(auto [k,v]:s.edits){if(active.size()>=2048)break;for(int x=-2;x<2;++x)for(int z=-2;z<2;++z)cell({k[0]/2+x,k[1]/2+z});}
    // Sample catchment cells in rotating deterministic order; bounded sparse water remains authoritative.
    if(w.catchment_rain&&rain>0){int side=world_radius(s),e=side/2;for(int i=0;i<64&&active.size()<2048;++i){unsigned q=w.rain_cursor%unsigned(side*side);w.rain_cursor=(q+1)%unsigned(side*side);SectorKey k{int(q/side)-e,int(q%side)-e};if(surface_valid(k,world_radius(s))&&!base_water(s,k[0]*2+1,k[1]*2+1).present)cell(k);}}
    std::vector<SectorKey> keys(active.begin(),active.end());std::map<SectorKey,uint32_t> index;std::vector<msl_water_cell> cells;std::vector<msl_water_edge> edges;
    for(size_t i=0;i<keys.size();++i){auto k=keys[i];index[k]=uint32_t(i);double x=k[0]*2+1,z=k[1]*2+1;auto fixed=base_water(s,x,z);double old=amount(w.surface,k),depth=fixed.present?0:std::min(24.,old+rain);if(!fixed.present)w.rain_input=std::min(1e12,w.rain_input+std::max(0.,depth-old)*4);cells.push_back({surface_height(s,x,z),depth,fixed.height,fixed.present?1u:0u});}
    for(uint32_t i=0;i<keys.size();++i){auto k=keys[i];for(int axis=0;axis<2;++axis){auto n=k;++n[axis];auto found=index.find(n);if(found==index.end())continue;auto j=found->second;if(cells[i].fixed&&cells[j].fixed)continue;edges.push_back({i,j,surface_height(s,k[0]*2+1+(axis==0),k[1]*2+1+(axis==1)),uint32_t(axis)});}}
    std::vector<msl_water_result> results(keys.size());
    if(!keys.empty()&&msl_surface_step(ctx,cells.data(),cells.size(),edges.data(),edges.size(),dt,results.data(),results.size())!=MSL_OK)return false;
    double before_surface=0,after_surface=0;for(size_t i=0;i<keys.size();++i)if(!cells[i].fixed){before_surface+=cells[i].depth*4;after_surface+=results[i].depth*4;}double exchange=after_surface-before_surface;if(exchange>0)w.source_input=std::min(1e12,w.source_input+exchange);else w.source_output=std::min(1e12,w.source_output-exchange);
    w.surface.clear();w.flow.clear();
    for(size_t i=0;i<keys.size();++i)if(!cells[i].fixed&&results[i].depth>0){w.surface[keys[i]]=results[i].depth;w.flow[keys[i]]={results[i].vx,results[i].vz};}
    if(w.underground){
        if(rain>0){
            for(int x=0;x<22;++x)for(int z=0;z<4;++z){double px=19+2*x,pz=-3+2*z;if(std::abs(pz)<4&&((px>19&&px<27)||(px>53&&px<61))){SectorKey k{x,z};double old=amount(w.cave,k),next=std::min(14.,old+rain*4);w.cave[k]=next;w.rain_input=std::min(1e12,w.rain_input+next-old);}}
            for(int x=0;x<12;++x)for(int z=0;z<12;++z){VoxelKey k{x,6,z};if(mine_valid(s,k)){double old=amount(w.mine,k);if(old==0)w.mine_order.push_back(k);w.mine[k]=std::min(8.,old+rain*4);w.rain_input=std::min(1e12,w.rain_input+w.mine[k]-old);}}
        }
        if(!w.cave.empty()){
            constexpr int n=88;std::vector<double> v(n),out(2*n);std::vector<int32_t> neighbors(n*2,-1),wet;
            for(int x=0;x<22;++x)for(int z=0;z<4;++z){int i=x*4+z;v[i]=amount(w.cave,SectorKey{x,z});if(v[i]>0)wet.push_back(i);if(x<21)neighbors[i*2]=i+4;if(z<3)neighbors[i*2+1]=i+1;}
            if(msl_underground_step(ctx,v.data(),n,neighbors.data(),wet.data(),wet.size(),nullptr,0,0,dt,out.data(),out.size())!=MSL_OK)return false;
            w.cave.clear();for(int i=0;i<n;++i)if(out[i]>0)w.cave[{i/4,i%4}]=out[i];
        }
        if(!w.mine.empty()){
            constexpr int n=1008;std::vector<double> v(n),out(2*n);std::vector<int32_t> neighbors(n*5,-1),wet,gravity;std::set<int> seen;
            constexpr std::array<VoxelKey,5> dirs={VoxelKey{0,-1,0},{1,0,0},{-1,0,0},{0,0,-1},{0,0,1}};
            for(auto [k,value]:w.mine)v[mine_index(k)]=value;
            for(auto k:w.mine_order)if(mine_valid(s,k)&&v[mine_index(k)]>0&&seen.insert(mine_index(k)).second)wet.push_back(mine_index(k));
            for(int i=0;i<n;++i){auto k=mine_key(i);if(!mine_valid(s,k))continue;if(v[i]>0&&seen.insert(i).second)wet.push_back(i);
                for(int j=0;j<5;++j){auto q=k;for(int a=0;a<3;++a)q[a]+=dirs[j][a];if(mine_valid(s,q))neighbors[i*5+j]=mine_index(q);}}
            gravity=wet;std::stable_sort(gravity.begin(),gravity.end(),[](int a,int b){return mine_key(a)[1]<mine_key(b)[1];});
            if(msl_underground_step(ctx,v.data(),n,neighbors.data(),wet.data(),wet.size(),gravity.data(),gravity.size(),1,dt,out.data(),out.size())!=MSL_OK)return false;
            w.mine.clear();w.mine_order.clear();
            for(int j=0;j<n&&out[n+j]>=0;++j){int i=int(out[n+j]);auto k=mine_key(i);w.mine[k]=out[i];w.mine_order.push_back(k);}
        }
    }
    s.water=std::move(w);return true;
}
WaterSample sample_water(const TerrainState& s,double x,double y,double z){
    if(s.mode!=4||!finite_between(x,-world_radius(s),world_radius(s))||!finite_between(z,-world_radius(s),world_radius(s))||!finite_between(y,-10000,10000))return {};
    auto& w=s.water;if(!w.enabled)return base_water(s,x,z);
    if(w.underground){
        auto mine=mine_cell(x,y,z);if(mine_valid(s,mine)){double v=amount(w.mine,mine);return v>1e-6?WaterSample{true,-8+2*mine[1]+v/4,0,0}:WaterSample{};}
        auto cave=cave_cell(x,z);if(cave_valid(cave)&&y>=-.1&&y<3.6){double v=amount(w.cave,cave);return v>1e-6?WaterSample{true,v/4,0,0}:WaterSample{};}
    }
    auto k=surface_cell(x,z);double v=amount(w.surface,k);if(v>=.015){auto found=w.flow.find(k);std::array<float,2> flow=found==w.flow.end()?std::array<float,2>{}:found->second;return {true,surface_height(s,k[0]*2+1,k[1]*2+1)+v,flow[0],flow[1]};}
    return base_water(s,x,z);
}
HydroForce hydro_force(WaterSample s,double y,double h,double volume,double mass,double gravity,double density,double vx,double vy,double vz){HydroForce out;if(!s.present||h<=0||volume<=0||mass<=0||gravity<0||density<=0)return out;out.submersion=std::clamp((s.height-y+h*.5)/h,0.,1.);double fraction=out.submersion;out.lift=std::min(volume*gravity*density*fraction,mass*gravity*6);out.drag_x=std::clamp((s.vx-vx)*mass*.8*fraction,-mass*50,mass*50);out.drag_y=std::clamp(-vy*mass*fraction,-mass*50,mass*50);out.drag_z=std::clamp((s.vz-vz)*mass*.8*fraction,-mass*50,mass*50);return out;}
std::vector<msl_vertex> dynamic_water_mesh(const TerrainState& s){
    std::vector<msl_vertex> out;auto& w=s.water;if(s.mode!=4||!w.enabled)return out;
    for(auto [k,v]:w.surface)if(v>=.015&&!base_water(s,k[0]*2+1,k[1]*2+1).present)water_face(out,k[0]*2+1,surface_height(s,k[0]*2+1,k[1]*2+1)+v,k[1]*2+1);
    if(w.underground){
        for(auto [k,v]:w.cave)if(v>=.015)water_face(out,19+2*k[0],std::max(.005,v/4),-3+2*k[1]);
        for(auto [k,v]:w.mine)if(v>=.015&&!(v>=7.999&&amount(w.mine,VoxelKey{k[0],k[1]+1,k[2]})>.015))water_face(out,25+2*k[0],std::min(-6.005+2*k[1],-8+2*k[1]+v/4),25+2*k[2]);
    }return out;
}

}
