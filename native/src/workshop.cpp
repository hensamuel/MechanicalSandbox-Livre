#include "msl/workshop.hpp"
#include "msl/part_geometry.hpp"
#include "workshop_detail.hpp"
#include <algorithm>
#include <cmath>
#include <functional>
#include <unordered_map>
#include <unordered_set>
#include <numeric>
#include <sstream>
#include <cstdlib>
#include <queue>

namespace msl::app {
using namespace detail;
namespace {
double dot(Vec3 a,Vec3 b){return a.x*b.x+a.y*b.y+a.z*b.z;}
Vec3 separation(const Part& a,const Part& b){return {b.position.x-a.position.x,b.position.y-a.position.y,b.position.z-a.position.z};}
bool toothed(const Part& p){return one(p.kind,{"gear","sprocket","helical_gear"});}
bool axial_part(const Part& p){return one(p.kind,{"axle","gear","sprocket","helical_gear","pulley","flywheel","clutch","progressive_clutch","ratchet","bearing"});}
double axial_half(const Part& p){return (toothed(p)||p.kind=="ratchet"?p.gear_thickness:p.dimensions.y)*p.scale*.5;}
bool pitch_match(const Part& a,const Part& b){double pa=a.tooth_pitch*a.scale,pb=b.tooth_pitch*b.scale;return std::abs(pa-pb)<=std::max(pa,pb)*.05;}
}
Vec3 rotor_axis(const Part& p){
    // Local rotation axes match the procedural rotor meshes (YXZ Euler).
    double x=p.rotation.x,y=p.rotation.y,z=p.rotation.z;
    if(one(p.kind,{"wheel","traction_tire"}))return {std::sin(y)*std::cos(x),-std::sin(x),std::cos(y)*std::cos(x)};
    if(one(p.kind,{"winch","rail_wheel"}))return {std::cos(y)*std::cos(z)+std::sin(y)*std::sin(x)*std::sin(z),std::cos(x)*std::sin(z),-std::sin(y)*std::cos(z)+std::cos(y)*std::sin(x)*std::sin(z)};
    return {std::cos(y)*(-std::sin(z))+std::sin(y)*std::sin(x)*std::cos(z),std::cos(x)*std::cos(z),std::sin(y)*std::sin(z)+std::cos(y)*std::sin(x)*std::cos(z)};
}
double transmission_radius(const Part& p){
    if(p.kind=="pulley")return std::min(p.dimensions.x,p.dimensions.z)*p.scale*.4;
    if(toothed(p)){double outer=std::clamp(p.teeth*p.tooth_pitch*p.scale,.08,8.);return outer-std::min(outer*.45,p.tooth_depth*p.scale)*.5;}
    return 0;
}
bool gear_contact(const Part& a,const Part& b){if(!toothed(a)||!toothed(b))return false;
    auto u=rotor_axis(a),v=rotor_axis(b);if(std::abs(dot(u,v))<.995)return false;
    Vec3 delta{b.position.x-a.position.x,b.position.y-a.position.y,b.position.z-a.position.z};double axial=dot(delta,u),radial=std::sqrt(std::max(0.,dot(delta,delta)-axial*axial));
    if(std::abs(axial)>=(a.gear_thickness*a.scale+b.gear_thickness*b.scale)*.5-.01)return false;
    double pa=a.tooth_pitch*a.scale,pb=b.tooth_pitch*b.scale;if(std::abs(pa-pb)>std::max(pa,pb)*.05)return false;
    double ra=std::clamp(a.teeth*pa,.08,8.),rb=std::clamp(b.teeth*pb,.08,8.);
    double da=std::min(ra*.45,a.tooth_depth*a.scale),db=std::min(rb*.45,b.tooth_depth*b.scale);
    double pitch=ra+rb-(da+db)*.5,tolerance=std::max(.005,std::min(da,db)*.28);
    if(a.kind=="helical_gear"||b.kind=="helical_gear"){if(a.kind!=b.kind||std::abs(a.helix_angle+b.helix_angle)>3)return false;}
    return std::abs(radial-pitch)<=tolerance;
}
bool snap_gear_contact(Part& candidate,const Part& target,double max_shift){
    if(!toothed(candidate)||!toothed(target)||max_shift<0||!std::isfinite(max_shift))return false;
    auto axis=rotor_axis(target),d=separation(target,candidate);double axial=dot(d,axis);Vec3 radial{d.x-axial*axis.x,d.y-axial*axis.y,d.z-axial*axis.z};double distance=std::sqrt(dot(radial,radial));
    if(distance<1e-6)return false;
    double correction=transmission_radius(candidate)+transmission_radius(target)-distance;
    if(std::abs(correction)>max_shift)return false;
    Part snapped=candidate;snapped.position.x+=radial.x/distance*correction;snapped.position.y+=radial.y/distance*correction;snapped.position.z+=radial.z/distance*correction;
    if(!gear_contact(snapped,target))return false;
    candidate.position=snapped.position;return true;
}
bool mechanical_contact(const Part& a,const Part& b,const Link& l){
    if(l.kind=="gear")return gear_contact(a,b);
    bool belt=l.kind=="belt"||l.kind=="cross_belt",chain=l.kind=="chain";
    bool shaft=l.kind=="shaft"&&axial_part(a)&&axial_part(b)&&(a.kind=="axle"||b.kind=="axle");
    if(!belt&&!chain&&!shaft)return true; // Internal/legacy drive ports have no explicit coupling geometry yet.
    auto u=rotor_axis(a),v=rotor_axis(b),d=separation(a,b);double axial=dot(d,u),radial=std::sqrt(std::max(0.,dot(d,d)-axial*axial));
    if(std::abs(dot(u,v))<.995)return false;
    if(shaft)return radial<=.025&&std::abs(axial)<=axial_half(a)+axial_half(b)+.025;
    if(belt&&(a.kind!="pulley"||b.kind!="pulley"))return false;
    if(chain&&(a.kind!="sprocket"||b.kind!="sprocket"||!pitch_match(a,b)))return false;
    double ra=transmission_radius(a),rb=transmission_radius(b);
    // The rim planes must overlap, the fitted span must remain nearly constant,
    // and the wheels cannot intersect (including flanges and tooth tips).
    double width_a=(belt?a.dimensions.y*.65:a.gear_thickness)*a.scale;
    double width_b=(belt?b.dimensions.y*.65:b.gear_thickness)*b.scale;
    if(std::abs(axial)>std::min(width_a,width_b)*.20)return false;
    double outer_a=belt?ra/.8:std::clamp(a.teeth*a.tooth_pitch*a.scale,.08,8.);
    double outer_b=belt?rb/.8:std::clamp(b.teeth*b.tooth_pitch*b.scale,.08,8.);
    if(radial<=outer_a+outer_b+.005)return false;
    return l.length>0&&std::abs(radial-l.length)<=std::max(.025,l.length*.02);
}
double mechanical_contact_ratio(const Part& a,const Part& b,const Link& l){
    bool shaft=l.kind=="shaft"&&axial_part(a)&&axial_part(b)&&(a.kind=="axle"||b.kind=="axle");
    if(!shaft&&!one(l.kind,{"gear","chain","belt","cross_belt"}))return 1.;
    double sign=dot(rotor_axis(a),rotor_axis(b))<0?-1.:1.;
    if(l.kind=="gear"||l.kind=="chain")return sign*(l.kind=="gear"?-1.:1.)*double(a.teeth)/std::max(1,b.teeth);
    if(l.kind=="belt"||l.kind=="cross_belt")return sign*(l.kind=="cross_belt"?-1.:1.)*transmission_radius(a)/std::max(.000001,transmission_radius(b));
    if(shaft)return sign;
    return 1.;
}
RailRoute plan_rail_route(const State& state,int start,int destination,bool enabled_only){
    struct Rail{int id;double length;Vec3 end[2];};std::vector<Rail> rails;std::unordered_map<int,size_t> ids;
    for(auto& p:state.parts)if(p.kind=="rail_segment"&&p.anchored&&(!enabled_only||p.enabled)){
        // Z axis after YXZ Euler rotation (Godot convention).
        double x=std::sin(p.rotation.y)*std::cos(p.rotation.x),y=-std::sin(p.rotation.x),z=std::cos(p.rotation.y)*std::cos(p.rotation.x);
        double half=p.dimensions.z*p.scale*.5;if(!std::isfinite(half)||half<=0)continue;
        ids[p.id]=rails.size();rails.push_back({p.id,2*half,{{p.position.x-x*half,p.position.y-y*half,p.position.z-z*half},{p.position.x+x*half,p.position.y+y*half,p.position.z+z*half}}});
    }
    if(!ids.contains(start)||!ids.contains(destination))return {};
    using Cell=std::array<int,3>;std::map<Cell,std::vector<std::pair<size_t,int>>> grid;
    auto cell=[](Vec3 v){return Cell{int(std::floor(v.x)),int(std::floor(v.y)),int(std::floor(v.z))};};
    for(size_t i=0;i<rails.size();++i)for(int e=0;e<2;++e)grid[cell(rails[i].end[e])].push_back({i,e});
    // State = rail + endpoint used to enter. Traversal must exit opposite end.
    size_t n=rails.size()*2,src=ids[start],dst=ids[destination];std::vector<double> cost(n,1e100);std::vector<size_t> parent(n,n);
    using Q=std::pair<double,size_t>;std::priority_queue<Q,std::vector<Q>,std::greater<Q>> queue;
    for(int e=0;e<2;++e){size_t i=2*src+e;cost[i]=rails[src].length;queue.push({cost[i],i});}
    size_t finish=n;
    while(!queue.empty()){auto [distance,i]=queue.top();queue.pop();if(distance!=cost[i])continue;size_t r=i/2;if(r==dst){finish=i;break;}auto p=rails[r].end[1-i%2],from=rails[r].end[i%2];auto k=cell(p);
        for(int x=-1;x<=1;++x)for(int y=-1;y<=1;++y)for(int z=-1;z<=1;++z){auto it=grid.find({k[0]+x,k[1]+y,k[2]+z});if(it==grid.end())continue;for(auto [j,e]:it->second){if(j==r)continue;auto q=rails[j].end[e],to=rails[j].end[1-e];double gap=std::hypot(std::hypot(q.x-p.x,q.y-p.y),q.z-p.z);if(gap>.65)continue;double dot=((p.x-from.x)*(to.x-q.x)+(p.y-from.y)*(to.y-q.y)+(p.z-from.z)*(to.z-q.z))/(rails[r].length*rails[j].length);if(dot<.25)continue;size_t next=2*j+e;double value=distance+gap+rails[j].length;if(value<cost[next]){cost[next]=value;parent[next]=i;queue.push({value,next});}}}
    }
    if(finish==n)return {};RailRoute out;out.length=cost[finish];for(size_t i=finish;i<n;i=parent[i])out.segments.push_back(rails[i/2].id);std::reverse(out.segments.begin(),out.segments.end());return out;
}
std::vector<StructuralLoad> structural_loads(const State& s){
    // Deterministic shortest support forest. Rigid welds only; hinges and free assemblies remain in the physics engine.
    size_t n=s.parts.size();std::unordered_map<int,size_t> ix;ix.reserve(n);std::vector<std::vector<std::pair<size_t,size_t>>> edges(n);std::vector<int> parent(n,-1);std::vector<size_t> via(n),order;std::vector<double> mass(n),moment(n);order.reserve(n);for(size_t i=0;i<n;++i){ix.emplace(s.parts[i].id,i);mass[i]=s.parts[i].mass;if(s.parts[i].anchored){parent[i]=int(i);order.push_back(i);}}
    for(size_t k=0;k<s.links.size();++k){auto& l=s.links[k];if(l.kind!="weld")continue;auto a=ix.find(l.a),b=ix.find(l.b);if(a==ix.end()||b==ix.end())continue;edges[a->second].push_back({b->second,k});edges[b->second].push_back({a->second,k});}
    for(size_t k=0;k<order.size();++k){auto i=order[k];for(auto [j,link]:edges[i])if(parent[j]<0){parent[j]=int(i);via[j]=link;order.push_back(j);}}
    std::vector<StructuralLoad> result;for(auto it=order.rbegin();it!=order.rend();++it){size_t i=*it,j=size_t(parent[i]);if(i==j)continue;auto& a=s.parts[i];auto& b=s.parts[j];auto& l=s.links[via[i]];double arm=std::hypot(a.position.x-b.position.x,a.position.z-b.position.z);double force=mass[i]*s.gravity,m=moment[i]+force*arm;double section=std::max(.1,std::min(a.dimensions.x*a.scale,b.dimensions.x*b.scale));double health=std::min(a.health/std::max(1.,a.durability),b.health/std::max(1.,b.durability));double equivalent=force+m/section;if(l.joint.breakable)result.push_back({via[i],equivalent,equivalent/std::max(1.,l.joint.break_force*std::max(.05,health))});mass[j]+=mass[i];moment[j]+=m;}
    return result;
}
bool physical_joint(std::string_view kind){return one(kind,{"weld","hinge","pin","slider","suspension","servo_joint","universal"});}
double spring_force(double length,double rest,double speed,double stiffness,double damping,double limit,bool tension_only){
    if(!std::isfinite(length)||!std::isfinite(rest)||!std::isfinite(speed)||!std::isfinite(stiffness)||!std::isfinite(damping)||!std::isfinite(limit)||limit<0)return 0;
    return -std::clamp((length-rest)*stiffness+speed*damping,tension_only?0.:-limit,limit);
}
double touch_axis(const ChannelConfig& q,double axis){if(!std::isfinite(axis))return q.rest;axis=std::clamp(axis,-1.,1.);return axis>=0?std::lerp(q.rest,q.high,axis):std::lerp(q.rest,q.low,-axis);}
double channel_output(const ChannelConfig& q,double raw){if(!std::isfinite(raw)||!bounded(q.low,-1,1)||!bounded(q.high,q.low,1))return 0;return std::clamp(raw,q.low,q.high)*(q.invert?-1:1);}
double cable_demand(double distance,double rest,double speed){if(!std::isfinite(distance)||!std::isfinite(rest)||!std::isfinite(speed)||distance<=rest)return 0;return std::max(0.,(distance-rest)*100+speed*4);}
size_t cable_body_budget(int quality,bool mobile){return (mobile?size_t(160):size_t(480))/size_t(std::clamp(quality,0,2)+1);}
double ackermann_angle(double steer,double wheelbase,double track,bool left){if(!std::isfinite(steer)||!std::isfinite(wheelbase)||!std::isfinite(track)||wheelbase<=0||track<=0)return 0;steer=std::clamp(steer,-1.2,1.2);if(std::abs(steer)<1e-6)return 0;double radius=wheelbase/std::tan(std::abs(steer));bool inner=(steer>0)==left;return std::copysign(std::atan2(wheelbase,std::max(.05,radius+(inner?-1:1)*track*.5)),steer);}
double cable_tension(double distance,double rest,double speed,double strength){
    if(!std::isfinite(distance)||!std::isfinite(rest)||!std::isfinite(speed)||!std::isfinite(strength)||distance<=rest||strength<=0)return 0;
    return std::min(cable_demand(distance,rest,speed),strength);
}
double reel_length(double length,double actual,double rpm,double torque,double drum,double strength,double tension,bool brake,double low,double high,double dt){
    if(!bounded(dt,0,1)||!std::isfinite(length)||!std::isfinite(actual)||!std::isfinite(rpm)||!std::isfinite(torque)||!std::isfinite(drum)||!std::isfinite(strength)||!std::isfinite(tension)||!bounded(low,.01,100)||!bounded(high,low,100))return length;
    double limit=std::min(strength,torque/std::max(.03,drum));
    if(std::abs(rpm)>.1&&limit>0){double travel=std::clamp(rpm*6.28318530718/60*drum,-2.,2.)*dt;if(travel<0||tension<limit)length-=travel;}
    else if(!brake)length=std::max(length,actual);
    return std::clamp(length,low,high);
}
double motor_speed(double rpm,double target,double torque,double inertia,double drag,double load,double dt){
    if(!std::isfinite(rpm)||!std::isfinite(target)||!std::isfinite(torque)||!std::isfinite(inertia)||!std::isfinite(drag)||!std::isfinite(load)||!bounded(dt,0,1)||inertia<=0)return 0;
    double desired=target*(1-std::clamp(load,0.,1.)*.75);
    double omega=rpm*6.28318530718/60,delta=(desired-rpm)*6.28318530718/60;
    double max_delta=(std::max(0.,torque)*(1-std::clamp(load,0.,1.)*.8)+std::max(0.,drag)*std::abs(omega))*dt/inertia;
    return rpm+std::clamp(delta,-max_delta,max_delta)*60/6.28318530718;
}
ProgramResult evaluate(std::string_view program,const std::vector<double>& inputs,double time){
    if(program.size()>4096||!std::isfinite(time))return {0,"Programa inválido."};
    std::istringstream stream{std::string(program)};std::string token;std::vector<double> stack;stack.reserve(64);int count=0;
    while(stream>>token){
        if(++count>64)return {0,"Máximo de 64 instruções."};
        char* end=nullptr;double literal=std::strtod(token.c_str(),&end);
        if(end!=token.c_str()&&*end=='\0'&&std::isfinite(literal))stack.push_back(std::clamp(literal,-100000.,100000.));
        else if(token.size()==1&&token[0]>='a'&&token[0]<='d'){size_t i=size_t(token[0]-'a');stack.push_back(i<inputs.size()?inputs[i]:0.);}
        else if(token=="t")stack.push_back(time);
        else if(one(token,{"sin","cos","abs","neg","not","clamp"})){
            if(stack.empty())return {0,"Falta operando: "+token};auto& x=stack.back();
            if(token=="sin")x=std::sin(x);else if(token=="cos")x=std::cos(x);else if(token=="abs")x=std::abs(x);else if(token=="neg")x=-x;else if(token=="not")x=x>.5?0:1;else x=std::clamp(x,-1.,1.);
        }else if(one(token,{"+","-","*","/","min","max",">","<","and","or"})){
            if(stack.size()<2)return {0,"Faltam operandos: "+token};double b=stack.back();stack.pop_back();double a=stack.back(),v=0;
            if(token=="+")v=a+b;else if(token=="-")v=a-b;else if(token=="*")v=a*b;else if(token=="/")v=std::abs(b)>1e-6?a/b:0;
            else if(token=="min")v=std::min(a,b);else if(token=="max")v=std::max(a,b);else if(token==">")v=a>b;else if(token=="<")v=a<b;else if(token=="and")v=a>.5&&b>.5;else v=a>.5||b>.5;
            stack.back()=std::clamp(v,-100000.,100000.);
        }else return {0,"Instrução desconhecida: "+token};
    }
    if(stack.size()!=1||!std::isfinite(stack[0]))return {0,"O programa deve deixar um valor na pilha."};
    return {std::clamp(stack[0],-1.,1.),{}};
}
Workshop::Workshop(unsigned workers):ctx_(msl_create(workers),msl_destroy){}
Part* Workshop::find(int id){return const_cast<Part*>(static_cast<const Workshop*>(this)->find(id));}
const Part* Workshop::find(int id)const{if(topology_.valid){auto it=topology_.ix.find(id);if(it!=topology_.ix.end()&&it->second<state_.parts.size()&&state_.parts[it->second].id==id)return &state_.parts[it->second];}for(auto& p:state_.parts)if(p.id==id)return &p;return nullptr;}
int Workshop::add(std::string_view kind,Vec3 position){
    auto s=spec(kind);if(!s||!vec_ok(position)||state_.parts.size()>=max_parts||next_id_>=2147483646)return 0;
    Part p;p.id=next_id_++;p.kind=kind;p.position=position;p.dimensions=s->size;p.mass=s->mass;
    p.air=one(kind,{"compressor","air_tank","pneumatic"});
    if(p.air)p.pressure_limit=300;
    if(kind=="button"){p.control_min=0;p.control_max=1;}
    if(kind=="altitude_sensor")p.gain=50;
    if(kind=="sensor")p.gain=10;
    if(kind=="water_sensor")p.gain=4;
    if(kind=="current_sensor")p.gain=5;
    if(kind=="voltage_sensor")p.gain=12;
    if(kind=="bearing")p.efficiency=.99;
    if(one(kind,{"solar_panel","wind_turbine","dc_converter"})){p.charge=0;p.capacity=kind=="dc_converter"?2000:1000;p.efficiency=kind=="solar_panel"?.20:kind=="wind_turbine"?.30:.95;}
    if(kind=="battery_charger"||kind=="ac_rectifier"){p.efficiency=.85;p.resistance=2;}
    if(kind=="ac_inverter"){p.charge=0;p.capacity=2000;p.period=1;p.efficiency=.90;}
    if(kind=="combustion_engine")p.torque_limit=40;
    if(kind=="brushless_motor")p.motor_dynamics=true;
    if(kind=="rubble")p.anchored=false;
    if(kind=="gyro_sensor")p.gain=180;
    if(kind=="air_tank")p.fluid_volume=0;
    if(kind=="hydraulic_motor"){p.fluid_volume=0;p.efficiency=.85;}
    state_.parts.push_back(p);topology_.valid=false;return p.id;
}
bool Workshop::erase(int id){
    auto n=state_.parts.size();std::erase_if(state_.parts,[&](const Part& p){return p.id==id;});
    std::erase_if(state_.links,[&](const Link& l){return l.a==id||l.b==id;});topology_.valid=false;return state_.parts.size()!=n;
}
int storage_capacity(std::string_view kind){return kind=="item_buffer"?512:kind=="industrial_processor"||kind=="drill"?128:kind=="conveyor"?32:0;}
int inventory_total(const Inventory& items){return std::accumulate(items.begin(),items.end(),0);}
namespace {bool machine_near(const Life& life,const Part& p){return !life.survival||(life.enabled&&std::hypot(std::hypot(p.position.x-life.px,p.position.z-life.pz),p.position.y-life.py)<=6);}}
std::string Workshop::machine_transfer(int id,Item item,int count,bool deposit){
    auto* p=find(id);int i=int(item);auto& life=state_.life;if(!p||!storage_capacity(p->kind)||!machine_near(life,*p)||i<0||i>=item_count||count<=0||count>512)return "Máquina ou quantidade inválida.";
    if(deposit){if(p->kind=="drill"||life.items[i]<count||inventory_total(p->cargo)+count>storage_capacity(p->kind))return "Entrada cheia ou itens insuficientes.";life.items[i]-=count;p->cargo[i]+=count;}
    else {if(p->cargo[i]+p->products[i]<count||life.items[i]>1000000000-count)return "Quantidade indisponível.";int produced=std::min(count,p->products[i]);p->products[i]-=produced;p->cargo[i]-=count-produced;life.items[i]+=count;}return {};
}
std::string Workshop::configure_machine(int id,int recipe,int filter){auto* p=find(id);if(!p||!storage_capacity(p->kind)||!machine_near(state_.life,*p)||recipe<0||size_t(recipe)>=recipes().size()||filter< -1||filter>=item_count)return "Configuração inválida.";if(p->processing_recipe!=recipe)p->process_energy=0;p->processing_recipe=recipe;p->item_filter=filter;return {};}
bool Workshop::mine_into_machine(int id,VoxelKey key){auto* p=find(id);if(!p||p->kind!="drill"||!occupied(state_.terrain,key)||key[1]<=0)return false;auto loot=mine_loot(state_.terrain,key);bool collect=state_.life.enabled&&state_.life.rules.do_drops;if(collect&&inventory_total(p->products)+inventory_total(loot)>storage_capacity(p->kind))return false;if(!carve(state_.terrain,key))return false;if(collect)for(int i=0;i<item_count;++i)p->products[i]+=loot[i];return true;}
std::string Workshop::repair_part(int id){auto* p=find(id);if(!p||!machine_near(state_.life,*p))return "Aproxime-se da peça.";if(p->health>=p->durability)return "Peça já está íntegra.";Inventory materials{};auto cat=part_category(p->kind);materials[int(cat=="Estruturas"?Item::wood:Item::iron)]=1;if(!pay(state_.life,materials))return "Material de reparo insuficiente.";p->health=std::min(p->durability,p->health+p->durability*.25);return {};}
std::string Workshop::build_permission(std::string_view kind) const {auto& l=state_.life;if(l.survival&&l.rules.technology_progression&&l.technology<technology_requirement(kind))return "Tecnologia necessária: "+std::string(technology_name(technology_requirement(kind)));return {};}
std::string Workshop::craft_at(size_t n){auto& l=state_.life;if(n>=recipes().size())return "Receita inválida.";if(l.survival&&l.rules.technology_progression){auto station=recipe_station(n);if(!station.empty()){bool found=false;for(auto& p:state_.parts)if(p.kind==station&&p.enabled&&machine_near(l,p)){found=true;break;}if(!found)return "Aproxime-se da estação: "+std::string(spec(station)->name);}}return craft(l,n);}
bool Workshop::mine_regional_into_machine(int id,VoxelKey key){auto* p=find(id);if(!p||p->kind!="drill")return false;auto loot=regional_loot(state_.terrain,key);bool collect=state_.life.enabled&&state_.life.rules.do_drops;if(collect&&inventory_total(p->products)+inventory_total(loot)>storage_capacity(p->kind))return false;if(!carve_regional(state_.terrain,key))return false;if(collect)for(int i=0;i<item_count;++i)p->products[i]+=loot[i];return true;}
std::string Workshop::refuel(int id){auto* p=find(id);if(!p||p->kind!="fuel_tank")return "Selecione um reservatório de combustível.";auto& l=state_.life;if(l.survival&&(!l.enabled||std::hypot(p->position.x-l.px,p->position.z-l.pz)>5||std::abs(p->position.y-l.py)>5))return "Aproxime-se do reservatório.";double amount=50000;if(p->fuel_capacity-p->fuel_energy<amount-1e-8)return "Espaço insuficiente para uma carga de combustível.";Inventory cost{};cost[int(Item::coal)]=1;if(!pay(l,cost))return "É necessário um carvão.";p->fuel_energy=std::min(p->fuel_capacity,p->fuel_energy+amount);return {};}
void Workshop::clear(){state_=State{};next_id_=1;topology_.valid=false;logistics_clock_=0;}
std::string Workshop::validate(const State& s){
    if(auto error=validate_terrain(s.terrain);!error.empty())return error;if(auto error=validate_life(s.life);!error.empty())return error;
    if(s.terrain.radius&&s.life.enabled){int e=world_radius(s.terrain);if(std::abs(s.life.spawn_x)>e||std::abs(s.life.spawn_z)>e)return "Retorno fora do mundo.";for(auto k:s.life.generated)if(k[0]< -e||k[0]>=e||k[1]< -e||k[1]>=e||k[0]%24||k[1]%24)return "Setor fora do mundo.";for(auto& [id,q]:s.life.entities)if(std::abs(q.x)>e||std::abs(q.z)>e)return "Entidade fora do mundo.";for(auto& p:s.life.waypoints)if(std::abs(p.x)>e||std::abs(p.z)>e)return "Marcador fora do mundo.";}
    if(s.parts.size()>max_parts||s.links.size()>max_links||!bounded(s.gravity,0,30)||!vec_ok(s.wind)||s.weather<0||s.weather>2||!bounded(s.hour,0,24)||!bounded(s.day_minutes,1,60)||!bounded(s.snap_step,0,5)||s.performance<0||s.performance>2||s.cpu_profile<0||s.cpu_profile>3||s.extra_json.size()>4194304)return "Limite ou gravidade inválida.";
    if(!bounded(s.touch_deadzone,0,.4)||!bounded(s.touch_opacity,.35,1)||!bounded(s.touch_size,.75,1.35))return "Estilo de controles inválido.";for(auto& q:s.touch_layout)if(!bounded(q.x,0,1)||!bounded(q.y,0,1)||!bounded(q.size,.14,.48))return "Posição de controle inválida.";
    for(auto& q:s.panel)if(q.name.size()>96||q.mode<0||q.mode>4||!bounded(q.low,-1,1)||!bounded(q.high,q.low,1)||!bounded(q.rest,q.low,q.high)||!bounded(q.value,q.low,q.high))return "Canal inválido.";
    if(!vec_ok(s.view_target)||!vec_ok(s.view_free)||!bounded(s.view_fov,20,120)||!bounded(s.view_speed,.1,50)||!bounded(s.view_sensitivity,.1,5)||!bounded(s.view_yaw,-100000,100000)||!bounded(s.view_pitch,-1.57,1.57)||!bounded(s.view_distance,1,300))return "Câmera inválida.";
    std::unordered_map<int,const Part*> by;
    for(const auto& p:s.parts){
        int storage=storage_capacity(p.kind);for(int n:p.cargo)if(n<0||n>storage)return "Inventário de máquina inválido.";for(int n:p.products)if(n<0||n>storage)return "Saída de máquina inválida.";if(inventory_total(p.cargo)>storage||inventory_total(p.products)>storage||((p.kind!="industrial_processor"&&p.kind!="drill")&&inventory_total(p.products)>0)||(p.kind=="drill"&&inventory_total(p.cargo)>0)||p.processing_recipe<0||size_t(p.processing_recipe)>=recipes().size()||p.item_filter< -1||p.item_filter>=item_count||!bounded(p.process_energy,0,500))return "Configuração industrial inválida.";
        if(!spec(p.kind)||p.id<=0||p.id>=2147483646||!by.emplace(p.id,&p).second||
           !vec_ok(p.position)||!vec_ok(p.rotation)||!vec_ok(p.dimensions)||
           !bounded(p.dimensions.x,.01,100)||!bounded(p.dimensions.y,.01,100)||!bounded(p.dimensions.z,.01,100)||
           !bounded(p.mass,.1,1000)||!bounded(p.scale,.1,10)||!bounded(p.target_rpm,-600,600)||
           !bounded(p.voltage,1,48)||!bounded(p.capacity,1,1000000)||!bounded(p.charge,0,p.capacity)||
           !bounded(p.resistance,.1,1000)||!bounded(p.internal_resistance,.02,1000)||
           !bounded(p.capacitance,.00001,1000)||!bounded(p.cap_voltage,-48,48)||!bounded(p.current_limit,.1,100)||
           !bounded(p.torque_limit,0,1500)||!bounded(p.efficiency,0,1)||!bounded(p.gear_ratio,-100,100)||
           !bounded(p.thrust,0,250)||!bounded(p.pressure_limit,10,2000)||!bounded(p.flow_limit,.01,2)||
           !bounded(p.fluid_capacity,.1,20)||!bounded(p.fluid_volume,0,p.fluid_capacity)||!bounded(p.stroke,.05,2)||
           !bounded(p.area,.0001,.01)||!bounded(p.hydraulic_displacement,.001,1)||!bounded(p.extension,0,p.stroke)||!bounded(p.diff_bias,-1,1)||
           p.teeth<4||p.teeth>128||p.sun_teeth<1||p.ring_teeth<1||p.channel<0||p.channel>8||
           !bounded(p.period,.05,60)||!bounded(p.duty,0,1)||!bounded(p.threshold,-1,1)||!bounded(p.gain,-1000,1000)||!bounded(p.bias,-1,1)||
           !bounded(p.control_min,-1,1)||!bounded(p.control_max,p.control_min,1)||!bounded(p.control_rest,p.control_min,p.control_max)||
           !bounded(p.spring_rate,1,10000)||!bounded(p.damping,0,1000)||!bounded(p.suspension_travel,.05,2)||!bounded(p.suspension_force,1,5000)||
           !bounded(p.camera_fov,20,120)||!bounded(p.camera_tilt,-90,90)||!bounded(p.tooth_pitch,.005,.5)||!bounded(p.gear_thickness,.05,2)||!bounded(p.tooth_depth,.01,.5)||
           !bounded(p.durability,1,10000)||!bounded(p.health,0,p.durability)||!bounded(p.drill_radius,.5,8)||!bounded(p.drill_rate,.01,10)||
           !bounded(p.pump_rate,.001,10)||!bounded(p.pump_head,.1,100)||!bounded(p.grip_reach,.1,5)||!bounded(p.grip_force,1,5000)||!bounded(p.cargo_limit,.1,1000)||
           !bounded(p.drum_radius,.05,2)||!bounded(p.cable_min,.1,100)||!bounded(p.cable_max,p.cable_min,100)||!bounded(p.cable_strength,1,10000)||
           !bounded(p.linear_travel,.05,5)||!bounded(p.crank_radius,.01,2)||!bounded(p.servo_range,1,180)||!bounded(p.servo_torque,1,1500)||
           !bounded(p.friction,0,2)||!bounded(p.bounce,0,1)||!bounded(p.roughness,-1,1)||!bounded(p.metallic,-1,1)||!bounded(p.inductance,.001,100)||!bounded(p.inductor_current,-10000,10000)||!bounded(p.pid_ki,0,100)||!bounded(p.pid_kd,0,100)||!bounded(p.ratio_min,.01,100)||!bounded(p.ratio_max,p.ratio_min,100)||!bounded(p.bore,0,.85)||!bounded(p.fuel_capacity,1,1e9)||!bounded(p.fuel_energy,0,p.fuel_capacity)||!bounded(p.thermal_efficiency,.05,.65)||!bounded(p.rotor_pitch,-1,1)||!bounded(p.wheelbase,.2,20)||!bounded(p.track_width,.2,20)||!bounded(p.steer_angle,5,70)||!bounded(p.tire_grip,0,2)||!bounded(p.helix_angle,-45,45)||!bounded(p.memory_value,-1,1)||p.stepper_steps<4||p.stepper_steps>6400||p.worm_starts<1||p.worm_starts>8||p.name.size()>256||p.finish_color.size()>16||p.extra_json.size()>65536||
           !bounded(p.pulley_friction,0,1)||!bounded(p.motor_inertia,.001,100)||!bounded(p.motor_drag,0,100)||!bounded(p.control,-1,1)||p.logic_mode<0||p.logic_mode>3||p.count_limit<1||p.count_limit>1000||p.program.size()>4096)return "Peça ou propriedade inválida.";
    }
    std::unordered_set<std::string> unique,ports;
    std::unordered_set<int> wired,terminal;
    std::array<std::unordered_map<int,std::vector<int>>,4> graphs;
    std::unordered_map<int,int> signal_count;
    std::unordered_set<int> circuit_nodes;
    std::unordered_map<int,int> guides;
    for(const auto& l:s.links){
        if(!by.contains(l.a)||!by.contains(l.b)||l.a==l.b||!bounded(l.length,l.kind=="linear_drive"?-10000:0,10000)||l.rope_segments<0||l.rope_segments>12||(l.rope_segments>0&&l.rope_segments<3)||l.cable_nodes<3||l.cable_nodes>12||!bounded(l.rope_radius,.025,.12)||!bounded(l.rope_density,.05,.8)||!bounded(l.cable_radius,.025,.09)||l.extra_json.size()>65536)return "Conexão inválida.";
        auto a=by[l.a],b=by[l.b];auto k=std::string_view(l.kind);
        auto port=[&](int id,std::string_view name){return ports.insert(std::to_string(id)+":"+std::string(name)).second;};
        if(!unique.insert(std::to_string(l.a)+":"+std::to_string(l.b)+":"+l.kind).second)return "Conexão duplicada.";
        if(drive(k)){
            if(!spec(a->kind)->rotor||!spec(b->kind)->rotor||one(b->kind,{"motor","stepper_motor","brushless_motor","combustion_engine","hydraulic_motor"}))return "Transmissão incompatível.";
            if(k=="planet_ring"&&b->kind!="planetary")return "Coroa requer planetária.";
            if(one(k,{"diff_left","diff_right"})&&(a->kind!="differential"||!port(l.a,k)))return "Saída diferencial inválida.";
            if(k=="gear"&&(!one(a->kind,{"gear","sprocket","helical_gear"})||!one(b->kind,{"gear","sprocket","helical_gear"})))return "Escolha duas engrenagens.";
            if(k=="bevel_drive"&&(a->kind!="bevel"||b->kind!="bevel"))return "Escolha engrenagens cônicas.";
            if(k=="worm_drive"&&(a->kind!="worm"||!one(b->kind,{"gear","sprocket","helical_gear"})))return "Sem-fim requer engrenagem.";
            if(!port(l.b,k=="planet_ring"?"ring":"drive"))return "Entrada mecânica ocupada.";
            graphs[0][l.a].push_back(l.b);
        }else if(k=="wire"){
            if(!source(a->kind)||!(source(b->kind)||load(b->kind))||a->kind=="ac_inverter"||b->kind=="ac_rectifier"||one(b->kind,{"solar_panel","wind_turbine","dc_converter","ac_inverter"}))return "Cabo incompatível.";
            wired.insert(l.a);wired.insert(l.b);graphs[1][l.a].push_back(l.b);
        }else if(one(k,{"terminal_p","terminal_n"})){
            if(!component(a->kind)||!one(b->kind,{"ground","circuit_node"})||!port(l.a,k))return "Terminal inválido.";
            terminal.insert(l.a);circuit_nodes.insert(l.b);if(circuit_nodes.size()>65536)return "Orçamento de nós elétricos excedido.";
        }else if(k=="hose"){
            bool compatible=(a->kind=="reservoir"&&b->kind=="pump")||
                (one(a->kind,{"pump","compressor","air_tank","valve","directional_valve"})&&one(b->kind,{"air_tank","valve","directional_valve","hydraulic","double_cylinder","pneumatic","gauge","hydraulic_motor"}));
            if(!compatible||a->air!=b->air||!port(l.b,"hose"))return "Mangueira incompatível.";
            graphs[2][l.a].push_back(l.b);
        }else if(k=="charge_target"){
            if(!one(a->kind,{"battery_charger","ac_rectifier"})||!one(b->kind,{"battery","dc_converter","ac_inverter"})||!port(l.a,k))return "Conexão de recarga incompatível.";
        }else if(k=="item_route"){
            if(!storage_capacity(a->kind)||!storage_capacity(b->kind)||b->kind=="drill"||!port(l.a,"item_route"))return "Rota de itens incompatível ou saída ocupada.";
        }else if(k=="fuel_line"){
            if(a->kind!="fuel_tank"||b->kind!="combustion_engine"||!port(l.b,k))return "Conexão de combustível inválida.";
        }else if(k=="fluid_return"){
            if(!one(a->kind,{"double_cylinder","hydraulic_motor"})||b->kind!="reservoir"||a->air||b->air||!port(l.a,k))return "Retorno hidráulico incompatível.";
        }else if(k=="fluid_actuator"){
            if(!one(a->kind,{"hydraulic","double_cylinder","pneumatic"})||!port(l.a,k))return "Haste incompatível.";
        }else if(k=="signal"){
            bool from=spec(a->kind)->rotor||((b->kind=="current_sensor"||b->kind=="voltage_sensor")&&component(a->kind))||one(a->kind,{"battery","switch","timer","logic","resistor","fuse","relay","lever","button","pot","comparator","signal_math","speed_sensor","tilt_sensor","accel_sensor","gyro_sensor","altitude_sensor","pwm","counter","filter","gauge","hydraulic","pneumatic","controller","circuit_node","ground","capacitor","transistor","sensor","water_sensor","servo","piston","logic_memory","multiplexer","current_sensor","voltage_sensor","pid_controller","regulated_supply","inductor","double_cylinder","steering_controller","signal_delay","rail_occupancy_sensor","fuel_tank","solar_panel","wind_turbine","dc_converter","battery_charger"});
            bool to=one(b->kind,{"display","meter","voltmeter","torque_meter","logic","relay","motor","thruster","brake","clutch","comparator","signal_math","led","pump","compressor","valve","hydraulic","pneumatic","pwm","counter","filter","controller","transistor","servo","piston","gripper","water_pump","stepper_motor","logic_memory","multiplexer","current_sensor","voltage_sensor","brushless_motor","pid_controller","variable_gearbox","progressive_clutch","directional_valve","double_cylinder","steering_controller","oscilloscope","signal_delay","combustion_engine","variable_propeller","rail_segment","hydraulic_motor"});
            if(!from||!to||((b->kind=="current_sensor"||b->kind=="voltage_sensor")&&!component(a->kind)))return "Porta de sinal incompatível.";
            int count=++signal_count[l.b];if((b->kind=="controller"&&count>4)||(one(b->kind,{"logic_memory","pid_controller"})&&count>2)||(b->kind=="multiplexer"&&count>3)||(!one(b->kind,{"logic","signal_math","controller","logic_memory","multiplexer","pid_controller"})&&count>1))return "Entradas de sinal ocupadas.";
            if(b->kind!="signal_delay")graphs[3][l.a].push_back(l.b);
        }else if(physical_joint(k)){
            auto& j=l.joint;double range=k=="slider"?10:179;
            if(j.axis<0||j.axis>2||!vec_ok(j.pivot)||std::max({std::abs(j.pivot.x),std::abs(j.pivot.y),std::abs(j.pivot.z)})>10||!bounded(j.lower,-range,range)||!bounded(j.upper,j.lower,range)||!bounded(j.break_distance,.05,2)||!bounded(j.break_impulse,5,2000)||!bounded(j.break_force,1,1e8))return "Parâmetros de junta inválidos.";
            if(k=="suspension"&&(a->kind!="strut"||b->kind!="wheel_hub"||!port(l.a,"strut")||!port(l.b,"hub")||l.length<.12||l.length>2.5))return "Suspensão incompatível.";
            if(k=="servo_joint"&&(a->kind!="servo"||!port(l.a,"servo_out")||!port(l.b,"servo_in")))return "Servo incompatível.";
            auto first=std::min(l.a,l.b),second=std::max(l.a,l.b);if(!port(first,"joint:"+std::to_string(second)))return "Já existe junta física entre estas peças.";
        }else if(k=="actuator"){if(a->kind!="piston"||!port(l.a,k))return "Atuador incompatível.";
        }else if(k=="linear_drive"){if(!one(a->kind,{"rack","crank"})||!port(l.a,k))return "Saída linear incompatível.";
        }else if(k=="physical_rope"){if(l.length<.5||l.length>100)return "Corda física excede limite.";
        }else if(k=="winch_cable"){if(a->kind!="winch"||!port(l.a,k)||l.length<a->cable_min||l.length>a->cable_max)return "Cabo de guincho inválido.";
        }else if(k=="winch_guide"){if(a->kind!="winch"||b->kind!="pulley"||++guides[l.a]>12)return "Guia incompatível.";
        }else if(one(k,{"water_intake","water_outlet"})){if(a->kind!="water_pump"||b->kind!="water_port"||!port(l.a,k)||!port(l.b,"water_port"))return "Terminal de água incompatível.";
        }else if(k=="damper"&&a->kind!="damper")return "Origem deve ser amortecedor.";
        else if(!one(k,{"rope","spring","damper"}))return "Conexão inválida.";
    }
    for(auto& l:s.links)if(l.kind=="winch_cable"&&l.segmented){if(guides[l.a]>0)return "Cabo segmentado ainda não suporta guia.";}
    for(auto id:terminal)if(wired.contains(id))return "Não misture cabos e terminais.";
    for(const auto& g:graphs){
        std::unordered_map<int,size_t> indegree;indegree.reserve(s.parts.size());for(auto& p:s.parts)indegree.emplace(p.id,0);for(auto& [id,children]:g)for(int child:children)++indegree[child];std::vector<int> ready;ready.reserve(indegree.size());for(auto [id,degree]:indegree)if(!degree)ready.push_back(id);for(size_t i=0;i<ready.size();++i){auto it=g.find(ready[i]);if(it!=g.end())for(int child:it->second)if(--indegree[child]==0)ready.push_back(child);}if(ready.size()!=indegree.size())return "Ciclo não suportado.";
    }
    return {};
}
std::string Workshop::replace(State next){
    auto e=validate(next);if(!e.empty())return e;
    int n=1;for(auto& p:next.parts)n=std::max(n,p.id+1);
    state_=std::move(next);next_id_=n;topology_.valid=false;logistics_clock_=0;return {};
}
std::string Workshop::connect(int a,int b,std::string_view kind,double length){
    Link link{a,b,std::string(kind),length};if(one(kind,{"belt","cross_belt","chain"})){auto* pa=find(a);auto* pb=find(b);if(pa&&pb){auto d=separation(*pa,*pb);link.length=std::sqrt(dot(d,d));}}if(kind=="physical_rope")link.length*=1.12;if(kind=="winch_cable"){auto* p=find(a);if(p&&p->cable_min<=p->cable_max)link.length=std::clamp(length,p->cable_min,p->cable_max);}if(kind=="slider"){link.joint.axis=0;link.joint.lower=-.5;link.joint.upper=.5;}state_.links.push_back(std::move(link));
    auto e=validate(state_);if(!e.empty())state_.links.pop_back();else{topology_.valid=false;if(kind=="winch_guide"||kind=="winch_cable")for(auto& l:state_.links)if(l.a==a&&l.kind=="winch_cable"&&std::any_of(state_.links.begin(),state_.links.end(),[&](auto& g){return g.a==a&&g.kind=="winch_guide";}))l.route_pending=true;}return e;
}
std::vector<int> Workshop::connected(int id) const{
    if(!find(id))return {};std::vector<int> out{id};std::unordered_set<int> seen{id};
    for(size_t i=0;i<out.size();++i)for(auto& l:state_.links){int other=l.a==out[i]?l.b:l.b==out[i]?l.a:0;if(other&&seen.insert(other).second)out.push_back(other);}
    return out;
}
State Workshop::assembly(const std::vector<int>& ids) const{
    State out;std::unordered_set<int> keep(ids.begin(),ids.end());
    for(auto& p:state_.parts)if(keep.contains(p.id))out.parts.push_back(p);
    for(auto& l:state_.links)if(keep.contains(l.a)&&keep.contains(l.b)){out.links.push_back(l);out.links.back().runtime_length=0;}
    return out;
}
std::string Workshop::insert_assembly(const State& assembly,Vec3 offset,std::vector<int>& inserted){
    if(assembly.parts.empty()||!vec_ok(offset)||state_.parts.size()+assembly.parts.size()>max_parts||state_.links.size()+assembly.links.size()>max_links)return "Montagem vazia ou acima dos limites.";
    if(auto err=validate(assembly);!err.empty())return err;
    State next=state_;std::unordered_map<int,int> ids;std::vector<int> added;int id=next_id_;
    for(auto p:assembly.parts){if(id>=2147483646)return "Limite de IDs.";ids[p.id]=id;p.id=id++;p.position.x+=offset.x;p.position.y+=offset.y;p.position.z+=offset.z;added.push_back(p.id);next.parts.push_back(std::move(p));}
    for(auto l:assembly.links){l.a=ids.at(l.a);l.b=ids.at(l.b);l.runtime_length=0;next.links.push_back(std::move(l));}
    auto err=replace(std::move(next));if(err.empty())inserted=std::move(added);return err;
}
std::vector<TerrainMesh> generate_terrain(msl_context* ctx,const TerrainState& state,const std::vector<SectorKey>& keys){
    if(!ctx||keys.empty()||keys.size()>MSL_MAX_SECTORS)return {};
    std::vector<msl_sector> sectors;std::vector<msl_edit> edits;
    for(auto k:keys)sectors.push_back({k[0],k[1]});
    // Only vertices belonging to requested chunks travel to the solver.
    if(state.generator==1){std::set<SectorKey> added;for(auto k:keys)for(int x=0;x<=24;x+=2)for(int z=0;z<=24;z+=2){SectorKey vertex{k[0]+x,k[1]+z};auto it=state.edits.find(vertex);if(it!=state.edits.end()&&added.insert(vertex).second)edits.push_back({vertex[0],vertex[1],float(it->second)});}}else for(auto [k,value]:state.edits)edits.push_back({k[0],k[1],float(value)});
    std::vector<msl_vertex> vertices(keys.size()*MSL_SECTOR_VERTICES);std::vector<uint32_t> counts(keys.size());
    int result_code=state.generator==1?msl_seeded_terrain_batch(ctx,sectors.data(),sectors.size(),edits.data(),edits.size(),vertices.data(),vertices.size(),counts.data(),counts.size(),uint32_t(state.seed)):msl_terrain_batch(ctx,sectors.data(),sectors.size(),edits.data(),edits.size(),vertices.data(),vertices.size(),counts.data(),counts.size());if(result_code!=MSL_OK)return {};
    std::vector<TerrainMesh> result;result.reserve(keys.size());
    for(size_t i=0;i<keys.size();++i){auto begin=vertices.begin()+i*MSL_SECTOR_VERTICES;result.push_back({keys[i],{begin,begin+counts[i]}});if(state.climate_profile==1){for(auto& v:result.back().vertices){if(base_water(state,v.x,v.z).present)continue;auto b=biome_at(state,v.x,v.z);if(b==Biome::desert){v.r=.75f;v.g=.64f;v.b=.42f;}else if(b==Biome::tundra){v.r=.76f;v.g=.79f;v.b=.81f;}else if(b==Biome::mountain){v.r=.54f;v.g=.54f;v.b=.51f;}else if(b==Biome::forest){v.r*=.78f;v.g*=.90f;v.b*=.74f;}}}append_regional_cave(state,keys[i],result.back().vertices);}
    return result;
}
std::vector<TerrainMesh> Workshop::terrain_batch(const std::vector<SectorKey>& keys){return generate_terrain(ctx_.get(),state_.terrain,keys);}
}
