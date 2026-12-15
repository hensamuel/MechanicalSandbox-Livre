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
#include <list>
#include <unordered_map>

namespace {
struct TopologyCache {
    size_t nodes=std::numeric_limits<size_t>::max();
    std::vector<std::array<int32_t,2>> key;
    std::vector<std::vector<uint32_t>> groups;
    template<class At> bool matches(size_t n,size_t links,At at) const {
        if(nodes!=n||key.size()!=links)return false;
        for(size_t i=0;i<links;++i)if(key[i]!=at(i))return false;
        return true;
    }
    template<class At> void store(size_t n,size_t links,At at,std::vector<std::vector<uint32_t>> next){
        std::vector<std::array<int32_t,2>> signature;
        signature.reserve(links);
        for(size_t i=0;i<links;++i)signature.push_back(at(i));
        key.swap(signature);groups.swap(next);nodes=n;
    }
};
}
struct msl_context {
    msl::Pool pool;
    std::mutex api;
    TopologyCache mechanical,surface,circuit,fluid;
    std::vector<msl_mech_result> mechanical_result;
    std::atomic_uint64_t rebuilds{0};
    explicit msl_context(uint32_t n):pool(n){}
};
uint32_t msl_abi_version(){return 1;}
uint32_t msl_recommended_workers(uint32_t cores,int mobile,int mode){
    uint32_t available=cores>2?cores-2:1;
    if(mode==1) return 1;
    if(mode==2) return std::min(2u,available);
    if(mode==3) return std::min(mobile?6u:(cores>=20?16u:12u),available);
    return std::min(mobile?3u:(cores>=20?12u:8u),available);
}
msl_context* msl_create(uint32_t workers){
    if(!workers||workers>32) return nullptr;
    try {return new msl_context(workers);} catch(...) {return nullptr;}
}
void msl_destroy(msl_context* ctx){delete ctx;}
uint32_t msl_workers(const msl_context* ctx){return ctx?uint32_t(ctx->pool.size()):0;}
uint32_t msl_last_participants(const msl_context* ctx){return ctx?uint32_t(std::popcount(ctx->pool.participation())):0;}
uint64_t msl_topology_rebuilds(const msl_context* ctx){return ctx?ctx->rebuilds.load():0;}
double msl_height_at(double x,double z){return msl::height(x,z);}
double msl_seeded_height_at(double x,double z,uint32_t seed){return std::isfinite(x)&&std::isfinite(z)&&std::abs(x)<=10000&&std::abs(z)<=10000?msl::seeded_height(x,z,seed):0;}
static int terrain_batch_impl(msl_context* ctx,const msl_sector* keys,size_t n,
    const msl_edit* edits,size_t ne,msl_vertex* out,size_t cap,uint32_t* counts,size_t nc,bool procedural,uint32_t seed){
    if(!ctx || n>MSL_MAX_SECTORS || ne>(procedural?591361u:MSL_MAX_EDITS) || (ne&&!edits) ||
       (n&&(!keys||!out||!counts)) || cap<n*MSL_SECTOR_VERTICES || nc<n) return MSL_INVALID;
    try {
        std::lock_guard lock(ctx->api);
        if(procedural){
            constexpr int extent=768,side=769;
            auto index=[](int x,int z){return uint32_t((x+extent)/2*side+(z+extent)/2);};
            std::unordered_map<uint32_t,float> edits_by_vertex;edits_by_vertex.reserve(ne);
            for(size_t i=0;i<ne;++i){auto e=edits[i];if(e.x< -extent||e.x>extent||e.z< -extent||e.z>extent||e.x%2||e.z%2||!std::isfinite(e.delta)||e.delta< -12||e.delta>6||!edits_by_vertex.emplace(index(e.x,e.z),e.delta).second)return MSL_INVALID;}
            for(size_t i=0;i<n;++i)if(keys[i].x< -extent||keys[i].x>extent-24||keys[i].z< -extent||keys[i].z>extent-24||keys[i].x%24||keys[i].z%24)return MSL_INVALID;
            const auto& sparse=edits_by_vertex;
            ctx->pool.run(n,[&](size_t i){std::array<float,169> local{};for(int x=0;x<13;++x)for(int z=0;z<13;++z){auto it=sparse.find(index(keys[i].x+x*2,keys[i].z+z*2));if(it!=sparse.end())local[x*13+z]=it->second;}counts[i]=msl::sector_local(keys[i],local,out+i*MSL_SECTOR_VERTICES,true,seed);});
            return MSL_OK;
        }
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
            counts[i]=msl::sector(keys[i],*heights,out+i*MSL_SECTOR_VERTICES,procedural,seed);
        });
        return MSL_OK;
    } catch(...) {return MSL_ERROR;}
}

int msl_terrain_batch(msl_context* ctx,const msl_sector* keys,size_t n,const msl_edit* edits,size_t ne,msl_vertex* out,size_t cap,uint32_t* counts,size_t nc){return terrain_batch_impl(ctx,keys,n,edits,ne,out,cap,counts,nc,false,0);}
int msl_seeded_terrain_batch(msl_context* ctx,const msl_sector* keys,size_t n,const msl_edit* edits,size_t ne,msl_vertex* out,size_t cap,uint32_t* counts,size_t nc,uint32_t seed){return terrain_batch_impl(ctx,keys,n,edits,ne,out,cap,counts,nc,true,seed);}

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
        for(size_t i=0;i<ne;++i){
            const auto e=edges[i];
            if(e.a>=n||e.b>=n||e.a==e.b||e.axis>1||!std::isfinite(e.sill))return MSL_INVALID;
        }
        auto key=[&](size_t i){return std::array<int32_t,2>{int32_t(edges[i].a),int32_t(edges[i].b)};};
        if(!ctx->surface.matches(n,ne,key)){
            std::vector<uint32_t> parent(n);
            std::iota(parent.begin(),parent.end(),0u);
            auto root=[&](uint32_t x){
                while(parent[x]!=x){parent[x]=parent[parent[x]];x=parent[x];}return x;
            };
            for(size_t i=0;i<ne;++i){auto ra=root(edges[i].a),rb=root(edges[i].b);if(ra!=rb)parent[rb]=ra;}
            std::vector<std::vector<uint32_t>> islands;
            std::vector<int> index(n,-1);
            for(uint32_t i=0;i<ne;++i){
                auto r=root(edges[i].a);
                if(index[r]<0){index[r]=int(islands.size());islands.emplace_back();}
                islands[size_t(index[r])].push_back(i);
            }
            ctx->surface.store(n,ne,key,std::move(islands));++ctx->rebuilds;
        }
        const auto& islands=ctx->surface.groups;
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
        },ne<128?std::max(size_t(1),islands.size()):size_t(1));
        return MSL_OK;
    }catch(...){return MSL_ERROR;}
}

int msl_mechanical_step(msl_context* ctx,const msl_mech_node* nodes,size_t n,
    msl_mech_result* out,size_t cap){
    if(!ctx||n>size_t(INT32_MAX)||cap<n||(n&&(!nodes||!out)))return MSL_INVALID;
    try{
        std::lock_guard lock(ctx->api);
        for(uint32_t i=0;i<n;++i){
            const auto& v=nodes[i];
            if(v.flags>31||((v.flags&24u)==24u)||v.diff_sign < -1||v.diff_sign>1||!v.branches||
                !std::isfinite(v.base_rpm)||!std::isfinite(v.ratio)||!std::isfinite(v.previous_rpm)||
                !std::isfinite(v.sun_teeth)||!std::isfinite(v.ring_teeth)||
                !std::isfinite(v.diff_bias)||!std::isfinite(v.wheel_delta)||
                !std::isfinite(v.motor_torque)||!std::isfinite(v.efficiency)||
                ((v.flags&MSL_MECH_PLANETARY)&&(v.sun_teeth<=0||v.ring_teeth<=0)))return MSL_INVALID;
            for(int32_t p:{v.parent,v.ring})
                if(p < -1 || (p>=0 && (size_t(p)>=n||uint32_t(p)==i)))return MSL_INVALID;
        }
        auto key=[&](size_t i){return std::array<int32_t,2>{nodes[i].parent,nodes[i].ring};};
        if(!ctx->mechanical.matches(n,n,key)){
            std::vector<uint32_t> parent(n),degree(n,0);
            std::iota(parent.begin(),parent.end(),0u);
            auto root=[&](uint32_t i){while(parent[i]!=i){parent[i]=parent[parent[i]];i=parent[i];}return i;};
            std::vector<std::vector<uint32_t>> children(n);
            for(uint32_t i=0;i<n;++i)for(int32_t p:{nodes[i].parent,nodes[i].ring}){
                if(p<0)continue;
                children[size_t(p)].push_back(i);++degree[i];
                auto a=root(i),b=root(uint32_t(p));if(a!=b)parent[b]=a;
            }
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
            ctx->mechanical.store(n,n,key,std::move(islands));++ctx->rebuilds;
        }
        const auto& islands=ctx->mechanical.groups;
        auto& result=ctx->mechanical_result;
        result.assign(n,msl_mech_result{});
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
                if((v.flags&MSL_MECH_RATCHET_FORWARD)&&speed<0) speed=0;
                if((v.flags&MSL_MECH_RATCHET_REVERSE)&&speed>0) speed=0;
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
        },n<512?std::max(size_t(1),islands.size()):size_t(4));
        for(const auto& r:result)
            if(!std::isfinite(r.rpm)||!std::isfinite(r.torque)||!std::isfinite(r.sun_rpm)||!std::isfinite(r.ring_rpm))return MSL_INVALID;
        if(n)std::copy(result.begin(),result.end(),out);
        return MSL_OK;
    }catch(...){return MSL_ERROR;}
}

namespace {
struct Islands {
    std::vector<uint32_t> parent;
    explicit Islands(size_t n):parent(n){std::iota(parent.begin(),parent.end(),0u);}
    uint32_t root(uint32_t i){while(parent[i]!=i){parent[i]=parent[parent[i]];i=parent[i];}return i;}
    void join(uint32_t a,uint32_t b){a=root(a);b=root(b);if(a!=b)parent[b]=a;}
    std::vector<std::vector<uint32_t>> groups(){
        std::vector<std::vector<uint32_t>> out;
        std::vector<int> index(parent.size(),-1);
        for(uint32_t i=0;i<parent.size();++i){
            auto r=root(i);if(index[r]<0){index[r]=int(out.size());out.emplace_back();}
            out[size_t(index[r])].push_back(i);
        }return out;
    }
};
bool finite_values(const double* p,size_t n){for(size_t i=0;i<n;++i)if(!std::isfinite(p[i]))return false;return true;}
}
int msl_circuit_step(msl_context* ctx,const double* initial,size_t n,
    const int32_t* ep,const double* models,size_t m,double* out,size_t cap){
    if(!ctx||n>65536||m>262144||cap<n+2*m||(n&&!initial)||(m&&(!ep||!models))||((n||m)&&!out))return MSL_INVALID;
    try{
        std::lock_guard lock(ctx->api);
        if(!finite_values(initial,n)||!finite_values(models,m*5))return MSL_INVALID;
        for(size_t e=0;e<m;++e){
            int p=ep[2*e],q=ep[2*e+1];
            if(p < -1 || q < -1 || p>=int(n)||q>=int(n)||models[5*e]<0||models[5*e+2]<0)return MSL_INVALID;
        }
        auto key=[&](size_t i){return std::array<int32_t,2>{ep[i*2],ep[i*2+1]};};
        if(!ctx->circuit.matches(n,m,key)){
            Islands graph(n);
            for(size_t e=0;e<m;++e){int p=ep[e*2],q=ep[e*2+1];if(p>=0&&q>=0)graph.join(uint32_t(p),uint32_t(q));}
            ctx->circuit.store(n,m,key,graph.groups());++ctx->rebuilds;
        }
        const auto& groups=ctx->circuit.groups;
        std::vector<std::vector<size_t>> edges(groups.size());
        std::vector<int> group(n,-1),local(n,-1);
        for(size_t k=0;k<groups.size();++k)
            for(size_t i=0;i<groups[k].size();++i){group[groups[k][i]]=int(k);local[groups[k][i]]=int(i);}
        std::vector<double> result(n+2*m,0.);
        for(size_t e=0;e<m;++e){
            int p=ep[2*e],q=ep[2*e+1];
            if(p>=0||q>=0)edges[size_t(group[p>=0?p:q])].push_back(e);
            else {const double* model=models+5*e;int off=0.>model[4]?2:0;result[n+2*e]=model[off];result[n+2*e+1]=model[off+1];}
        }
        size_t work=6*m;
        for(const auto& island:groups){size_t size=island.size();work+=size>128?size*64:6*size*size*size;}
        std::vector<uint8_t> solved(groups.size(),1);
        ctx->pool.run(groups.size(),[&](size_t k){
            size_t count=groups[k].size();
            const bool sparse=count>128;
            std::vector<double> x(count),rhs(count),matrix(sparse?0:count*count);
            struct Edge{int a,b;size_t id;};
            std::vector<Edge> sparse_edges;
            std::vector<double> diagonal,r,z,direction,ap;
            if(sparse){
                sparse_edges.reserve(edges[k].size());
                for(auto e:edges[k]){int a=ep[2*e],b=ep[2*e+1];sparse_edges.push_back({a<0?-1:local[a],b<0?-1:local[b],e});}
                diagonal.resize(count);r.resize(count);z.resize(count);direction.resize(count);ap.resize(count);
            }
            for(size_t i=0;i<count;++i)x[i]=initial[groups[k][i]];
            for(int iteration=0;iteration<6;++iteration){
                std::fill(rhs.begin(),rhs.end(),0.);
                if(sparse){
                    // Conductance matrix is a grounded graph Laplacian with
                    // positive diagonal regularization. No dense N*N allocation.
                    constexpr double ridge=1e-8;
                    std::fill(diagonal.begin(),diagonal.end(),ridge);
                    bool nonlinear=false;
                    for(auto e:sparse_edges){
                        int a=e.a,b=e.b;const double* model=models+5*e.id;
                        double guess=(a<0?0:x[a])-(b<0?0:x[b]);int off=guess>model[4]?2:0;
                        double g=model[off],emf=model[off+1];
                        result[n+2*e.id]=g;result[n+2*e.id+1]=emf;
                        nonlinear=nonlinear||model[0]!=model[2]||model[1]!=model[3];
                        if(a==b)continue;
                        if(a>=0){diagonal[a]+=g;rhs[a]+=g*emf;}
                        if(b>=0){diagonal[b]+=g;rhs[b]-=g*emf;}
                    }
                    auto multiply=[&](const std::vector<double>& input,std::vector<double>& output){
                        for(size_t i=0;i<count;++i)output[i]=ridge*input[i];
                        for(auto e:sparse_edges){if(e.a==e.b)continue;double current=result[n+2*e.id]*((e.a<0?0:input[e.a])-(e.b<0?0:input[e.b]));if(e.a>=0)output[e.a]+=current;if(e.b>=0)output[e.b]-=current;}
                    };
                    auto dot=[](const std::vector<double>& a,const std::vector<double>& b){return std::inner_product(a.begin(),a.end(),b.begin(),0.);};
                    multiply(x,ap);for(size_t i=0;i<count;++i){r[i]=rhs[i]-ap[i];z[i]=r[i]/diagonal[i];direction[i]=z[i];}
                    const double target=1e-18*std::max(1.,dot(rhs,rhs));
                    double rz=dot(r,z);
                    bool converged=dot(r,r)<=target;
                    const size_t budget=std::min<size_t>(4096,4*count+32);
                    for(size_t iter=0;!converged&&iter<budget;++iter){
                        multiply(direction,ap);double denom=dot(direction,ap);
                        if(!std::isfinite(denom)||!std::isfinite(rz)||denom<=0||rz<=0)break;
                        double alpha=rz/denom;
                        for(size_t i=0;i<count;++i){x[i]+=alpha*direction[i];r[i]-=alpha*ap[i];}
                        if(dot(r,r)<=target||(iter+1)%64==0){
                            // Recheck the true residual; restart only if drift
                            // would otherwise report a false convergence.
                            multiply(x,ap);for(size_t i=0;i<count;++i)r[i]=rhs[i]-ap[i];
                            if(dot(r,r)<=target){converged=true;break;}
                            for(size_t i=0;i<count;++i){z[i]=r[i]/diagonal[i];direction[i]=z[i];}
                            rz=dot(r,z);continue;
                        }
                        for(size_t i=0;i<count;++i)z[i]=r[i]/diagonal[i];
                        double next=dot(r,z),beta=next/rz;
                        for(size_t i=0;i<count;++i)direction[i]=z[i]+beta*direction[i];rz=next;
                    }
                    if(!converged||!finite_values(x.data(),x.size())){solved[k]=0;return;}
                    if(!nonlinear)break;
                    continue;
                }
                std::fill(matrix.begin(),matrix.end(),0.);
                for(size_t i=0;i<count;++i)matrix[i*count+i]=1e-8;
                for(auto e:edges[k]){
                    int p=ep[e*2],q=ep[e*2+1];
                    p=p>=0?local[p]:-1;q=q>=0?local[q]:-1;
                    double guess=(p>=0?x[p]:0.)-(q>=0?x[q]:0.);
                    const double* model=models+5*e;int off=guess>model[4]?2:0;
                    double g=model[off],emf=model[off+1];
                    result[n+2*e]=g;result[n+2*e+1]=emf;
                    if(p==q)continue;
                    if(p>=0){matrix[p*count+p]+=g;rhs[p]+=g*emf;}
                    if(q>=0){matrix[q*count+q]+=g;rhs[q]-=g*emf;}
                    if(p>=0&&q>=0){matrix[p*count+q]-=g;matrix[q*count+p]-=g;}
                }
                for(size_t i=0;i<count;++i){
                    size_t best=i;
                    for(size_t j=i+1;j<count;++j)if(std::abs(matrix[j*count+i])>std::abs(matrix[best*count+i]))best=j;
                    if(best!=i){for(size_t j=0;j<count;++j)std::swap(matrix[i*count+j],matrix[best*count+j]);std::swap(rhs[i],rhs[best]);}
                    double pivot=matrix[i*count+i];if(std::abs(pivot)<1e-14)continue;
                    for(size_t j=i+1;j<count;++j){
                        double factor=matrix[j*count+i]/pivot;if(std::abs(factor)<1e-15)continue;
                        for(size_t l=i;l<count;++l)matrix[j*count+l]-=factor*matrix[i*count+l];
                        rhs[j]-=factor*rhs[i];
                    }
                }
                for(size_t i=count;i-->0;){
                    double v=rhs[i];for(size_t j=i+1;j<count;++j)v-=matrix[i*count+j]*x[j];
                    x[i]=std::abs(matrix[i*count+i])>1e-14?v/matrix[i*count+i]:0.;
                }
            }
            for(size_t i=0;i<count;++i)result[groups[k][i]]=x[i];
        },work<8000?std::max(size_t(1),groups.size()):size_t(1),2);
        if(std::any_of(solved.begin(),solved.end(),[](uint8_t ok){return !ok;}))return MSL_ERROR;
        if(!finite_values(result.data(),result.size()))return MSL_INVALID;
        if(!result.empty())std::copy(result.begin(),result.end(),out);
        return MSL_OK;
    }catch(...){return MSL_ERROR;}
}

int msl_fluid_step(msl_context* ctx,const int32_t* ix,const double* v,size_t n,double dt,double* out,size_t cap){
    if(!ctx||n>size_t(INT32_MAX)||n>SIZE_MAX/10||cap<n*3||(n&&(!ix||!v||!out))||!std::isfinite(dt)||dt<0||dt>1)return MSL_INVALID;
    try{
        std::lock_guard lock(ctx->api);
        if(!finite_values(v,n*10))return MSL_INVALID;
        for(size_t i=0;i<n;++i){
            int p=ix[3*i],kind=ix[3*i+1],flags=ix[3*i+2];
            const double* a=v+10*i;
            if(p < -1||p>=int(n)||p==int(i)||kind<0||kind>7||flags<0||flags>7||
               a[0]<0||a[1]<0||a[3]<0||a[4]<0||a[8]<0||a[9]<0)return MSL_INVALID;
        }
        auto key=[&](size_t i){return std::array<int32_t,2>{ix[i*3],-1};};
        if(!ctx->fluid.matches(n,n,key)){
            Islands graph(n);
            for(uint32_t i=0;i<n;++i){int p=ix[3*i];
                if(p>=0){if(graph.root(i)==graph.root(uint32_t(p)))return MSL_INVALID;graph.join(i,uint32_t(p));}
            }
            ctx->fluid.store(n,n,key,graph.groups());++ctx->rebuilds;
        }
        const auto& groups=ctx->fluid.groups;
        std::vector<double> result(n*3),consumption(n,0.);
        std::vector<int> demand(n,0),memo_valid(n,0),consumed(n,0);
        // Godot Vector2 stores float values even though the surrounding scalar math is double.
        using State=std::array<float,2>;
        std::vector<State> memo(n);
        for(size_t i=0;i<n;++i){result[3*i]=v[10*i+2];result[3*i+1]=v[10*i];result[3*i+2]=v[10*i+7];}
        auto parent=[&](int i){return ix[3*i];};
        auto kind=[&](int i){return ix[3*i+1];};
        auto flags=[&](int i){return ix[3*i+2];};
        auto source=[&](int i){while(i>=0){int k=kind(i);if(k==1||k==2||k==3)return i;i=parent(i);}return -1;};
        ctx->pool.run(groups.size(),[&](size_t g){
            auto supply=[&](auto&& self,int i)->State{
                if(memo_valid[i])return memo[i];
                int p=parent(i);State upstream=p>=0?self(self,p):State{};
                const double* a=v+10*i;State s{};
                if(flags(i)&1){
                    double command=std::clamp(std::abs(a[6])*a[5],0.,1.);
                    switch(kind(i)){
                    case 0:if(result[3*i+1]>.001)s={.01f,float(a[4])};break;
                    case 1:if(p>=0&&kind(p)==0&&upstream[1]>0&&a[5]>0)s={float(a[3]*command),float(std::min(a[4],double(upstream[1]))*command)};break;
                    case 2:s={float(a[3]*command),float(a[4]*command)};break;
                    case 3:s={float(result[3*i]),result[3*i]>.001?float(a[4]):0.f};break;
                    case 4:{double opening=std::clamp(std::abs(a[6]),0.,1.);s={float(upstream[0]*opening),float(std::min(double(upstream[1]),a[4])*opening)};break;}
                    default:s=upstream;break;
                    }
                }memo[i]=s;memo_valid[i]=1;return s;
            };
            for(auto i:groups[g]){
                const double* a=v+10*i;int p=parent(int(i));
                if(kind(i)==3){
                    if(p>=0&&(flags(i)&1)){
                        State s=supply(supply,p);
                        if(s[0]>result[3*i])result[3*i+1]=std::min(a[1],result[3*i+1]+s[1]*dt);
                        result[3*i]=a[3]*result[3*i+1]/std::max(a[1],.001);
                    }memo_valid[i]=0;
                }
            }
            for(auto i:groups[g]){
                memo_valid[i]=0;
                if(flags(i)&2){int r=source(int(i));if(r>=0)++demand[r];}
            }
            for(auto i:groups[g]){
                const double* a=v+10*i;State s=supply(supply,int(i));result[3*i]=s[0];
                if((kind(i)==5||kind(i)==6)&&(flags(i)&4)){
                    int r=source(int(i));double flow=double(s[1])/(r>=0?std::max(1,demand[r]):1);
                    double old=a[7],target=(s[0]>.01&&a[6]>0)?a[8]:0.;
                    double rate=s[0]>.01?flow*.001/std::max(a[9],.0001):.35;
                    result[3*i+2]=old+std::clamp(target-old,-rate*dt,rate*dt);
                    if(r>=0){consumed[r]=1;consumption[r]+=std::abs(result[3*i+2]-old)*a[9]*1000.;}
                }
            }
            for(auto i:groups[g])if(kind(i)==3&&consumed[i]){
                const double* a=v+10*i;
                result[3*i+1]=std::max(0.,result[3*i+1]-consumption[i]);
                result[3*i]=a[3]*result[3*i+1]/std::max(a[1],.001);
            }
        },n<512?std::max(size_t(1),groups.size()):size_t(4));
        if(!finite_values(result.data(),result.size()))return MSL_INVALID;
        if(n)std::copy(result.begin(),result.end(),out);
        return MSL_OK;
    }catch(...){return MSL_ERROR;}
}

int msl_underground_step(msl_context* ctx,const double* volumes,size_t n,
    const int32_t* neighbors,const int32_t* wet,size_t nw,const int32_t* gravity,size_t ng,
    int mode,double dt,double* out,size_t cap){
    if(!ctx||n>4096||nw>n||ng>n||cap<2*n||(n&&(!volumes||!neighbors||!out))||
       (nw&&!wet)||(ng&&!gravity)||(mode!=0&&mode!=1)||!std::isfinite(dt)||dt<0||dt>1||
       (mode==1?ng!=nw:ng!=0))return MSL_INVALID;
    try{
        std::lock_guard lock(ctx->api);
        const double capacity=mode==0?14.:8.;
        const size_t stride=mode==0?2:5;
        std::vector<double> result(n);
        std::list<uint32_t> order;
        std::vector<std::list<uint32_t>::iterator> pos(n,order.end());
        for(size_t i=0;i<n;++i){
            double v=volumes[i];if(!std::isfinite(v)||v<0||v>capacity)return MSL_INVALID;
            result[i]=v;
            for(size_t j=0;j<stride;++j){
                int p=neighbors[i*stride+j];if(p < -1||p>=int(n)||p==int(i))return MSL_INVALID;
            }
        }
        for(size_t j=0;j<nw;++j){
            int i=wet[j];if(i<0||i>=int(n)||result[i]<=0||pos[i]!=order.end())return MSL_INVALID;
            pos[i]=order.insert(order.end(),uint32_t(i));
        }
        for(size_t i=0;i<n;++i)if((result[i]>0)!=(pos[i]!=order.end()))return MSL_INVALID;
        if(mode==1){
            std::vector<uint8_t> seen(n,0);
            for(size_t j=0;j<ng;++j){
                int i=gravity[j];if(i<0||i>=int(n)||pos[i]==order.end()||seen[i])return MSL_INVALID;
                seen[i]=1;
            }
        }
        auto put=[&](uint32_t i,double v){
            result[i]=v;
            if(v<=0){
                if(pos[i]!=order.end()){order.erase(pos[i]);pos[i]=order.end();}
            }else if(pos[i]==order.end())pos[i]=order.insert(order.end(),i);
        };
        auto move=[&](uint32_t a,uint32_t b,double request){
            double moved=std::min(std::max(0.,request),std::min(result[a],capacity-result[b]));
            if(moved>0){put(a,result[a]-moved);put(b,result[b]+moved);}
        };
        // These ordered relaxation passes deliberately remain serial. Parallel
        // writes into adjacent cells would alter propagation and sparse ordering.
        ctx->pool.run(1,[&](size_t){
            if(mode==0){
                const double factor=std::min(.25,dt*.65);
                for(uint32_t i=0;i<n;++i)for(size_t j=0;j<2;++j){
                    int b=neighbors[i*2+j];if(b<0)continue;
                    double moved=(result[i]-result[b])*factor;
                    if(moved>0)moved=std::min(moved,std::min(result[i],capacity-result[b]));
                    else moved=-std::min(-moved,std::min(result[b],capacity-result[i]));
                    if(std::abs(moved)>1e-9){put(i,result[i]-moved);put(uint32_t(b),result[b]+moved);}
                }
            }else{
                for(size_t j=0;j<ng;++j){
                    uint32_t i=uint32_t(gravity[j]);int b=neighbors[i*5];
                    if(b>=0)move(i,uint32_t(b),dt*8.);
                }
                std::vector<uint32_t> active(order.begin(),order.end());
                for(auto i:active)for(size_t j=1;j<5;++j){
                    int b=neighbors[i*5+j];
                    if(b>=0&&result[i]>result[b])move(i,uint32_t(b),(result[i]-result[b])*std::min(.5,dt*.65));
                }
            }
        });
        if(!finite_values(result.data(),result.size()))return MSL_INVALID;
        if(n){
            std::copy(result.begin(),result.end(),out);
            std::fill(out+n,out+2*n,-1.);
            size_t j=n;for(auto i:order)out[j++]=double(i);
        }
        return MSL_OK;
    }catch(...){return MSL_ERROR;}
}
