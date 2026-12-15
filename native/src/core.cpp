#include "msl/core.h"
#include "pool.hpp"
#include "terrain.hpp"
#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <memory>
#include <mutex>
#include <numeric>
#include <vector>
#include <limits>

struct msl_context {
    msl::Pool pool;
    std::mutex api;
    explicit msl_context(uint32_t n):pool(n){}
};
uint32_t msl_abi_version(){return 1;}
uint32_t msl_recommended_workers(uint32_t cores,int mobile,int mode){
    uint32_t available=cores>2?cores-2:1;
    if(mode==1) return 1;
    if(mode==2) return std::min(2u,available);
    if(mode==3) return std::min(mobile?6u:12u,available);
    return std::min(mobile?3u:8u,available);
}
msl_context* msl_create(uint32_t workers){
    if(!workers||workers>32) return nullptr;
    try {return new msl_context(workers);} catch(...) {return nullptr;}
}
void msl_destroy(msl_context* ctx){delete ctx;}
uint32_t msl_workers(const msl_context* ctx){return ctx?uint32_t(ctx->pool.size()):0;}
uint32_t msl_last_participants(const msl_context* ctx){return ctx?uint32_t(std::popcount(ctx->pool.participation())):0;}
double msl_height_at(double x,double z){return msl::height(x,z);}
int msl_terrain_batch(msl_context* ctx,const msl_sector* keys,size_t n,
    const msl_edit* edits,size_t ne,msl_vertex* out,size_t cap,uint32_t* counts,size_t nc){
    if(!ctx || n>MSL_MAX_SECTORS || ne>MSL_MAX_EDITS || (ne&&!edits) ||
       (n&&(!keys||!out||!counts)) || cap<n*MSL_SECTOR_VERTICES || nc<n) return MSL_INVALID;
    try {
        std::lock_guard lock(ctx->api);
        auto heights=std::make_unique<msl::Heights>();
        std::array<bool,msl::side*msl::side> seen{};
        for(size_t i=0;i<ne;++i){
            auto e=edits[i];
            if(e.x < -192 || e.x>192 || e.z < -192 || e.z>192 || e.x%2 || e.z%2 ||
               !std::isfinite(e.delta) || e.delta < -12 || e.delta>6) return MSL_INVALID;
            auto idx=(e.x+192)/2*msl::side+(e.z+192)/2;
            if(seen[idx]) return MSL_INVALID;
            seen[idx]=true; (*heights)[idx]=e.delta;
        }
        for(size_t i=0;i<n;++i)
            if(keys[i].x < -192 || keys[i].x>168 || keys[i].z < -192 || keys[i].z>168 ||
               keys[i].x%24 || keys[i].z%24) return MSL_INVALID;
        ctx->pool.run(n,[&](size_t i){
            counts[i]=msl::sector(keys[i],*heights,out+i*MSL_SECTOR_VERTICES);
        });
        return MSL_OK;
    } catch(...) {return MSL_ERROR;}
}

int msl_surface_step(msl_context* ctx,const msl_water_cell* cells,size_t n,
    const msl_water_edge* edges,size_t ne,double delta,msl_water_result* out,size_t cap){
    if(!ctx || n>MSL_MAX_WATER_CELLS || ne>MSL_MAX_WATER_EDGES || cap<n ||
       (n&&(!cells||!out)) || (ne&&!edges) || !std::isfinite(delta) || delta<0 || delta>1)
        return MSL_INVALID;
    try {
        std::lock_guard lock(ctx->api);
        for(size_t i=0;i<n;++i){
            const auto c=cells[i];
            if(!std::isfinite(c.bed)||!std::isfinite(c.depth)||!std::isfinite(c.fixed_head) ||
                c.depth<0||c.depth>24||c.fixed>1)return MSL_INVALID;
        }
        // Partition by connectivity, retaining the original edge order in each island.
        // A fixed source is included in its island because flow vectors are accumulated.
        std::vector<uint32_t> parent(n);
        std::iota(parent.begin(),parent.end(),0u);
        auto root=[&](uint32_t x){
            while(parent[x]!=x){parent[x]=parent[parent[x]];x=parent[x];}
            return x;
        };
        for(size_t i=0;i<ne;++i){
            const auto e=edges[i];
            if(e.a>=n||e.b>=n||e.a==e.b||e.axis>1||!std::isfinite(e.sill))return MSL_INVALID;
            auto ra=root(e.a),rb=root(e.b);
            if(ra!=rb)parent[rb]=ra;
        }
        std::vector<std::vector<uint32_t>> islands;
        std::vector<int> island_index(n,-1);
        for(uint32_t i=0;i<ne;++i){
            auto r=root(edges[i].a);
            if(island_index[r]<0){island_index[r]=int(islands.size());islands.emplace_back();}
            islands[size_t(island_index[r])].push_back(i);
        }
        for(size_t i=0;i<n;++i)out[i]={cells[i].fixed?0.:cells[i].depth,0,0,std::numeric_limits<uint32_t>::max()};
        auto head=[&](uint32_t i){return cells[i].fixed?cells[i].fixed_head:cells[i].bed+out[i].depth;};
        ctx->pool.run(islands.size(),[&](size_t k){
            for(uint32_t i:islands[k]){
                auto e=edges[i];
                if(cells[e.a].fixed&&cells[e.b].fixed)continue;
                double ha=head(e.a),hb=head(e.b);
                if(std::abs(ha-hb)<.003)continue;
                uint32_t donor=ha>hb?e.a:e.b,receiver=ha>hb?e.b:e.a;
                double driving=head(donor)-std::max(head(receiver),e.sill);
                if(driving<=0)continue;
                double moved=std::min(driving*delta*.65,.3);
                if(!cells[donor].fixed)moved=std::min(moved,out[donor].depth);
                if(!cells[receiver].fixed)moved=std::min(moved,24.-out[receiver].depth);
                if(moved<=.00001)continue;
                if(!cells[donor].fixed)out[donor].depth=std::max(0.,out[donor].depth-moved);
                if(!cells[receiver].fixed)out[receiver].depth+=moved;
                float velocity=float(std::min(2.5,moved/std::max(delta,.001)*2.0))*(donor==e.a?1.f:-1.f);
                for(auto j:{donor,receiver}){
                    auto& v=out[j];v.first_edge=std::min(v.first_edge,i);
                    if(e.axis==0)v.vx+=velocity;else v.vz+=velocity;
                }
            }
        });
        return MSL_OK;
    }catch(...){return MSL_ERROR;}
}

int msl_mechanical_step(msl_context* ctx,const msl_mech_node* nodes,size_t n,
    msl_mech_result* out,size_t cap){
    if(!ctx||n>MSL_MAX_MECH_NODES||cap<n||(n&&(!nodes||!out)))return MSL_INVALID;
    try{
        std::lock_guard lock(ctx->api);
        std::vector<uint32_t> parent(n), degree(n,0);
        std::iota(parent.begin(),parent.end(),0u);
        auto root=[&](uint32_t i){
            while(parent[i]!=i){parent[i]=parent[parent[i]];i=parent[i];}
            return i;
        };
        std::vector<std::vector<uint32_t>> children(n);
        for(uint32_t i=0;i<n;++i){
            const auto& v=nodes[i];
            if(v.flags>7||v.diff_sign < -1||v.diff_sign>1||!v.branches||
                !std::isfinite(v.base_rpm)||!std::isfinite(v.ratio)||!std::isfinite(v.previous_rpm)||
                !std::isfinite(v.sun_teeth)||!std::isfinite(v.ring_teeth)||
                !std::isfinite(v.diff_bias)||!std::isfinite(v.wheel_delta)||
                !std::isfinite(v.motor_torque)||!std::isfinite(v.efficiency)||
                ((v.flags&MSL_MECH_PLANETARY)&&(v.sun_teeth<=0||v.ring_teeth<=0)))return MSL_INVALID;
            for(int32_t p:{v.parent,v.ring}){
                if(p < -1 || (p>=0 && (size_t(p)>=n||uint32_t(p)==i)))return MSL_INVALID;
                if(p<0)continue;
                children[size_t(p)].push_back(i);++degree[i];
                auto a=root(i),b=root(uint32_t(p));if(a!=b)parent[b]=a;
            }
        }
        // Kahn order eliminates recursive depth and catches malformed cycles.
        std::vector<uint32_t> order;order.reserve(n);
        for(uint32_t i=0;i<n;++i)if(!degree[i])order.push_back(i);
        for(size_t k=0;k<order.size();++k)
            for(auto c:children[order[k]])if(--degree[c]==0)order.push_back(c);
        if(order.size()!=n)return MSL_INVALID;
        std::vector<std::vector<uint32_t>> islands;
        std::vector<int32_t> index(n,-1);
        for(auto i:order){
            auto r=root(i);
            if(index[r]<0){index[r]=int32_t(islands.size());islands.emplace_back();}
            islands[size_t(index[r])].push_back(i);
        }
        std::vector<msl_mech_result> result(n);
        ctx->pool.run(islands.size(),[&](size_t k){
            for(auto i:islands[k]){
                const auto& v=nodes[i];auto& r=result[i];
                double speed=v.base_rpm;
                if(v.parent>=0){
                    const auto& source=nodes[v.parent];
                    speed=result[v.parent].rpm;
                    if(v.diff_sign){
                        double bias=std::clamp(source.diff_bias,-1.,1.);
                        bias=std::clamp(bias+source.wheel_delta/std::max(std::abs(speed)*2.,1.)*.5,-1.,1.);
                        speed+=v.diff_sign*std::abs(speed)*bias;
                    }
                    speed*=v.ratio;
                }
                if(v.flags&MSL_MECH_PLANETARY){
                    r.sun_rpm=speed;r.ring_rpm=v.ring>=0?result[v.ring].rpm:0.;
                    speed=(r.sun_rpm*v.sun_teeth+r.ring_rpm*v.ring_teeth)/(v.sun_teeth+v.ring_teeth);
                }
                if(v.flags&MSL_MECH_FLYWHEEL)
                    speed=v.previous_rpm+std::clamp(speed-v.previous_rpm,-1.67,1.67);
                r.rpm=speed;
                double torque=0.;
                if((v.flags&MSL_MECH_MOTOR)&&std::abs(speed)>.001)torque=v.motor_torque;
                else if(std::abs(speed)>.001){
                    double watts=0.;
                    for(int32_t p:{v.parent,v.ring})if(p>=0)
                        watts+=result[p].torque*std::abs(result[p].rpm)/nodes[p].branches;
                    torque=watts/std::abs(speed)*v.efficiency;
                }
                r.torque=std::clamp(torque,0.,1500.);
            }
        });
        for(const auto& r:result)
            if(!std::isfinite(r.rpm)||!std::isfinite(r.torque)||!std::isfinite(r.sun_rpm)||!std::isfinite(r.ring_rpm))return MSL_INVALID;
        if(n)std::copy(result.begin(),result.end(),out);
        return MSL_OK;
    }catch(...){return MSL_ERROR;}
}
