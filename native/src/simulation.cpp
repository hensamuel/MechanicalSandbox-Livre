#include "workshop_detail.hpp"
#include <functional>
#include <numeric>
#include <limits>
namespace msl::app {
using namespace detail;
bool Workshop::refresh_topology(){
    auto& t=topology_;auto& p=state_.parts;auto& links=state_.links;
    bool same=t.valid&&t.parts.size()==p.size()&&t.links.size()==links.size();
    if(same)for(size_t i=0;i<p.size();++i)if(t.parts[i].first!=p[i].id||t.parts[i].second!=p[i].kind){same=false;break;}
    if(same)for(size_t i=0;i<links.size();++i){auto& l=links[i];auto& [a,b,k]=t.links[i];if(a!=l.a||b!=l.b||k!=l.kind){same=false;break;}}
    if(same)return true;
    t.valid=false;if(!validate(state_).empty())return false;
    size_t n=p.size();t.parts.clear();t.links.clear();t.ix.clear();t.ix.reserve(n);t.wires.assign(n,{});t.inputs.assign(n,{});t.drives.assign(n,{});
    t.pos.assign(n,-2);t.neg.assign(n,-2);t.hose.assign(n,-1);t.actuator.assign(n,-1);t.return_port.assign(n,-1);t.fuel_port.assign(n,-1);t.charge_target.assign(n,-1);t.storage_parts.clear();t.item_routes.clear();
    for(size_t i=0;i<n;++i){t.parts.emplace_back(p[i].id,p[i].kind);t.ix.emplace(p[i].id,i);if(storage_capacity(p[i].kind))t.storage_parts.push_back(i);}
    for(auto& l:links){t.links.emplace_back(l.a,l.b,l.kind);auto a=t.ix.at(l.a),b=t.ix.at(l.b);
        if(l.kind=="wire")t.wires[b].push_back(a);
        if(l.kind=="signal")t.inputs[b].push_back(a);
        if(l.kind=="terminal_p")t.pos[a]=int(b);
        if(l.kind=="terminal_n")t.neg[a]=int(b);
        if(l.kind=="hose")t.hose[b]=int(a);
        if(l.kind=="fluid_actuator")t.actuator[a]=int(b);
        if(l.kind=="fluid_return")t.return_port[a]=int(b);
        if(l.kind=="fuel_line")t.fuel_port[b]=int(a);
        if(l.kind=="charge_target")t.charge_target[a]=int(b);
        if(l.kind=="item_route")t.item_routes.emplace_back(a,b);
        if(drive(l.kind))t.drives[a].push_back(b);
    }
    // Cache deterministic topological orders. Input order remains link insertion order.
    auto order=[&](const std::vector<std::vector<size_t>>& children,std::vector<size_t>& out){
        std::vector<size_t> degree(n,0);for(auto& row:children)for(size_t j:row)++degree[j];
        out.clear();out.reserve(n);for(size_t i=0;i<n;++i)if(!degree[i])out.push_back(i);
        for(size_t k=0;k<out.size();++k)for(size_t j:children[out[k]])if(--degree[j]==0)out.push_back(j);
        return out.size()==n;
    };
    std::vector<std::vector<size_t>> signal_children(n),wire_children(n);
    for(size_t i=0;i<n;++i){if(p[i].kind!="signal_delay")for(size_t j:t.inputs[i])signal_children[j].push_back(i);for(size_t j:t.wires[i])wire_children[j].push_back(i);}
    if(!order(signal_children,t.signal_order)||!order(t.drives,t.drive_order)||!order(wire_children,t.wire_order))return false;
    t.valid=true;++topology_rebuilds_;return true;
}
void Workshop::logistics_step(double dt){
    if(topology_.storage_parts.empty())return;auto& parts=state_.parts;
    for(size_t i:topology_.storage_parts){auto& p=parts[i];if(p.kind!="industrial_processor"||!p.enabled)continue;auto& recipe=recipes()[size_t(p.processing_recipe)];bool ready=inventory_total(p.products)+recipe.amount<=storage_capacity(p.kind);
        for(int j=0;j<item_count;++j)if(p.cargo[j]<recipe.cost[j])ready=false;
        if(!ready){p.process_energy=0;continue;}
        double watts=std::min(1000.,std::abs(p.rpm)*std::max(0.,p.torque)*.104719755);
        if(watts<=.01)continue;p.process_energy=std::min(500.,p.process_energy+watts*dt);
        p.measured_load=std::max(p.measured_load,std::min(1.,watts/1000.));
        if(p.process_energy>=500){for(int j=0;j<item_count;++j)p.cargo[j]-=recipe.cost[j];p.products[int(recipe.output)]+=recipe.amount;p.process_energy=0;}
    }
    logistics_clock_+=dt;
    while(logistics_clock_>=.25){logistics_clock_-=.25;if(topology_.item_routes.empty())continue;
        // Plan all transfers before applying any: an item can travel only one hop per tick.
        struct Transfer{size_t a,b;int item;};std::vector<Transfer> pending;pending.reserve(topology_.item_routes.size());std::unordered_map<size_t,int> incoming;
        for(auto [a,b]:topology_.item_routes){auto& from=parts[a];auto& to=parts[b];if(!from.enabled||!to.enabled)continue;
            if(std::hypot(std::hypot(from.position.x-to.position.x,from.position.z-to.position.z),from.position.y-to.position.y)>12)continue;
            if((from.kind=="conveyor"&&(std::abs(from.rpm)<5||from.torque<=0))||(to.kind=="conveyor"&&(std::abs(to.rpm)<5||to.torque<=0)))continue;
            if(inventory_total(to.cargo)+incoming[b]>=storage_capacity(to.kind))continue;
            auto& source=(from.kind=="industrial_processor"||from.kind=="drill")?from.products:from.cargo;
            for(int j=0;j<item_count;++j)if(source[j]>0&&(from.item_filter<0||from.item_filter==j)){pending.push_back({a,b,j});++incoming[b];break;}
        }
        for(auto move:pending){auto& from=parts[move.a];auto& source=(from.kind=="industrial_processor"||from.kind=="drill")?from.products:from.cargo;--source[move.item];++parts[move.b].cargo[move.item];}
    }
}
void Workshop::report_loads(){
    if(!refresh_topology())return;auto& p=state_.parts;
    auto& memo=scratch_.load_memo;memo.resize(p.size());std::set<std::pair<size_t,size_t>> disconnected;for(auto& l:state_.links)if(l.kind=="gear"){auto a=topology_.ix.at(l.a),b=topology_.ix.at(l.b);if(!gear_contact(p[a],p[b]))disconnected.insert({a,b});}
    for(auto it=topology_.drive_order.rbegin();it!=topology_.drive_order.rend();++it){
        size_t i=*it;auto& q=p[i];double load=std::clamp(q.measured_load,0.,1.);
        auto& children=topology_.drives[i];double sum=0;size_t active=0;for(auto j:children){if(disconnected.contains({i,j}))continue;sum+=memo[j];++active;}
        if(active)load=std::max(load,sum/active);
        memo[i]=q.load_fraction=load;
    }
}
bool Workshop::step(double dt,const std::array<double,8>& channels){
    if(!ctx_||!bounded(dt,0,1))return false;
    for(auto x:channels)if(!bounded(x,-1,1))return false;
    std::array<double,8> effective;for(size_t i=0;i<effective.size();++i)effective[i]=channel_output(state_.panel[i],channels[i]);
    auto& p=state_.parts;size_t n=p.size();step_participants_=0;auto& scratch=scratch_;
    if(!refresh_topology())return false;
    auto& ix=topology_.ix;auto& wires=topology_.wires;auto& inputs=topology_.inputs;
    auto& pos=topology_.pos;auto& neg=topology_.neg;auto& hose=topology_.hose;auto& actuator=topology_.actuator;
    for(auto& q:p)if(q.channel<0||q.channel>8||!std::isfinite(q.rpm)||!std::isfinite(q.phase)||!std::isfinite(q.sensor_value)||!std::isfinite(q.load_fraction)||!std::isfinite(q.measured_load)||q.capacity<=0||q.resistance<=0||q.period<=0||q.count_limit<=0)return false;
    for(auto& q:p){
        q.power=0;q.amps=0;q.measured_voltage=0;q.signal_in=0;
        if(one(q.kind,{"timer","pwm","controller"}))q.elapsed+=dt;
        if(q.kind=="ac_inverter")q.elapsed=std::fmod(q.elapsed+dt,std::max(.2,q.period));
        if(q.channel&&one(q.kind,{"lever","button","pot"})){
            double a=effective[size_t(q.channel-1)];
            q.control=q.kind=="button"?(a>.5?q.control_max:q.control_rest):q.control_return?(a>=0?std::lerp(q.control_rest,q.control_max,a):std::lerp(q.control_rest,q.control_min,-a)):q.control_min+(q.control_max-q.control_min)*(a+1)*.5;
        }
    }
    auto& memo=scratch.memo;memo.resize(n);scratch.signal_values.resize(n);
    auto logic=[&](size_t i){return memo[i];};
    for(size_t i:topology_.signal_order){
        auto& q=p[i];auto k=std::string_view(q.kind);double value=q.signal;
        auto& in=scratch.signal_values[i];in.clear();in.reserve(inputs[i].size());if(k!="signal_delay")for(auto j:inputs[i])in.push_back(logic(j));
        double first=in.empty()?0:in[0];
        if(one(k,{"battery","regulated_supply"}))value=q.charge/q.capacity;
        else if(k=="fuel_tank")value=q.fuel_energy/q.fuel_capacity;
        else if(one(k,{"dc_converter","battery_charger","solar_panel","wind_turbine"}))value=k=="dc_converter"?q.charge/q.capacity:q.measured_voltage/48.;
        else if(k=="switch")value=q.enabled?1:0;
        else if(one(k,{"lever","button","pot"}))value=q.enabled?q.control*(q.control_invert?-1:1):0;
        else if(k=="comparator")value=!in.empty()&&first>=q.threshold?1:0;
        else if(k=="signal_math")value=std::accumulate(in.begin(),in.end(),0.)*q.gain+q.bias;
        else if(k=="timer")value=std::fmod(q.elapsed,q.period)<q.period*.5?1:0;
        else if(k=="pwm")value=std::fmod(q.elapsed,q.period)<q.period*(in.empty()?q.duty:std::clamp(first,0.,1.))?1:0;
        else if(k=="counter")value=double(q.pulse_count)/q.count_limit;
        else if(k=="filter")value=q.filter;
        else if(k=="logic_memory"||k=="signal_delay")value=q.memory_value;
        else if(k=="pid_controller"){
            if(!q.enabled||in.size()!=2){q.pid_integral=0;q.pid_initialized=false;value=0;}
            else {double error=in[0]-in[1],derivative=q.pid_initialized&&dt>1e-6?(error-q.pid_previous)/dt:0;
                double candidate=std::clamp(q.pid_integral+error*dt,-100.,100.);
                double raw=q.gain*error+q.pid_ki*candidate+q.pid_kd*derivative;
                if(std::abs(raw)<=1||(raw>1&&error<0)||(raw< -1&&error>0))q.pid_integral=candidate;
                value=std::clamp(q.gain*error+q.pid_ki*q.pid_integral+q.pid_kd*derivative,-1.,1.);
                q.pid_previous=error;q.pid_initialized=true;}
        }
        else if(k=="steering_controller"){double maximum=q.steer_angle*.017453292519943;value=ackermann_angle(first*maximum,q.wheelbase,q.track_width,q.steer_left)/maximum;}
        else if(k=="multiplexer")value=in.size()==3?in[in[2]>.5?1:0]:0;
        else if(one(k,{"current_sensor","voltage_sensor"}))value=q.sensor_value/std::max(q.gain,.1);
        else if(k=="controller"){auto r=evaluate(q.program,in,q.elapsed);q.program_error=r.error;value=q.enabled?r.value:0;}
        else if(k=="logic"){int on=int(std::count_if(in.begin(),in.end(),[](double x){return x>.5;}));value=q.logic_mode==0?(!in.empty()&&on==int(in.size())):q.logic_mode==1?on>0:q.logic_mode==2?on==0:on%2;}
        else if(one(k,{"circuit_node","ground"}))value=q.node_voltage/12;
        else if(k=="capacitor")value=q.cap_voltage/12;
        else if(k=="inductor")value=q.inductor_current/std::max(q.current_limit,.1);
        else if(k=="transistor")value=q.enabled&&first>=q.threshold?1:0;
        else if(one(k,{"gauge","hydraulic","double_cylinder","pneumatic"}))value=q.pressure/q.pressure_limit;
        else if(k=="tilt_sensor")value=q.sensor_value;
        else if(one(k,{"speed_sensor","accel_sensor","gyro_sensor","altitude_sensor","sensor","water_sensor","rail_occupancy_sensor"}))value=q.enabled?q.sensor_value/std::max(q.gain,.1):0;
        else if(spec(k)->rotor)value=q.rpm/600;
        if(!q.enabled)value=0;memo[i]=q.signal=std::clamp(value,-1.,1.);
    }
    for(size_t i=0;i<n;++i){
        for(auto j:inputs[i]){double value=logic(j);if(std::abs(value)>std::abs(p[i].signal_in))p[i].signal_in=value;}
    }
    for(size_t i=0;i<n;++i){auto& q=p[i];
        if(q.kind=="counter"){bool high=q.signal_in>.5;if(high&&!q.last_high)q.pulse_count=(q.pulse_count+1)%(q.count_limit+1);q.last_high=high;}
        else if(q.kind=="signal_delay")q.memory_value=q.enabled&&!inputs[i].empty()?logic(inputs[i][0]):0;
        else if(q.kind=="logic_memory"){auto& in=inputs[i];bool high=in.size()==2&&logic(in[1])>.5;if(q.enabled&&high&&!q.memory_clock)q.memory_value=logic(in[0]);q.memory_clock=high;}
        else if(q.kind=="filter")q.filter+=(q.signal_in-q.filter)*(1-std::exp(-dt/std::max(q.period,.01)));
    }
    for(size_t i=0;i<n;++i){auto& q=p[i];double v=q.channel?effective[size_t(q.channel-1)]:1.;q.live_input=!inputs[i].empty()&&one(q.kind,{"motor","stepper_motor","brushless_motor","combustion_engine","variable_propeller","thruster","brake","clutch","progressive_clutch","variable_gearbox","led","pump","compressor","valve","directional_valve","hydraulic","double_cylinder","pneumatic","servo","piston","gripper","water_pump","rail_segment","hydraulic_motor"})?v*q.signal_in:v;}
    auto command=[](const Part& q){return q.live_input;};
    // Renewable sources have a fresh energy budget each tick, not hidden storage.
    double sunlight=state_.terrain.mode==4?std::clamp(std::sin((state_.hour-6)*.2617993878),0.,1.):1.;
    sunlight*=state_.weather==0?1.:state_.weather==1?.55:.20;
    double wind_speed=std::hypot(state_.wind.x,state_.wind.z);
    for(auto& q:p){if(q.kind=="solar_panel"){double area=q.dimensions.x*q.dimensions.z*q.scale*q.scale;double orientation=std::max(0.,std::cos(q.rotation.x)*std::cos(q.rotation.z));q.charge=q.enabled?std::min(q.capacity,1000*area*orientation*sunlight*q.efficiency*dt):0;}
        else if(q.kind=="wind_turbine"){double area=3.141592653589793*std::pow(q.dimensions.x*q.scale*.5,2);q.charge=q.enabled?std::min(q.capacity,.6125*area*std::pow(std::min(wind_speed,25.),3)*q.efficiency*dt):0;}}
    // Choose the first reachable supply in input order, once per tick.
    // The selected edges form a forest. Aggregate currents in reverse order
    // instead of allocating one copy of each path per consumer.
    auto& parent=scratch.wire_parent;parent.assign(n,-1);
    auto& root=scratch.wire_source;root.assign(n,-1);
    auto& resistance=scratch.wire_resistance;resistance.assign(n,0);
    auto& volts=scratch.wire_voltage;volts.assign(n,0);
    auto& supply_volts=scratch.wire_source_voltage;supply_volts.assign(n,0);
    auto& live=scratch.wire_live;live.assign(n,0);
    auto& currents=scratch.branch_current;currents.assign(n,0);
    auto& energy=scratch.demand_joules;energy.assign(n,0);
    auto& scales=scratch.source_scale;scales.assign(n,1);
    auto& loads=scratch.loads;size_t used=0;
    for(size_t i:topology_.wire_order){
        auto& q=p[i];if(!q.enabled||(q.kind=="relay"&&q.signal_in<.5))continue;
        if((stored_supply(q.kind)&&q.charge>0)||(q.kind=="generator"&&std::abs(q.rpm)>10)){
            root[i]=int(i);volts[i]=supply_volts[i]=q.kind=="generator"?std::clamp(std::abs(q.rpm)*q.voltage/120.,0.,48.):q.voltage;
        }else for(size_t j:wires[i])if(root[j]>=0){parent[i]=int(j);root[i]=root[j];resistance[i]=resistance[j];volts[i]=volts[j];break;}
        if(root[i]<0)continue;
        if(q.kind=="resistor")resistance[i]+=q.resistance;
        if(q.kind=="diode")volts[i]=std::max(0.,volts[i]-.7);
        if(load(q.kind)&&!wires[i].empty()){
            if(q.kind=="battery_charger"){int target=topology_.charge_target[i];if(target<0||!p[target].enabled||p[target].charge>=p[target].capacity)continue;}
            double amps=volts[i]/(q.resistance+resistance[i])*(q.kind=="lamp"?1.:std::abs(command(q)));
            currents[i]+=amps;
            if(used==loads.size())loads.emplace_back();
            loads[used++]={i,size_t(root[i]),supply_volts[root[i]],amps,volts[i]*q.resistance/(q.resistance+resistance[i])};
        }
    }
    for(auto it=topology_.wire_order.rbegin();it!=topology_.wire_order.rend();++it)if(parent[*it]>=0)currents[parent[*it]]+=currents[*it];
    for(size_t i=0;i<n;++i)if(p[i].kind=="fuse"&&currents[i]>p[i].current_limit)p[i].enabled=false;
    for(size_t i:topology_.wire_order)live[i]=root[i]>=0&&p[i].enabled&&(parent[i]<0||live[parent[i]]);
    for(size_t k=0;k<used;++k){auto& l=loads[k];if(live[l.dest])energy[l.source]+=l.volts*l.amps*dt;}
    for(size_t i=0;i<n;++i)if(stored_supply(p[i].kind)&&energy[i]>p[i].charge&&energy[i]>0)scales[i]=std::sqrt(p[i].charge/energy[i]);
    for(size_t k=0;k<used;++k){
        auto& l=loads[k];if(!live[l.dest])continue;auto& q=p[l.dest];auto& src=p[l.source];double scale=scales[l.source];
        q.amps+=l.amps*scale;q.measured_voltage=l.load_voltage*scale;q.power=std::clamp(q.measured_voltage/12.,0.,4.);
        if(q.kind=="led")q.power*=std::clamp(command(q),0.,1.);
        src.measured_voltage=l.volts*scale;
        if(stored_supply(src.kind))src.charge=std::max(0.,src.charge-l.volts*l.amps*dt*scale*scale);
    }
    for(auto it=topology_.wire_order.rbegin();it!=topology_.wire_order.rend();++it)if(live[*it]&&parent[*it]>=0)p[parent[*it]].amps+=p[*it].amps;
    auto& nodes=scratch.nodes;nodes.assign(n,-2);auto& ends=scratch.ends;ends.clear();auto& elements=scratch.elements;elements.clear();auto& non_ground=scratch.non_ground;non_ground.clear();auto& initial=scratch.initial;initial.clear();auto& models=scratch.models;models.clear();auto& out=scratch.out;
    for(size_t i=0;i<n;++i)if(pos[i]>=0&&neg[i]>=0){
        for(int j:{pos[i],neg[i]})if(nodes[j]==-2){
            if(p[j].kind=="ground")nodes[j]=-1;
            else{nodes[j]=int(initial.size());initial.push_back(p[j].node_voltage);non_ground.push_back(size_t(j));}
        }
        auto& q=p[i];double g=1e-8,e=0,gon=1e-8,eon=0,threshold=0;
        if(q.enabled){
            if(stored_supply(q.kind)&&q.charge>0){g=1/std::max(q.internal_resistance,.02);e=q.voltage;if(q.kind=="ac_inverter")e*=std::sin(6.283185307179586*q.elapsed/std::max(.2,q.period));}
            else if(q.kind=="generator"&&std::abs(q.rpm)>10){g=1/std::max(q.internal_resistance,.02);e=std::clamp(std::abs(q.rpm)*q.voltage/120.,0.,48.);}
            else if(q.kind=="capacitor"){g=q.capacitance/std::max(dt,.001);e=q.cap_voltage;}
            else if(q.kind=="inductor"){g=1/(q.resistance+q.inductance/std::max(dt,1e-6));e=-q.inductor_current*q.inductance/std::max(dt,1e-6);}
            else if(one(q.kind,{"switch","fuse"}))g=50;
            else if(q.kind=="relay")g=q.signal_in>=.5?50:1e-8;
            else if(q.kind=="transistor")g=q.signal_in>=q.threshold?1/std::max(q.resistance,.02):1e-8;
            else if(one(q.kind,{"resistor","lamp"}))g=1/q.resistance;
            else if(q.kind=="diode"){gon=20;eon=.7;threshold=.7;}
            else if(q.kind=="led"&&command(q)>0){gon=std::clamp(command(q),0.,1.)/q.resistance;eon=2;threshold=2;}
            else if(one(q.kind,{"battery_charger","ac_rectifier"})){int target=topology_.charge_target[i];if(target>=0&&p[target].enabled&&p[target].charge<p[target].capacity)g=1/q.resistance;}
            else if(load(q.kind))g=std::max(std::abs(command(q)),.000001)/q.resistance;
        }
        if(!one(q.kind,{"diode","led"})){gon=g;eon=e;}
        ends.insert(ends.end(),{nodes[pos[i]],nodes[neg[i]]});models.insert(models.end(),{g,e,gon,eon,threshold});elements.push_back(i);
    }
    if(!elements.empty()){
        if(initial.size()>65536||elements.size()>262144)return false;
        out.resize(initial.size()+2*elements.size());
        for(size_t pass=0;pass<=elements.size()+13;++pass){
            if(msl_circuit_step(ctx_.get(),initial.data(),initial.size(),ends.data(),models.data(),elements.size(),out.data(),out.size())!=MSL_OK)return false;
            step_participants_=std::max(step_participants_,msl_last_participants(ctx_.get()));bool tripped=false;
            for(size_t i=0;i<elements.size();++i){auto& q=p[elements[i]];if(q.kind!="fuse"||!q.enabled)continue;int a=ends[2*i],b=ends[2*i+1];double voltage=(a<0?0:out[a])-(b<0?0:out[b]);
                double amps=std::abs(out[initial.size()+2*i]*(voltage-out[initial.size()+2*i+1]));if(amps>q.current_limit){q.enabled=false;models[i*5]=models[i*5+2]=1e-8;tripped=true;}}
            // Restrict source EMF when the remaining stored joules cannot supply
            // the proposed step. Re-solve the whole circuit after any restriction.
            bool limited=false;
            for(size_t i=0;i<elements.size();++i){auto& q=p[elements[i]];if(!stored_supply(q.kind)||!q.enabled||std::abs(models[i*5+1])<=1e-9)continue;int a=ends[2*i],b=ends[2*i+1];double voltage=(a<0?0:out[a])-(b<0?0:out[b]),emf=out[initial.size()+2*i+1];
                double current=out[initial.size()+2*i]*(voltage-emf),needed=-current*emf*dt;
                if(needed>q.charge+1e-9){double e=pass<12?models[i*5+1]*std::min(.99,std::sqrt(q.charge/needed)):0;
                    models[i*5+1]=models[i*5+3]=e;if(std::abs(e)<=1e-9)models[i*5]=models[i*5+2]=1e-8;limited=true;}
            }
            if(!tripped&&!limited)break;
        }
        for(size_t i=0;i<non_ground.size();++i)p[non_ground[i]].node_voltage=p[non_ground[i]].measured_voltage=out[i];
        for(size_t i=0;i<elements.size();++i){
            auto& q=p[elements[i]];int a=ends[2*i],b=ends[2*i+1];double v=(a<0?0:out[a])-(b<0?0:out[b]);
            double current=out[initial.size()+2*i]*(v-out[initial.size()+2*i+1]);q.measured_voltage=v;q.amps=std::abs(current);
            if(q.kind=="capacitor"&&q.enabled)q.cap_voltage=std::clamp(v,-48.,48.);
            else if(q.kind=="inductor"&&q.enabled)q.inductor_current=std::clamp(current,-10000.,10000.);
            else if(stored_supply(q.kind)&&q.enabled)q.charge=std::clamp(q.charge+current*out[initial.size()+2*i+1]*dt,0.,q.capacity);
            else if(q.kind=="fuse"&&q.amps>q.current_limit)q.enabled=false;
            else if(load(q.kind)&&q.enabled)q.power=q.kind=="led"?std::clamp(std::max(0.,current)*q.resistance/10.,0.,1.):(q.amps>1e-5?std::clamp(std::abs(v)/12.,0.,4.):0.);
        }
    }
    // Charging credits are committed after all electrical networks, so a converter cannot spend newly received energy in the same tick.
    for(size_t i=0;i<n;++i)if(one(p[i].kind,{"battery_charger","ac_rectifier"})&&p[i].enabled&&topology_.charge_target[i]>=0){auto& q=p[i];auto& target=p[size_t(topology_.charge_target[i])];if(!target.enabled)continue;double delivered=std::abs(q.measured_voltage)*q.amps*dt*q.efficiency;if(target.kind=="ac_inverter")delivered*=target.efficiency;target.charge=std::min(target.capacity,target.charge+delivered);}
    for(auto& q:p)if(q.kind=="solar_panel"||q.kind=="wind_turbine")q.charge=0;
    auto& fids=scratch.fids;fids.assign(n,-1);auto& fi=scratch.fi;fi.clear();auto& fp=scratch.fp;fp.clear();auto& fv=scratch.fv;fv.clear();auto& fo=scratch.fo;
    for(size_t i=0;i<n;++i)if(fluid_kind(p[i].kind)>=0){fids[i]=int(fp.size());fp.push_back(i);}
    for(auto i:fp){
        auto& q=p[i];int flags=q.enabled?1:0;
        if(one(q.kind,{"double_cylinder","hydraulic_motor"})){int root=hose[i];for(size_t hop=0;root>=0&&hop<n&&p[root].kind!="reservoir";++hop)root=hose[root];if(root<0||root!=topology_.return_port[i])flags=0;}
        if(q.kind=="hydraulic_motor"&&(flags&1)&&std::abs(command(q))>.001)flags|=2;
        if(actuator[i]>=0&&(flags&1)){flags|=2;auto d=p[actuator[i]].position;double dx=d.x-q.position.x,dy=d.y-q.position.y,dz=d.z-q.position.z;if(dx*dx+dy*dy+dz*dz>=1e-6)flags|=4;}
        fi.insert(fi.end(),{hose[i]<0?-1:fids[hose[i]],fluid_kind(q.kind),flags});
        fv.insert(fv.end(),{q.fluid_volume,q.fluid_capacity,q.pressure,q.pressure_limit,q.flow_limit,q.power,command(q),q.extension,q.stroke,q.area});
    }
    if(!fp.empty()){
        fo.resize(fp.size()*3);if(msl_fluid_step(ctx_.get(),fi.data(),fv.data(),fp.size(),dt,fo.data(),fo.size())!=MSL_OK)return false;
        step_participants_=std::max(step_participants_,msl_last_participants(ctx_.get()));if(state_.conserve_fluid)account_fluid(p,hose,fp,fids,fo,dt);
        for(size_t i=0;i<fp.size();++i){auto& q=p[fp[i]];q.pressure=fo[i*3];q.fluid_volume=fo[i*3+1];q.extension=fo[i*3+2];}
    }
    // Oil motors reserve a share of pump flow alongside actuators. Their explicit
    // return routes send the same oil to the original reservoir.
    std::vector<double> hydraulic_flow(n,0),hydraulic_torque(n,0);
    if(std::any_of(fp.begin(),fp.end(),[&](size_t i){return p[i].kind=="hydraulic_motor";})){
        std::vector<int> root_pump(n,-1),demand(n,0);std::vector<double> line_flow(n,0),line_loss(n,0);
        for(size_t i:fp)if(fi[size_t(fids[i])*3+2]&2){int j=hose[i];double flow=p[i].flow_limit,loss=0;for(size_t hop=0;j>=0&&hop<n;++hop){auto& src=p[size_t(j)];if(!src.enabled||src.air){j=-1;break;}if(src.kind=="pump"){flow=std::min(flow,src.flow_limit*std::clamp(std::abs(command(src))*src.power,0.,1.));break;}if(one(src.kind,{"valve","directional_valve"}))flow=std::min(flow,src.flow_limit)*std::clamp(std::abs(command(src)),0.,1.);auto& child=p[i];loss+=.002*std::hypot(child.position.x-src.position.x,child.position.z-src.position.z);j=hose[size_t(j)];}if(j>=0&&p[j].kind=="pump"){root_pump[i]=j;line_flow[i]=flow;line_loss[i]=loss;++demand[j];}}
        for(size_t i:fp)if(p[i].kind=="hydraulic_motor"){auto& q=p[i];int j=root_pump[i];int reservoir=j>=0?hose[size_t(j)]:-1;if(j<0||reservoir<0||p[reservoir].kind!="reservoir"||!p[reservoir].enabled||p[reservoir].fluid_volume<=.001||topology_.return_port[i]!=reservoir){q.pressure=0;q.measured_force=0;continue;}double cap=p[j].flow_limit*std::clamp(std::abs(command(p[j]))*p[j].power,0.,1.)/std::max(1,demand[j]);double flow=std::min(line_flow[i],cap)*std::clamp(std::abs(command(q)),0.,1.);q.pressure=std::max(0.,std::min(q.pressure,q.pressure_limit)*(1-std::clamp(line_loss[i],0.,.8)));if(q.pressure<=.001)flow=0;hydraulic_flow[i]=flow;hydraulic_torque[i]=q.pressure*q.hydraulic_displacement*q.efficiency/6.283185307179586;q.measured_force=flow;}
    }
    auto& fuel_demand=scratch.fuel_demand;fuel_demand.assign(n,0);auto& fuel_request=scratch.fuel_request;fuel_request.assign(n,0);
    for(size_t i=0;i<n;++i){auto& q=p[i];int tank=topology_.fuel_port[i];if(q.kind!="combustion_engine"||!q.enabled||tank<0||!p[tank].enabled)continue;double throttle=std::clamp(command(q),0.,1.);double speed=std::abs(q.target_rpm)*throttle*.10471975511965977;double torque=q.torque_limit*throttle;fuel_request[i]=dt*(speed*torque/q.thermal_efficiency+10*throttle);fuel_demand[tank]+=fuel_request[i];}
    mechanical_.assign(n,msl_mech_node{});mechanical_out_.resize(n);
    for(size_t i=0;i<n;++i){
        auto& q=p[i];auto& m=mechanical_[i];m.parent=m.ring=-1;m.branches=0;m.ratio=1;m.previous_rpm=q.rpm;m.efficiency=q.efficiency;
        m.sun_teeth=q.sun_teeth;m.ring_teeth=q.ring_teeth;m.diff_bias=q.diff_bias;
        if(q.kind=="differential"&&q.load_feedback){double left=0,right=0;for(auto& l:state_.links)if(l.a==q.id){if(l.kind=="diff_left")left=p[ix.at(l.b)].actual_rpm;else if(l.kind=="diff_right")right=p[ix.at(l.b)].actual_rpm;}m.wheel_delta=left-right;}
        if(one(q.kind,{"motor","stepper_motor","brushless_motor"})){m.flags|=MSL_MECH_MOTOR;double target=q.enabled?q.target_rpm*command(q)*q.power:0.;m.motor_torque=q.enabled?q.torque_limit*std::clamp(q.power,0.,4.)*std::abs(command(q)):0.;
            if(q.kind=="stepper_motor")m.motor_torque*=std::clamp(1.-.75*std::abs(target)/600.,.25,1.);
            if(q.motor_dynamics)m.base_rpm=motor_speed(q.rpm,target,m.motor_torque,q.motor_inertia,q.motor_drag,q.load_fraction,dt);
            else m.base_rpm=target*(q.load_feedback?std::clamp(1.-q.load_fraction*.6,.15,1.):1.);
        }
        if(q.kind=="hydraulic_motor"){m.flags|=MSL_MECH_MOTOR;m.base_rpm=std::copysign(hydraulic_flow[i]/q.hydraulic_displacement*60,command(q));m.motor_torque=hydraulic_torque[i];}
        if(q.kind=="combustion_engine"){m.flags|=MSL_MECH_MOTOR;int tank=topology_.fuel_port[i];double throttle=std::clamp(command(q),0.,1.);if(q.enabled&&tank>=0&&p[tank].enabled&&p[tank].fuel_energy>0&&throttle>0){double scale=fuel_demand[tank]>0?std::min(1.,p[tank].fuel_energy/fuel_demand[tank]):1.;m.base_rpm=std::abs(q.target_rpm)*throttle*scale;m.motor_torque=q.torque_limit*throttle*(q.load_feedback?std::clamp(1.-q.load_fraction*.3,.5,1.):1.);}}
        if(q.kind=="ratchet")m.flags|=q.gear_ratio<0?MSL_MECH_RATCHET_REVERSE:MSL_MECH_RATCHET_FORWARD;
        if(q.kind=="planetary")m.flags|=MSL_MECH_PLANETARY;
        if(q.kind=="flywheel")m.flags|=MSL_MECH_FLYWHEEL;
    }
    for(const auto& l:state_.links)if(drive(l.kind)){
        size_t a=ix.at(l.a),b=ix.at(l.b);auto& m=mechanical_[b];auto& q=p[b];auto& src=p[a];if(l.kind=="gear"&&!gear_contact(src,q))continue;++mechanical_[a].branches;
        if(l.kind=="planet_ring"){m.ring=int(a);continue;}
        m.parent=int(a);
        if(l.kind=="diff_left")m.diff_sign=1;
        if(l.kind=="diff_right")m.diff_sign=-1;
        if(one(l.kind,{"gear","belt","cross_belt","chain"})&&one(src.kind,{"gear","sprocket","pulley","helical_gear"})&&one(q.kind,{"gear","sprocket","pulley","helical_gear"}))
            m.ratio=l.kind=="gear"?double(src.teeth)/q.teeth:double(src.teeth)*src.scale/(double(q.teeth)*q.scale);
        if(one(l.kind,{"gear","cross_belt","bevel_drive"}))m.ratio*=-1;
        if(l.kind=="bevel_drive")m.ratio*=double(src.teeth)*src.scale/std::max(1.,double(q.teeth)*q.scale);
        if(l.kind=="worm_drive")m.ratio*=double(src.worm_starts)/std::max(1,q.teeth);
        if(q.kind=="gearbox")m.ratio*=q.gear_ratio;
        if(q.kind=="variable_gearbox")m.ratio*=q.enabled?std::lerp(q.ratio_min,q.ratio_max,(std::clamp(command(q),-1.,1.)+1)*.5):0;
        if(q.kind=="progressive_clutch"){double engagement=q.enabled?std::clamp(std::abs(command(q)),0.,1.):0.;m.ratio*=engagement;m.efficiency*=engagement;}
        if(q.kind=="ratchet"&&!q.enabled)m.ratio=0;
        if(q.kind=="brake")m.ratio*=1-std::clamp(std::abs(command(q)),0.,1.);
        if(q.kind=="clutch"&&(!q.enabled||std::abs(command(q))<.1))m.ratio=0;
    }
    for(auto& m:mechanical_)m.branches=std::max(1u,m.branches);
    if(msl_mechanical_step(ctx_.get(),mechanical_.data(),n,mechanical_out_.data(),n)!=MSL_OK)return false;
    for(size_t i=0;i<n;++i)if(p[i].kind=="fuel_tank")p[i].fuel_energy=std::max(0.,p[i].fuel_energy-fuel_demand[i]);
    step_participants_=std::max(step_participants_,msl_last_participants(ctx_.get()));for(size_t i=0;i<n;++i){p[i].rpm=mechanical_out_[i].rpm;p[i].torque=mechanical_out_[i].torque;p[i].phase=std::fmod(p[i].phase+p[i].rpm*6.283185307179586/60*dt,6.283185307179586);}
    logistics_step(dt);
    if(state_.life.survival&&state_.life.rules.machine_wear)for(auto& q:p)if(q.enabled&&(std::abs(q.rpm)>1||q.amps>.01||q.pressure>1)){q.health=std::max(0.,q.health-dt*(.002+.012*std::clamp(q.load_fraction,0.,1.))*(1+std::min(4.,std::abs(q.rpm)/120.)));if(q.health<=0)q.enabled=false;}
    for(auto& q:p){if(q.kind=="rack")q.mechanism_position=std::clamp(q.mechanism_position+q.rpm/60*dt*q.tooth_pitch*q.teeth,-q.linear_travel,q.linear_travel);else if(q.kind=="crank")q.mechanism_position=std::sin(q.phase)*q.crank_radius;else if(q.kind=="piston")q.mechanism_position=std::clamp(q.live_input*q.power,-1.,1.)*q.stroke;}
    for(auto& l:state_.links)if(l.kind=="winch_cable"){auto& q=p[ix.at(l.a)];if(l.runtime_length<=0)l.runtime_length=l.length;/* Reeling occurs against measured span length in the physics adapter. */}
    for(size_t i=0;i<n;++i)if(one(p[i].kind,{"display","meter","voltmeter","torque_meter"})&&!inputs[i].empty()){
        auto& source=p[inputs[i][0]];auto& dest=p[i];
        if(dest.kind=="meter")dest.sensor_value=source.amps;
        else if(dest.kind=="voltmeter")dest.sensor_value=source.kind=="battery"?source.voltage:source.measured_voltage;
        else if(dest.kind=="torque_meter")dest.sensor_value=source.torque;
        else dest.sensor_value=spec(source.kind)->rotor?source.rpm:source.signal;
    }
    for(size_t i=0;i<n;++i)if(one(p[i].kind,{"current_sensor","voltage_sensor"})){
        auto& q=p[i];q.sensor_value=0;if(q.enabled&&!inputs[i].empty()){auto& src=p[inputs[i][0]];q.sensor_value=q.kind=="current_sensor"?src.amps:(one(src.kind,{"battery","regulated_supply"})?src.voltage:src.measured_voltage);}
    }
    for(size_t i=0;i<n;++i)if(p[i].kind=="oscilloscope"){auto& q=p[i];if(!q.enabled)continue;q.sensor_value=inputs[i].empty()?0:logic(inputs[i][0]);if(q.scope_samples.size()<120)q.scope_samples.push_back(float(q.sensor_value));else{q.scope_samples[q.scope_cursor]=float(q.sensor_value);q.scope_cursor=(q.scope_cursor+1)%120;}}
    return true;
}
}
