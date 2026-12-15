#include "msl/core.h"
#include <cmath>
#include <cstring>
#include <iostream>
#include <vector>
#define CHECK(x) do { if(!(x)){std::cerr<<"FALHA: "<<#x<<" linha "<<__LINE__<<'\n';return 1;} }while(0)
int main(){
    CHECK(msl_abi_version()==1);
    CHECK(msl_recommended_workers(8,1,0)==3);
    CHECK(msl_recommended_workers(8,1,3)==6);
    CHECK(msl_recommended_workers(16,0,3)==12);
    CHECK(msl_recommended_workers(1,1,0)==1);
    auto a=msl_create(1),b=msl_create(4); CHECK(a&&b&&msl_workers(b)==4);
    std::vector<msl_sector> keys;
    for(int x=-192;x<192;x+=24) for(int z=-192;z<192;z+=24) keys.push_back({x,z});
    std::vector<msl_vertex> s(keys.size()*MSL_SECTOR_VERTICES),p(s.size());
    std::vector<uint32_t> sc(keys.size()),pc(sc.size());
    msl_edit e{0,0,-3};
    CHECK(msl_terrain_batch(a,keys.data(),keys.size(),&e,1,s.data(),s.size(),sc.data(),sc.size())==MSL_OK);
    for(int iteration=0;iteration<8;++iteration){
        CHECK(msl_terrain_batch(b,keys.data(),keys.size(),&e,1,p.data(),p.size(),pc.data(),pc.size())==MSL_OK);
        CHECK(sc==pc);
        for(size_t i=0;i<keys.size();++i)
            CHECK(std::memcmp(s.data()+i*MSL_SECTOR_VERTICES,p.data()+i*MSL_SECTOR_VERTICES,sc[i]*sizeof(msl_vertex))==0);
    }
    bool edited=false,empty=false;
    for(size_t i=0;i<keys.size();++i){
        if(keys[i].x==24&&keys[i].z==24){CHECK(sc[i]==0);empty=true;}
        for(size_t j=0;j<sc[i];++j){
            auto v=s[i*MSL_SECTOR_VERTICES+j];
            CHECK(std::isfinite(v.y)&&v.ny>0);
            CHECK(std::abs(v.nx*v.nx+v.ny*v.ny+v.nz*v.nz-1)<1e-5);
            if(v.x==0&&v.z==0){CHECK(std::abs(v.y+3)<1e-5);edited=true;}
        }
    }
    CHECK(edited&&empty);
    CHECK(std::abs(msl_height_at(-27,0)+2.5)<1e-9);
    CHECK(msl_terrain_batch(b,keys.data(),keys.size(),&e,1,p.data(),1,pc.data(),pc.size())==MSL_INVALID);
    msl_edit dup[]={e,e};
    CHECK(msl_terrain_batch(b,keys.data(),keys.size(),dup,2,p.data(),p.size(),pc.data(),pc.size())==MSL_INVALID);
    msl_sector bad{1,0};
    CHECK(msl_terrain_batch(b,&bad,1,nullptr,0,p.data(),p.size(),pc.data(),pc.size())==MSL_INVALID);
    msl_destroy(a);msl_destroy(b);
    std::cout<<"TEST RESULT: PASS\n";
}
