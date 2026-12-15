#include "msl/workshop.hpp"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <iostream>
#include <thread>
#include <string>
using namespace msl::app;
using Clock=std::chrono::steady_clock;
bool run(size_t count,unsigned workers,int ticks,bool stress){
 Workshop w(workers);auto& s=w.runtime();s.terrain.mode=4;s.terrain.wide=true;s.terrain.water.enabled=true;std::array<double,8> controls{};controls.fill(.7);
 for(size_t i=0;i<count;i+=5){
  int b=w.add("battery",{double(i),2,0});if(!b)return false;w.find(b)->charge=w.find(b)->capacity=1000000;
  if(i+1>=count)break;int m=w.add("motor",{double(i),2,1});if(!w.connect(b,m,"wire").empty())return false;
  if(i+2>=count)break;int g=w.add("gear",{double(i),2,2});if(!w.connect(m,g,"shaft").empty())return false;
  if(i+3>=count)break;int q=w.add("wheel",{double(i),2,3});if(!w.connect(g,q,"shaft").empty())return false;
  if(i+4>=count)break;int lamp=w.add("lamp",{double(i),2,4});if(!w.connect(b,lamp,"wire").empty())return false;
 }
 if(w.state().parts.size()!=count)return false;
 add_water(s.terrain,1,0,1,8);
 std::vector<double> samples;samples.reserve(ticks);unsigned participants=0;double peak=0;auto start=Clock::now();
 for(int i=0;i<ticks+60;++i){auto t=Clock::now();if(!w.step(1./60,controls))return false;w.report_loads();if(i%6==0&&!w.water_step(.1))return false;double ms=std::chrono::duration<double,std::milli>(Clock::now()-t).count();if(i>=60){samples.push_back(ms);peak=std::max(peak,ms);participants=std::max(participants,w.step_participants());}
  if(i%60==0){for(auto& p:w.state().parts)if(!std::isfinite(p.rpm)||!std::isfinite(p.charge)||p.charge<0)return false;}
 }
 if(w.topology_rebuilds()!=1||!Workshop::validate(w.state()).empty())return false;
 std::sort(samples.begin(),samples.end());auto pick=[&](double q){return samples[size_t((samples.size()-1)*q)];};
 std::cout<<count<<','<<workers<<','<<ticks<<','<<pick(.5)<<','<<pick(.95)<<','<<pick(.99)<<','<<peak<<','<<participants<<','<<w.topology_rebuilds()<<','<<std::chrono::duration<double>(Clock::now()-start).count()<<'\n';return true;
}
int main(int argc,char** argv){bool stress=argc>1&&std::string(argv[1])=="--stress";int ticks=stress&&argc>2?std::clamp(std::stoi(argv[2]),60,216000):600;
 std::cout<<"pecas,workers,ticks,mediana_ms,p95_ms,p99_ms,max_ms,participantes,reconstrucoes,tempo_real_s\n";unsigned available=std::max(1u,std::thread::hardware_concurrency());if(stress)return run(250,std::min(4u,available),ticks,true)?0:1;
 for(size_t n:{25,50,100,150,180,250})for(unsigned w:{1u,2u,4u,8u,16u})if(w<=available&&!run(n,w,ticks,false))return 1;return 0;
}
