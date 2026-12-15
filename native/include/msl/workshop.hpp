#pragma once
#include "msl/core.h"
#include <array>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>
#include <memory>

namespace msl::app {
struct Vec3 { double x=0,y=0,z=0; };
struct PartSpec { const char* kind; const char* name; Vec3 size; double mass; uint32_t color; bool rotor; };
const std::vector<PartSpec>& catalog();
const PartSpec* spec(std::string_view kind);
struct Part {
    int id=0;
    std::string kind;
    Vec3 position,rotation,dimensions{1,1,1};
    double mass=1,scale=1,target_rpm=120,torque_limit=60,efficiency=.95,gear_ratio=1;
    double voltage=12,charge=24000,capacity=24000,resistance=4,internal_resistance=.1,capacitance=.2,cap_voltage=0;
    double current_limit=5,thrust=30,pressure_limit=600,flow_limit=.12,fluid_volume=2,fluid_capacity=2,stroke=.7,area=.001,extension=0;
    double rpm=0,torque=0,power=0,amps=0,measured_voltage=0,node_voltage=0,pressure=0,phase=0;
    int teeth=12,sun_teeth=12,ring_teeth=24,channel=0;
    double diff_bias=0;
    bool enabled=true,anchored=true,air=false;
};
struct Link { int a=0,b=0; std::string kind; double length=1; };
struct State {
    std::vector<Part> parts;
    std::vector<Link> links;
    double gravity=9.8;
};
class Workshop {
    std::unique_ptr<msl_context,decltype(&msl_destroy)> ctx_;
    State state_;
    int next_id_=1;
    std::vector<msl_mech_node> mechanical_;
    std::vector<msl_mech_result> mechanical_out_;
public:
    static constexpr size_t max_parts=180,max_links=4096;
    explicit Workshop(unsigned workers=1);
    Workshop(const Workshop&)=delete;
    Workshop& operator=(const Workshop&)=delete;
    const State& state() const{return state_;}
    State& runtime(){return state_;}
    Part* find(int id);
    const Part* find(int id) const;
    int add(std::string_view kind,Vec3 position);
    bool erase(int id);
    std::string connect(int a,int b,std::string_view kind,double length=1);
    static std::string validate(const State&);
    std::string replace(State next);
    void clear();
    bool step(double dt,const std::array<double,8>& channels);
    unsigned participants() const{return msl_last_participants(ctx_.get());}
};
}
