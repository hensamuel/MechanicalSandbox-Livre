#include "msl/workshop.hpp"
#include <cmath>
#include <iostream>
using namespace msl::app;
#define CHECK(x) do{if(!(x)){std::cerr<<"FAIL "<<__LINE__<<" "<<#x<<'\n';return 1;}}while(0)
int main(){
    Workshop w(3);std::array<double,8> controls{};controls[0]=1;
    int b=w.add("battery",{0,1,0}),m=w.add("motor",{2,1,0}),g=w.add("gear",{4,1,0}),g2=w.add("gear",{5,1,0});
    CHECK(b&&m&&g&&g2);w.find(g2)->teeth=24;
    CHECK(w.connect(b,m,"wire").empty());CHECK(w.connect(m,g,"shaft").empty());CHECK(w.connect(g,g2,"gear").empty());
    CHECK(!w.connect(g2,g,"gear").empty());
    CHECK(w.step(1./60,controls));CHECK(std::abs(w.find(m)->rpm-120)<1e-8);CHECK(std::abs(w.find(g2)->rpm+60)<1e-8);CHECK(w.find(b)->charge<24000);
    auto save=w.state();auto bad=save;bad.parts[0].id=m;CHECK(!w.replace(bad).empty());CHECK(w.state().parts.size()==4);
    w.erase(g);CHECK(w.state().links.size()==1);CHECK(w.replace(save).empty());CHECK(w.state().parts.size()==4);
    w.clear();b=w.add("battery",{});int r=w.add("resistor",{}),l=w.add("lamp",{}),pos=w.add("circuit_node",{}),mid=w.add("circuit_node",{}),neg=w.add("ground",{});
    for(auto c:std::vector<Link>{{b,pos,"terminal_p"},{b,neg,"terminal_n"},{r,pos,"terminal_p"},{r,mid,"terminal_n"},{l,mid,"terminal_p"},{l,neg,"terminal_n"}})CHECK(w.connect(c.a,c.b,c.kind).empty());
    CHECK(w.step(.016,controls));CHECK(std::abs(w.find(l)->amps-12./8.1)<.0001);
    w.clear();b=w.add("battery",{});int res=w.add("reservoir",{}),pump=w.add("pump",{}),valve=w.add("valve",{}),c=w.add("hydraulic",{}),block=w.add("block",{0,1,0});
    CHECK(w.connect(b,pump,"wire").empty());CHECK(w.connect(res,pump,"hose").empty());CHECK(w.connect(pump,valve,"hose").empty());CHECK(w.connect(valve,c,"hose").empty());CHECK(w.connect(c,block,"fluid_actuator").empty());
    CHECK(w.step(.016,controls));CHECK(w.find(c)->pressure>0&&w.find(c)->extension>0);CHECK(w.find(res)->fluid_volume==2);
    CHECK(std::abs(evaluate("a b + 2 /",{.4,.8},0).value-.6)<1e-9);
    CHECK(!evaluate("a +",{1},0).error.empty());
    w.clear();b=w.add("battery",{});m=w.add("motor",{});int lever=w.add("lever",{}),ctrl=w.add("controller",{}),display=w.add("display",{});
    w.find(lever)->channel=1;w.find(ctrl)->program="a .5 *";
    CHECK(w.connect(b,m,"wire").empty());CHECK(w.connect(lever,ctrl,"signal").empty());CHECK(w.connect(ctrl,m,"signal").empty());CHECK(w.connect(m,display,"signal").empty());
    CHECK(!w.connect(ctrl,ctrl,"signal").empty());
    controls[0]=.8;CHECK(w.step(.016,controls));CHECK(std::abs(w.find(m)->rpm-48)<1e-8);CHECK(std::abs(w.find(display)->sensor_value-48)<1e-8);
    controls[0]=0;CHECK(w.step(.016,controls));CHECK(w.find(m)->rpm==0&&w.find(m)->live_input==0);
    std::cout<<"WORKSHOP CORE PASS\n";
}
