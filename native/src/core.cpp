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
