#pragma once
#include "msl/workshop.hpp"
#include <algorithm>
#include <cmath>
namespace msl::app::detail {
inline bool one(std::string_view s,std::initializer_list<std::string_view> list){return std::find(list.begin(),list.end(),s)!=list.end();}
inline bool drive(std::string_view s){return one(s,{"shaft","gear","belt","cross_belt","chain","planet_ring","diff_left","diff_right","bevel_drive","worm_drive"});}
inline bool stored_supply(std::string_view s){return one(s,{"battery","regulated_supply","solar_panel","wind_turbine","dc_converter","ac_inverter"});}
inline bool source(std::string_view s){return one(s,{"battery","regulated_supply","solar_panel","wind_turbine","dc_converter","ac_inverter","generator","switch","resistor","fuse","diode","relay"});}
inline bool load(std::string_view s){return one(s,{"battery_charger","ac_rectifier","motor","stepper_motor","brushless_motor","lamp","led","pump","compressor","thruster","servo","piston","gripper"});}
inline bool component(std::string_view s){return source(s)||load(s)||s=="capacitor"||s=="transistor"||s=="inductor";}
inline int fluid_kind(std::string_view s){
    const std::array<std::string_view,8> k={"reservoir","pump","compressor","air_tank","valve","hydraulic","pneumatic","gauge"};
    if(s=="directional_valve")return 4;if(s=="double_cylinder")return 5;if(s=="hydraulic_motor")return 7;
    auto it=std::find(k.begin(),k.end(),s);return it==k.end()?-1:int(it-k.begin());
}
inline bool vec_ok(Vec3 v){return std::isfinite(v.x)&&std::isfinite(v.y)&&std::isfinite(v.z)&&std::max({std::abs(v.x),std::abs(v.y),std::abs(v.z)})<=10000;}
inline bool bounded(double v,double lo,double hi){return std::isfinite(v)&&v>=lo&&v<=hi;}
// Limit the legacy pressure/flow proposal by stored fluid and shared source budgets.
void account_fluid(const std::vector<Part>& parts,const std::vector<int>& hose,const std::vector<size_t>& fp,const std::vector<int>& fids,std::vector<double>& result,double dt);
}
