#pragma once
#include "msl/core.h"
#include "msl/environment.hpp"
#include "msl/survival.hpp"
#include <array>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>
#include <memory>
#include <unordered_map>
#include <tuple>
#include <utility>

namespace msl::app {
struct Vec3 { double x=0,y=0,z=0; };
struct PartSpec { const char* kind; const char* name; Vec3 size; double mass; uint32_t color; bool rotor; };
const std::vector<PartSpec>& catalog();
const PartSpec* spec(std::string_view kind);
struct ProgramResult { double value=0; std::string error; };
ProgramResult evaluate(std::string_view program,const std::vector<double>& inputs,double time);
struct Part {
    int id=0;
    std::string kind;
    Vec3 position,rotation,dimensions{1,1,1};
    double mass=1,scale=1,target_rpm=120,torque_limit=60,efficiency=.95,gear_ratio=1;
    double voltage=12,charge=24000,capacity=24000,resistance=4,internal_resistance=.1,capacitance=.2,cap_voltage=0;
    double current_limit=5,thrust=30,pressure_limit=600,flow_limit=.12,fluid_volume=2,fluid_capacity=2,stroke=.7,area=.001,extension=0;
    double rpm=0,torque=0,power=0,amps=0,measured_voltage=0,node_voltage=0,pressure=0,phase=0,live_input=1;
    int teeth=12,sun_teeth=12,ring_teeth=24,channel=0;
    double diff_bias=0,spring_rate=100,damping=6,suspension_travel=.25,suspension_force=250;
    double signal=0,signal_in=0,elapsed=0,period=2,duty=.5,threshold=.5,gain=1,bias=0,filter=0;
    double control=0,control_min=-1,control_max=1,control_rest=0,sensor_value=0;
    int logic_mode=0,count_limit=10,pulse_count=0;
    bool last_high=false,control_invert=false;
    std::string program="a",program_error,name,finish_color,extra_json;
    double camera_fov=65,camera_tilt=0,tooth_pitch=.04,gear_thickness=.25,tooth_depth=.115,durability=100,health=100;
    double drill_radius=2.4,drill_rate=.6,pump_rate=.3,pump_head=8,grip_reach=.9,grip_force=180,cargo_limit=12;
    double drum_radius=.22,cable_min=.5,cable_max=20,cable_strength=250,linear_travel=.8,crank_radius=.25,servo_range=90,servo_torque=30;
    double friction=.8,bounce=0,roughness=-1,metallic=-1,load_fraction=0,mechanism_position=0,measured_force=0;
    int worm_starts=1,stepper_steps=200;
    double helix_angle=25,memory_value=0;
    double inductance=.2,inductor_current=0,pid_ki=.1,pid_kd=.02,pid_integral=0,pid_previous=0;
    bool pid_initialized=false;
    double ratio_min=.25,ratio_max=3,bore=0;
    double hydraulic_displacement=.025;
    double fuel_energy=0,fuel_capacity=300000,thermal_efficiency=.3,rotor_pitch=1;
    double wheelbase=2.5,track_width=1.5,steer_angle=35,tire_grip=1;
    bool steer_left=true;
    std::vector<float> scope_samples;size_t scope_cursor=0;
    Inventory cargo{},products{};int processing_recipe=3,item_filter=-1;double process_energy=0;
    bool memory_clock=false;
    bool control_return=false,cable_brake=true,load_feedback=false,motor_dynamics=false;
    double motor_inertia=.12,motor_drag=.04,measured_load=0,actual_rpm=0;
    double pulley_friction=0;
    bool guide_fallback=false;
    bool enabled=true,anchored=true,air=false,edit_locked=false;
};
int storage_capacity(std::string_view kind);
int inventory_total(const Inventory& items);
struct JointSettings {
    bool custom=false,limited=false,exclude_collision=true,breakable=false;
    int axis=2;
    Vec3 pivot;
    double lower=-90,upper=90,break_distance=.4,break_impulse=80,break_force=5000;
};
struct Link { int a=0,b=0; std::string kind; double length=1; JointSettings joint; double runtime_length=0;
    int rope_segments=0,cable_nodes=8;double rope_radius=.065,rope_density=.16,cable_radius=.055;
    bool self_collision=false,segmented=false,route_pending=false,cable_breakable=false,cable_failed=false;
    std::string extra_json;
};
bool physical_joint(std::string_view kind);
double spring_force(double length,double rest,double speed,double stiffness,double damping,double limit,bool tension_only=false);
double cable_tension(double distance,double rest,double speed,double strength);
double cable_demand(double distance,double rest,double speed);
double ackermann_angle(double steer,double wheelbase,double track,bool left);
size_t cable_body_budget(int quality,bool mobile);
double reel_length(double length,double actual,double rpm,double torque,double drum,double strength,double tension,bool brake,double low,double high,double dt);
double motor_speed(double rpm,double target,double torque,double inertia,double drag,double load,double dt);
struct ChannelConfig {std::string name;int mode=0;double value=0,low=-1,high=1,rest=0;bool invert=false;};
double channel_output(const ChannelConfig&,double raw);
struct TouchControl {double x=.5,y=.5,size=.22;};
double touch_axis(const ChannelConfig&,double axis);
struct State {
    std::vector<Part> parts;
    std::vector<Link> links;
    double gravity=9.8;
    Vec3 wind;
    bool destruction=false,geological_stability=false,mining_drop=false,day_cycle=false;
    int weather=0;
    double hour=14,day_minutes=12;
    std::string extra_json;
    double snap_step=.25;
    std::array<ChannelConfig,8> panel{};
    std::array<TouchControl,6> touch_layout{{{.13,.76,.40},{.87,.76,.40},{.08,.20,.22},{.26,.20,.22},{.74,.20,.22},{.92,.20,.22}}};
    bool touch_enabled=false;double touch_deadzone=.08,touch_opacity=.85,touch_size=1;
    Vec3 view_target{0,1,0},view_free{0,2,12};
    double view_fov=65,view_speed=6,view_sensitivity=1,view_yaw=.65,view_pitch=.65,view_distance=15;
    bool view_ortho=false;
    bool conserve_fluid=true;
    bool surface_place=true,show_grid=true,show_links=true,show_flow=true,selective_terrain=false,water_enabled=false;
    int performance=0,cpu_profile=0;bool adaptive_graphics=true;
    TerrainState terrain;
    Life life;
};
bool gear_contact(const Part&,const Part&);
bool snap_gear_contact(Part& candidate,const Part& target,double max_shift);
// Analytical transmission mounted on parallel axes. Link.length is the fitted center span.
Vec3 rotor_axis(const Part&);
double transmission_radius(const Part&);
bool mechanical_contact(const Part&,const Part&,const Link&);
double mechanical_contact_ratio(const Part&,const Part&,const Link&);
struct RailRoute {std::vector<int> segments;double length=0;};
RailRoute plan_rail_route(const State&,int start,int destination,bool enabled_only=true);
struct StructuralLoad {size_t link=0;double force=0,ratio=0;};
std::vector<StructuralLoad> structural_loads(const State&);
const std::array<std::string_view,8>& example_names();
const std::array<std::string_view,8>& example_tips();
std::string make_example(int index,State& output);
class Workshop {
    std::unique_ptr<msl_context,decltype(&msl_destroy)> ctx_;
    State state_;
    int next_id_=1;
    std::vector<msl_mech_node> mechanical_;
    std::vector<msl_mech_result> mechanical_out_;
    struct Topology {
        bool valid=false;
        std::vector<std::pair<int,std::string>> parts;
        std::vector<std::tuple<int,int,std::string>> links;
        std::unordered_map<int,size_t> ix;
        std::vector<std::vector<size_t>> wires,inputs,drives;
        std::vector<int> pos,neg,hose,actuator,return_port,fuel_port,charge_target;
        std::vector<size_t> signal_order,drive_order,wire_order,storage_parts;
        std::vector<std::pair<size_t,size_t>> item_routes;
    } topology_;
    uint64_t topology_rebuilds_=0;
    double logistics_clock_=0;
    struct WireLoad {size_t dest,source;double volts=0,amps=0,load_voltage=0;};
    struct Scratch {
        std::vector<double> load_memo,memo,branch_current,demand_joules,source_scale,initial,models,out,fv,fo;
        std::vector<uint8_t> mark,seen,wire_live;
        std::vector<int> wire_parent,wire_source;
        std::vector<double> wire_resistance,wire_voltage,wire_source_voltage,fuel_demand,fuel_request;
        std::vector<std::vector<double>> signal_values;
        std::vector<size_t> route,elements,non_ground,fp;
        std::vector<WireLoad> loads;
        std::vector<int> nodes,ends,fids,fi;
    } scratch_;
    unsigned step_participants_=0;
    bool refresh_topology();
public:
    static constexpr size_t max_parts=2147483646u,max_links=2147483646u;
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
    std::vector<int> connected(int id) const;
    State assembly(const std::vector<int>& ids) const;
    std::string insert_assembly(const State&,Vec3 offset,std::vector<int>& inserted);
    bool translate(const std::vector<int>& ids,Vec3 offset);
    bool rotate_group(const std::vector<int>& ids,int axis,double radians);
    std::string transform_group(const std::vector<int>& ids,Vec3 offset,Vec3 rotation,double scale,int align_axis=-1);
    std::string pattern(const std::vector<int>& ids,Vec3 spacing,int copies,int mirror_axis,std::vector<int>& inserted);
    std::string lock_group(const std::vector<int>& ids,bool locked);
    bool step(double dt,const std::array<double,8>& channels);
    std::string refuel(int tank);
    std::string craft_at(size_t recipe);
    std::string repair_part(int id);
    std::string build_permission(std::string_view kind) const;
    std::string machine_transfer(int id,Item,int count,bool deposit);
    std::string configure_machine(int id,int recipe,int filter);
    bool mine_into_machine(int id,VoxelKey);
    bool mine_regional_into_machine(int id,VoxelKey);
    void logistics_step(double dt);
    std::vector<TerrainMesh> terrain_batch(const std::vector<SectorKey>& keys);
    bool water_step(double dt){return step_water(state_.terrain,ctx_.get(),dt);}
    void set_workers(unsigned n){if(n!=msl_workers(ctx_.get())){auto* next=msl_create(n);if(next)ctx_.reset(next);}}
    unsigned workers()const{return msl_workers(ctx_.get());}
    uint64_t topology_rebuilds()const{return topology_rebuilds_;}
    void report_loads();
    unsigned participants() const{return msl_last_participants(ctx_.get());}
    unsigned step_participants() const{return step_participants_;}
};
}
