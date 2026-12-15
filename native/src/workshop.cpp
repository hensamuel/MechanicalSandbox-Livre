#include "msl/workshop.hpp"
#include <algorithm>
#include <cmath>
#include <functional>
#include <unordered_map>
#include <unordered_set>
#include <numeric>

namespace msl::app {
const std::vector<PartSpec>& catalog(){
    static const std::vector<PartSpec> list={
        {"block","Bloco",{1,1,1},2,0x8299ac,false},
        {"beam","Viga",{2,.25,.25},1,0xb1bac2,false},
        {"plate","Placa",{2,.15,2},2,0x8092a8,false},
        {"weight","Contrapeso",{.8,.8,.8},12,0x646b77,false},
        {"battery","Bateria",{.8,.5,.6},2,0x69c6a4,false},
        {"motor","Motor",{.75,.5,.75},2,0x789be7,true},
        {"gear","Engrenagem",{1,.28,1},1,0xe1b168,true},
        {"axle","Eixo",{.18,1.4,.18},.5,0xb5bec9,true},
        {"wheel","Roda",{1,1,.32},1,0x414754,true},
        {"pulley","Polia",{.8,.24,.8},.6,0xc9a586,true},
        {"sprocket","Roda dentada",{1,.28,1},1,0xc0c7ce,true},
        {"flywheel","Volante",{1.1,.2,1.1},4,0xabb9c9,true},
        {"gearbox","Caixa de redução",{.8,.5,.8},2,0x8994b1,true},
        {"brake","Freio",{.8,.3,.8},1.5,0xd17e7e,true},
        {"clutch","Embreagem",{.7,.3,.7},1,0xb9a0a2,true},
        {"planetary","Planetária",{1,.3,1},2,0xc8b1a1,true},
        {"differential","Diferencial",{.9,.5,.9},2,0x9ea1b4,true},
        {"propeller","Hélice",{1.4,.25,1.4},1,0xc3d4df,true},
        {"generator","Gerador",{.7,.5,.7},2,0x7eb9a3,true},
        {"switch","Interruptor",{.55,.25,.55},.25,0xe0ad55,false},
        {"resistor","Resistor",{.6,.2,.25},.2,0xcaac83,false},
        {"fuse","Fusível",{.55,.2,.25},.2,0xc5d8cf,false},
        {"lamp","Lâmpada",{.45,.45,.45},.25,0xf4e0a5,false},
        {"led","LED",{.25,.3,.25},.1,0x7cba90,false},
        {"diode","Diodo",{.4,.2,.2},.2,0x96a9c1,false},
        {"capacitor","Capacitor",{.45,.5,.45},.25,0x7598bc,false},
        {"circuit_node","Nó elétrico",{.25,.2,.25},.1,0xe3bd65,false},
        {"ground","Terra",{.35,.2,.35},.1,0x8f9aab,false},
        {"reservoir","Reservatório",{.8,.8,.8},2,0x79a9c5,false},
        {"pump","Bomba",{.65,.5,.65},1,0x688eb0,false},
        {"compressor","Compressor",{.8,.5,.65},2,0x8ba4bf,false},
        {"air_tank","Tanque de ar",{.8,.6,.6},1,0x95b1c8,false},
        {"valve","Válvula",{.5,.35,.5},.5,0xceb68b,false},
        {"hydraulic","Cilindro hidráulico",{.35,1.2,.35},1.5,0x95adb9,false},
        {"pneumatic","Cilindro pneumático",{.35,1.2,.35},1.5,0x9eb9ce,false},
        {"gauge","Manômetro",{.45,.5,.3},.5,0xc5d0de,false}
    };return list;
}
const PartSpec* spec(std::string_view kind){for(const auto& s:catalog())if(kind==s.kind)return &s;return nullptr;}
namespace {
bool one(std::string_view s,std::initializer_list<std::string_view> list){return std::find(list.begin(),list.end(),s)!=list.end();}
bool drive(std::string_view s){return one(s,{"shaft","gear","belt","cross_belt","chain","planet_ring","diff_left","diff_right"});}
bool source(std::string_view s){return one(s,{"battery","generator","switch","resistor","fuse","diode"});}
bool load(std::string_view s){return one(s,{"motor","lamp","led","pump","compressor"});}
bool component(std::string_view s){return source(s)||load(s)||s=="capacitor";}
int fluid_kind(std::string_view s){
    const std::array<std::string_view,8> k={"reservoir","pump","compressor","air_tank","valve","hydraulic","pneumatic","gauge"};
    auto it=std::find(k.begin(),k.end(),s);return it==k.end()?-1:int(it-k.begin());
}
bool vec_ok(Vec3 v){return std::isfinite(v.x)&&std::isfinite(v.y)&&std::isfinite(v.z)&&std::max({std::abs(v.x),std::abs(v.y),std::abs(v.z)})<=10000;}
bool bounded(double v,double lo,double hi){return std::isfinite(v)&&v>=lo&&v<=hi;}
}
Workshop::Workshop(unsigned workers):ctx_(msl_create(workers),msl_destroy){}
Part* Workshop::find(int id){for(auto& p:state_.parts)if(p.id==id)return &p;return nullptr;}
const Part* Workshop::find(int id)const{for(auto& p:state_.parts)if(p.id==id)return &p;return nullptr;}
int Workshop::add(std::string_view kind,Vec3 position){
    auto s=spec(kind);if(!s||!vec_ok(position)||state_.parts.size()>=max_parts||next_id_>1000000)return 0;
    Part p;p.id=next_id_++;p.kind=kind;p.position=position;p.dimensions=s->size;p.mass=s->mass;
    p.air=one(kind,{"compressor","air_tank","pneumatic"});
    if(p.air)p.pressure_limit=300;
    if(kind=="air_tank")p.fluid_volume=0;
    state_.parts.push_back(p);return p.id;
}
bool Workshop::erase(int id){
    auto n=state_.parts.size();std::erase_if(state_.parts,[&](const Part& p){return p.id==id;});
    std::erase_if(state_.links,[&](const Link& l){return l.a==id||l.b==id;});return state_.parts.size()!=n;
}
void Workshop::clear(){state_=State{};next_id_=1;}
std::string Workshop::validate(const State& s){
    if(s.parts.size()>max_parts||s.links.size()>max_links||!bounded(s.gravity,0,30))return "Limite ou gravidade inválida.";
    std::unordered_map<int,const Part*> by;
    for(const auto& p:s.parts){
        if(!spec(p.kind)||p.id<=0||p.id>1000000||!by.emplace(p.id,&p).second||
           !vec_ok(p.position)||!vec_ok(p.rotation)||!vec_ok(p.dimensions)||
           !bounded(p.dimensions.x,.01,100)||!bounded(p.dimensions.y,.01,100)||!bounded(p.dimensions.z,.01,100)||
           !bounded(p.mass,.1,1000)||!bounded(p.scale,.1,10)||!bounded(p.target_rpm,-600,600)||
           !bounded(p.voltage,1,48)||!bounded(p.capacity,1,1000000)||!bounded(p.charge,0,p.capacity)||
           !bounded(p.resistance,.1,1000)||!bounded(p.internal_resistance,.02,1000)||
           !bounded(p.capacitance,.00001,1000)||!bounded(p.cap_voltage,-48,48)||!bounded(p.current_limit,.1,100)||
           !bounded(p.torque_limit,0,1500)||!bounded(p.efficiency,0,1)||!bounded(p.gear_ratio,-100,100)||
           !bounded(p.thrust,0,250)||!bounded(p.pressure_limit,10,2000)||!bounded(p.flow_limit,.01,2)||
           !bounded(p.fluid_capacity,.1,20)||!bounded(p.fluid_volume,0,p.fluid_capacity)||!bounded(p.stroke,.05,2)||
           !bounded(p.area,.0001,.01)||!bounded(p.extension,0,p.stroke)||!bounded(p.diff_bias,-1,1)||
           p.teeth<4||p.teeth>128||p.sun_teeth<1||p.ring_teeth<1||p.channel<0||p.channel>8)return "Peça ou propriedade inválida.";
    }
    std::unordered_set<std::string> unique,ports;
    std::unordered_set<int> wired,terminal;
    std::array<std::unordered_map<int,std::vector<int>>,3> graphs;
    for(const auto& l:s.links){
        if(!by.contains(l.a)||!by.contains(l.b)||l.a==l.b||!bounded(l.length,0,10000))return "Conexão inválida.";
        auto a=by[l.a],b=by[l.b];auto k=std::string_view(l.kind);
        auto port=[&](int id,std::string_view name){return ports.insert(std::to_string(id)+":"+std::string(name)).second;};
        if(!unique.insert(std::to_string(l.a)+":"+std::to_string(l.b)+":"+l.kind).second)return "Conexão duplicada.";
        if(drive(k)){
            if(!spec(a->kind)->rotor||!spec(b->kind)->rotor||b->kind=="motor")return "Transmissão incompatível.";
            if(k=="planet_ring"&&b->kind!="planetary")return "Coroa requer planetária.";
            if(one(k,{"diff_left","diff_right"})&&(a->kind!="differential"||!port(l.a,k)))return "Saída diferencial inválida.";
            if(k=="gear"&&(!one(a->kind,{"gear","sprocket"})||!one(b->kind,{"gear","sprocket"})))return "Escolha duas engrenagens.";
            if(!port(l.b,k=="planet_ring"?"ring":"drive"))return "Entrada mecânica ocupada.";
            graphs[0][l.a].push_back(l.b);
        }else if(k=="wire"){
            if(!source(a->kind)||!(source(b->kind)||load(b->kind)))return "Cabo incompatível.";
            wired.insert(l.a);wired.insert(l.b);graphs[1][l.a].push_back(l.b);
        }else if(one(k,{"terminal_p","terminal_n"})){
            if(!component(a->kind)||!one(b->kind,{"ground","circuit_node"})||!port(l.a,k))return "Terminal inválido.";
            terminal.insert(l.a);
        }else if(k=="hose"){
            bool compatible=(a->kind=="reservoir"&&b->kind=="pump")||
                (one(a->kind,{"pump","compressor","air_tank","valve"})&&one(b->kind,{"air_tank","valve","hydraulic","pneumatic","gauge"}));
            if(!compatible||a->air!=b->air||!port(l.b,"hose"))return "Mangueira incompatível.";
            graphs[2][l.a].push_back(l.b);
        }else if(k=="fluid_actuator"){
            if(!one(a->kind,{"hydraulic","pneumatic"})||!port(l.a,k))return "Haste incompatível.";
        }else if(!one(k,{"rope","spring","signal"}))return "Conexão ainda não suportada na oficina C++.";
    }
    for(auto id:terminal)if(wired.contains(id))return "Não misture cabos e terminais.";
    for(const auto& g:graphs){
        std::unordered_map<int,int> marks;
        std::function<bool(int)> dfs=[&](int i){if(marks[i]==1)return false;if(marks[i]==2)return true;marks[i]=1;
            auto it=g.find(i);if(it!=g.end())for(int j:it->second)if(!dfs(j))return false;marks[i]=2;return true;};
        for(auto& p:s.parts)if(!dfs(p.id))return "Ciclo não suportado.";
    }
    return {};
}
std::string Workshop::replace(State next){
    auto e=validate(next);if(!e.empty())return e;
    int n=1;for(auto& p:next.parts)n=std::max(n,p.id+1);
    state_=std::move(next);next_id_=n;return {};
}
std::string Workshop::connect(int a,int b,std::string_view kind,double length){
    state_.links.push_back({a,b,std::string(kind),length});
    auto e=validate(state_);if(!e.empty())state_.links.pop_back();return e;
}
bool Workshop::step(double dt,const std::array<double,8>& channels){
    if(!ctx_||!bounded(dt,0,1))return false;
    for(auto x:channels)if(!bounded(x,-1,1))return false;
    auto& p=state_.parts;size_t n=p.size();
    std::unordered_map<int,size_t> ix;ix.reserve(n);for(size_t i=0;i<n;++i)ix[p[i].id]=i;
    std::vector<std::vector<size_t>> wires(n);
    std::vector<int> pos(n,-2),neg(n,-2),hose(n,-1),actuator(n,-1);
    for(const auto& l:state_.links){
        size_t a=ix.at(l.a),b=ix.at(l.b);
        if(l.kind=="wire")wires[b].push_back(a);
        if(l.kind=="terminal_p")pos[a]=int(b);
        if(l.kind=="terminal_n")neg[a]=int(b);
        if(l.kind=="hose")hose[b]=int(a);
        if(l.kind=="fluid_actuator")actuator[a]=int(b);
    }
    auto command=[&](const Part& q){return q.channel?channels[size_t(q.channel-1)]:1.;};
    for(auto& q:p){q.power=0;q.amps=0;q.measured_voltage=0;}
    // The directional wire path is re-evaluated after every fuse/charge change.
    std::function<bool(size_t,std::vector<size_t>&,std::vector<bool>&)> path=[&](size_t i,std::vector<size_t>& route,std::vector<bool>& seen){
        auto& q=p[i];if(seen[i])return false;seen[i]=true;
        if(!q.enabled)return false;
        if((q.kind=="battery"&&q.charge>0)||(q.kind=="generator"&&std::abs(q.rpm)>10)){route.push_back(i);return true;}
        for(auto j:wires[i])if(path(j,route,seen)){route.push_back(i);return true;}
        return false;
    };
    for(size_t i=0;i<n;++i)if(load(p[i].kind)&&p[i].enabled&&!wires[i].empty()){
        std::vector<size_t> route;std::vector<bool> seen(n,false);if(!path(i,route,seen))continue;
        auto& q=p[i];auto& src=p[route.front()];double volts=src.kind=="battery"?src.voltage:std::clamp(std::abs(src.rpm)*src.voltage/120.,0.,48.);
        double r=0;for(auto j:route){if(p[j].kind=="resistor")r+=p[j].resistance;if(p[j].kind=="diode")volts=std::max(0.,volts-.7);}
        double amps=volts/(q.resistance+r)*(q.kind=="lamp"?1.:std::abs(command(q)));bool tripped=false;
        for(auto j:route)if(j!=i&&j!=route.front()){p[j].amps+=amps;if(p[j].kind=="fuse"&&p[j].amps>p[j].current_limit){p[j].enabled=false;tripped=true;}}
        if(!tripped){q.amps=amps;q.measured_voltage=volts*q.resistance/(q.resistance+r);q.power=std::clamp(q.measured_voltage/12.,0.,4.);
            src.amps+=amps;if(src.kind=="battery")src.charge=std::max(0.,src.charge-volts*amps*dt);}
    }
    std::vector<int> nodes(n,-2),ends;std::vector<size_t> elements,non_ground;
    std::vector<double> initial,models,out;
    for(size_t i=0;i<n;++i)if(pos[i]>=0&&neg[i]>=0){
        for(int j:{pos[i],neg[i]})if(nodes[j]==-2){
            if(p[j].kind=="ground")nodes[j]=-1;
            else{nodes[j]=int(initial.size());initial.push_back(p[j].node_voltage);non_ground.push_back(size_t(j));}
        }
        auto& q=p[i];double g=1e-8,e=0,gon=1e-8,eon=0,threshold=0;
        if(q.enabled){
            if(q.kind=="battery"&&q.charge>0){g=1/std::max(q.internal_resistance,.02);e=q.voltage;}
            else if(q.kind=="generator"&&std::abs(q.rpm)>10){g=1/std::max(q.internal_resistance,.02);e=std::clamp(std::abs(q.rpm)*q.voltage/120.,0.,48.);}
            else if(q.kind=="capacitor"){g=q.capacitance/std::max(dt,.001);e=q.cap_voltage;}
            else if(one(q.kind,{"switch","fuse"}))g=50;
            else if(one(q.kind,{"resistor","lamp"}))g=1/q.resistance;
            else if(q.kind=="diode"){gon=20;eon=.7;threshold=.7;}
            else if(q.kind=="led"){gon=1/q.resistance;eon=2;threshold=2;}
            else if(load(q.kind))g=std::max(std::abs(command(q)),.000001)/q.resistance;
        }
        if(!one(q.kind,{"diode","led"})){gon=g;eon=e;}
        ends.insert(ends.end(),{nodes[pos[i]],nodes[neg[i]]});models.insert(models.end(),{g,e,gon,eon,threshold});elements.push_back(i);
    }
    if(!elements.empty()){
        if(initial.size()>32)return false;
        out.resize(initial.size()+2*elements.size());
        if(msl_circuit_step(ctx_.get(),initial.data(),initial.size(),ends.data(),models.data(),elements.size(),out.data(),out.size())!=MSL_OK)return false;
        for(size_t i=0;i<non_ground.size();++i)p[non_ground[i]].node_voltage=p[non_ground[i]].measured_voltage=out[i];
        for(size_t i=0;i<elements.size();++i){
            auto& q=p[elements[i]];int a=ends[2*i],b=ends[2*i+1];double v=(a<0?0:out[a])-(b<0?0:out[b]);
            double current=out[initial.size()+2*i]*(v-out[initial.size()+2*i+1]);q.measured_voltage=v;q.amps=std::abs(current);
            if(q.kind=="capacitor"&&q.enabled)q.cap_voltage=std::clamp(v,-48.,48.);
            else if(q.kind=="battery"&&q.enabled)q.charge=std::clamp(q.charge+current*q.voltage*dt,0.,q.capacity);
            else if(q.kind=="fuse"&&q.amps>q.current_limit)q.enabled=false;
            else if(load(q.kind)&&q.enabled)q.power=q.kind=="led"?std::clamp(std::max(0.,current)*q.resistance/10.,0.,1.):(q.amps>1e-5?std::clamp(std::abs(v)/12.,0.,4.):0.);
        }
    }
    std::vector<int> fids(n,-1),fi;std::vector<size_t> fp;std::vector<double> fv,fo;
    for(size_t i=0;i<n;++i)if(fluid_kind(p[i].kind)>=0){fids[i]=int(fp.size());fp.push_back(i);}
    for(auto i:fp){
        auto& q=p[i];int flags=q.enabled?1:0;
        if(actuator[i]>=0){flags|=2;auto d=p[actuator[i]].position;double dx=d.x-q.position.x,dy=d.y-q.position.y,dz=d.z-q.position.z;if(dx*dx+dy*dy+dz*dz>=1e-6)flags|=4;}
        fi.insert(fi.end(),{hose[i]<0?-1:fids[hose[i]],fluid_kind(q.kind),flags});
        fv.insert(fv.end(),{q.fluid_volume,q.fluid_capacity,q.pressure,q.pressure_limit,q.flow_limit,q.power,command(q),q.extension,q.stroke,q.area});
    }
    if(!fp.empty()){
        fo.resize(fp.size()*3);if(msl_fluid_step(ctx_.get(),fi.data(),fv.data(),fp.size(),dt,fo.data(),fo.size())!=MSL_OK)return false;
        for(size_t i=0;i<fp.size();++i){auto& q=p[fp[i]];q.pressure=fo[i*3];q.fluid_volume=fo[i*3+1];q.extension=fo[i*3+2];}
    }
    mechanical_.assign(n,msl_mech_node{});mechanical_out_.resize(n);
    for(size_t i=0;i<n;++i){
        auto& q=p[i];auto& m=mechanical_[i];m.parent=m.ring=-1;m.branches=0;m.ratio=1;m.previous_rpm=q.rpm;m.efficiency=q.efficiency;
        m.sun_teeth=q.sun_teeth;m.ring_teeth=q.ring_teeth;m.diff_bias=q.diff_bias;
        if(q.kind=="motor"&&q.enabled){m.flags|=MSL_MECH_MOTOR;m.base_rpm=q.target_rpm*command(q)*q.power;m.motor_torque=q.torque_limit*std::clamp(q.power,0.,4.)*std::abs(command(q));}
        if(q.kind=="planetary")m.flags|=MSL_MECH_PLANETARY;
        if(q.kind=="flywheel")m.flags|=MSL_MECH_FLYWHEEL;
    }
    for(const auto& l:state_.links)if(drive(l.kind)){
        size_t a=ix.at(l.a),b=ix.at(l.b);auto& m=mechanical_[b];auto& q=p[b];auto& src=p[a];++mechanical_[a].branches;
        if(l.kind=="planet_ring"){m.ring=int(a);continue;}
        m.parent=int(a);
        if(l.kind=="diff_left")m.diff_sign=1;
        if(l.kind=="diff_right")m.diff_sign=-1;
        if(one(l.kind,{"gear","belt","cross_belt","chain"})&&one(src.kind,{"gear","sprocket","pulley"})&&one(q.kind,{"gear","sprocket","pulley"}))
            m.ratio=double(src.teeth)*src.scale/(double(q.teeth)*q.scale);
        if(one(l.kind,{"gear","cross_belt"}))m.ratio*=-1;
        if(q.kind=="gearbox")m.ratio*=q.gear_ratio;
        if(q.kind=="brake")m.ratio*=1-std::clamp(std::abs(command(q)),0.,1.);
        if(q.kind=="clutch"&&(!q.enabled||std::abs(command(q))<.1))m.ratio=0;
    }
    for(auto& m:mechanical_)m.branches=std::max(1u,m.branches);
    if(msl_mechanical_step(ctx_.get(),mechanical_.data(),n,mechanical_out_.data(),n)!=MSL_OK)return false;
    for(size_t i=0;i<n;++i){p[i].rpm=mechanical_out_[i].rpm;p[i].torque=mechanical_out_[i].torque;p[i].phase=std::fmod(p[i].phase+p[i].rpm*6.283185307179586/60*dt,6.283185307179586);}
    return true;
}
}
