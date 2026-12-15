
#include "msl/core.h"
#include <algorithm>
#include <chrono>
#include <iostream>
#include <thread>
#include <vector>
using Clock=std::chrono::steady_clock;
template<class F> bool bench(const char* name,unsigned workers,msl_context* ctx,F run){
    std::vector<double> samples;uint32_t participants=0;
    for(int i=0;i<220;++i){
        auto start=Clock::now();
        if(run()!=MSL_OK)return false;
        double us=std::chrono::duration<double,std::micro>(Clock::now()-start).count();
        if(i>=20){samples.push_back(us);participants=std::max(participants,msl_last_participants(ctx));}
    }
    std::sort(samples.begin(),samples.end());
    std::cout<<name<<','<<workers<<','<<(samples[99]+samples[100])*.5<<','<<samples[189]<<','<<participants<<','<<msl_topology_rebuilds(ctx)<<'\n';
    return true;
}
int main(){
    std::vector<msl_mech_node> mech;
    for(int i=0;i<180;++i)mech.push_back({i%6?i-1:-1,-1,0,i%6?0u:1u,1,i%6?0.:120.,1.,0.,12.,24.,0.,0.,60.,.95});
    std::vector<msl_mech_result> mo(mech.size());
    std::vector<double> initial(32,0),models;
    std::vector<int32_t> ep;
    for(int i=0;i<32;++i){
        ep.insert(ep.end(),{i,-1,i,-1});models.insert(models.end(),{10,12,10,12,0,.1,0,.1,0,0});
    }
    std::vector<double> co(initial.size()+ep.size());
    std::vector<int32_t> fi;std::vector<double> fv;
    for(int i=0;i<180;++i){
        int k=i%4;fi.insert(fi.end(),{k?i-1:-1,k==0?0:k==1?1:k==2?4:5,k==3?7:1});
        fv.insert(fv.end(),{10,10,0,100,4,1,1,0,1,.01});
    }
    std::vector<double> fo(fi.size());
    auto large_mech=mech;
    for(int k=1;k<10;++k)for(auto node:mech){if(node.parent>=0)node.parent+=180*k;large_mech.push_back(node);}
    std::vector<msl_mech_result> lmo(large_mech.size());
    auto large_fi=fi;auto large_fv=fv;
    for(int k=1;k<10;++k){for(size_t i=0;i<fi.size()/3;++i){int p=fi[i*3];large_fi.insert(large_fi.end(),{p>=0?p+180*k:p,fi[i*3+1],fi[i*3+2]});}large_fv.insert(large_fv.end(),fv.begin(),fv.end());}
    std::vector<double> lfo(large_fi.size());
    auto dense_ep=ep;auto dense_models=models;
    for(int i=0;i<32;++i)if(i%8){dense_ep.insert(dense_ep.end(),{i-1,i});dense_models.insert(dense_models.end(),{.1,0,.1,0,0});}
    std::vector<double> dco(initial.size()+dense_ep.size());
    std::cout<<"solver,workers,mediana_us,p95_us,participantes_max,reconstrucoes_acumuladas\n";
    unsigned available=std::max(1u,std::thread::hardware_concurrency());
    for(unsigned w:{1u,2u,3u,6u,8u,12u,16u}){
        if(w>available)continue;
        auto* c=msl_create(w);if(!c)return 1;
        bool ok=bench("mechanical_180",w,c,[&]{return msl_mechanical_step(c,mech.data(),mech.size(),mo.data(),mo.size());})
          &&bench("circuit_32",w,c,[&]{return msl_circuit_step(c,initial.data(),initial.size(),ep.data(),models.data(),ep.size()/2,co.data(),co.size());})
          &&bench("fluid_180",w,c,[&]{return msl_fluid_step(c,fi.data(),fv.data(),fi.size()/3,.0166667,fo.data(),fo.size());})
          &&bench("mechanical_1800",w,c,[&]{return msl_mechanical_step(c,large_mech.data(),large_mech.size(),lmo.data(),lmo.size());})
          &&bench("circuit_dense_32",w,c,[&]{return msl_circuit_step(c,initial.data(),initial.size(),dense_ep.data(),dense_models.data(),dense_ep.size()/2,dco.data(),dco.size());})
          &&bench("fluid_1800",w,c,[&]{return msl_fluid_step(c,large_fi.data(),large_fv.data(),large_fi.size()/3,.0166667,lfo.data(),lfo.size());});
        msl_destroy(c);if(!ok)return 2;
    }
}
