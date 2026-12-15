#include "msl/core.h"
#include "pool.hpp"
#include "terrain.hpp"
#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <memory>
#include <mutex>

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
