#include "msl/core.h"
#include <algorithm>
#include <chrono>
#include <iostream>
#include <thread>
#include <vector>
int main(){
    std::vector<msl_sector> keys;
    for(int x=-192;x<192;x+=24) for(int z=-192;z<192;z+=24) keys.push_back({x,z});
    std::vector<msl_vertex> v(keys.size()*MSL_SECTOR_VERTICES);
    std::vector<uint32_t> counts(keys.size());
    std::cout<<"workers,mediana_ms,p95_ms,vertices,participantes_max\n";
    unsigned available=std::max(1u,std::thread::hardware_concurrency());
    for(unsigned workers: {1u,2u,3u,6u,8u,12u}){
        if(workers>available) continue;
        auto c=msl_create(workers); if(!c)return 1;
        std::vector<double> ms;
        uint32_t participants=0;
        for(int i=0;i<24;++i){
            auto start=std::chrono::steady_clock::now();
            if(msl_terrain_batch(c,keys.data(),keys.size(),nullptr,0,v.data(),v.size(),counts.data(),counts.size())!=MSL_OK)return 2;
            auto elapsed=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
            if(i>=4) {ms.push_back(elapsed);participants=std::max(participants,msl_last_participants(c));}
        }
        std::sort(ms.begin(),ms.end());uint64_t vertices=0;
        for(auto n:counts)vertices+=n;
        std::cout<<workers<<','<<(ms[9]+ms[10])/2<<','<<ms[18]<<','<<vertices<<','<<participants<<'\n';
        msl_destroy(c);
    }
}
