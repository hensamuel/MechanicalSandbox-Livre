#include "msl/workshop.hpp"
#include <algorithm>
#include <cmath>
#include <functional>
#include <unordered_map>
#include <unordered_set>
#include <numeric>
#include <sstream>
#include <cstdlib>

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
        {"gauge","Manômetro",{.45,.5,.3},.5,0xc5d0de,false},
        {"lever","Alavanca",{.6,.22,.6},.3,0x65778a,false},
        {"button","Botão",{.45,.25,.45},.2,0xc85e54,false},
        {"pot","Potenciômetro",{.45,.25,.45},.2,0x788a9c,false},
        {"comparator","Comparador",{.6,.25,.45},.2,0x6e9d86,false},
        {"signal_math","Operação analógica",{.6,.25,.45},.2,0x8f84ac,false},
        {"timer","Temporizador",{.5,.3,.5},.3,0xb19be1,false},
        {"logic","Porta lógica",{.5,.3,.5},.3,0x9c8ee1,false},
        {"pwm","Gerador PWM",{.5,.25,.5},.2,0x8f84ac,false},
        {"counter","Contador",{.5,.3,.5},.2,0x8f84ac,false},
        {"filter","Filtro RC de sinal",{.5,.25,.5},.2,0x8f84ac,false},
        {"controller","Controlador",{.8,.3,.55},.4,0x66857e,false},
        {"relay","Relé",{.5,.3,.25},.2,0xd2a368,false},
        {"transistor","Transistor",{.48,.28,.35},.2,0x58636c,false},
        {"display","Display",{.85,.45,.25},.5,0x364451,false},
        {"meter","Amperímetro",{.85,.45,.25},.5,0x364451,false},
        {"voltmeter","Voltímetro",{.85,.45,.25},.5,0x364451,false},
        {"torque_meter","Medidor de torque",{.85,.45,.25},.5,0x364451,false},
        {"speed_sensor","Sensor velocidade",{.45,.3,.45},.2,0x5ebbc5,false},
        {"tilt_sensor","Sensor inclinação",{.45,.3,.45},.2,0x5ebbc5,false},
        {"accel_sensor","Sensor aceleração",{.42,.28,.42},.2,0x5ebbc5,false},
        {"gyro_sensor","Sensor rotação",{.42,.28,.42},.2,0x68a6c6,false},
        {"altitude_sensor","Sensor altitude",{.42,.28,.42},.2,0x88b9ab,false},
        {"thruster","Propulsor",{.55,.9,.55},1.5,0xda886f,false},
        {"bevel","Engrenagem cônica",{1,.45,1},1,0xd9b376,true},
        {"worm","Sem-fim",{.55,1,.55},.8,0xa9b7c2,true},
        {"damper","Amortecedor",{.35,.9,.35},1.2,0x7d9bad,false},
        {"strut","Suspensão telescópica",{.32,.48,.32},1.2,0xbc995e,false},
        {"wheel_hub","Manga de eixo",{.24,.32,.28},.8,0x8594a4,false},
        {"sensor","Sensor distância",{0.45,0.35,0.45},0.3,0x5ebbc5,false},
        {"servo","Servo",{0.65,0.45,0.65},1.0,0xbc91e6,false},
        {"spring","Mola",{0.35,0.85,0.35},0.5,0xb6d1d9,false},
        {"piston","Atuador",{0.35,1.2,0.35},1.5,0x95adb9,false},
        {"wing","Asa",{2,0.12,0.65},0.5,0xd0d8df,false},
        {"float","Flutuador",{1.6,0.55,0.55},0.5,0x80c5d8,false},
        {"tube","Tubo",{0.3,1.8,0.3},0.6,0xa0aeba,false},
        {"camera","Câmera",{0.55,0.4,0.6},0.4,0x546779,false},
        {"track","Esteira de tração",{0.5,0.65,1.8},3.0,0x46505b,true},
        {"rack","Cremalheira",{0.35,0.30,1.8},0.8,0xb8c4ce,true},
        {"crank","Manivela excêntrica",{0.9,0.25,0.9},1.0,0xc6a477,true},
        {"drill","Broca de escavação",{0.8,1.3,0.8},2.5,0xb2a17e,true},
        {"rubble","Fragmento de rocha",{0.55,0.48,0.60},3.0,0x969187,false},
        {"gripper","Garra elétrica",{0.9,0.35,0.65},2.0,0xbca16e,false},
        {"bucket","Caçamba aberta",{1.4,0.85,1.5},3.0,0xb69b66,false},
        {"conveyor","Esteira transportadora",{1.2,0.55,2.5},4.0,0x697a85,true},
        {"winch","Guincho mecânico",{0.95,0.65,0.85},3.5,0x8995a0,true},
        {"hook","Gancho de içamento",{0.35,0.55,0.30},0.6,0xc6ae76,false},
        {"water_pump","Bomba de água ambiental",{0.8,0.7,0.7},3.0,0x578b9d,true},
        {"water_port","Terminal de captação / descarga",{0.35,0.3,0.35},0.5,0x94b4c1,false},
        {"water_sensor","Sensor de profundidade de água",{0.42,0.28,0.42},0.2,0x5796b8,false}
    };return list;
}
const PartSpec* spec(std::string_view kind){for(const auto& s:catalog())if(kind==s.kind)return &s;return nullptr;}
namespace {
bool one(std::string_view s,std::initializer_list<std::string_view> list){return std::find(list.begin(),list.end(),s)!=list.end();}
bool drive(std::string_view s){return one(s,{"shaft","gear","belt","cross_belt","chain","planet_ring","diff_left","diff_right","bevel_drive","worm_drive"});}
bool source(std::string_view s){return one(s,{"battery","generator","switch","resistor","fuse","diode","relay"});}
bool load(std::string_view s){return one(s,{"motor","lamp","led","pump","compressor","thruster","servo","piston","gripper"});}
bool component(std::string_view s){return source(s)||load(s)||s=="capacitor"||s=="transistor";}
int fluid_kind(std::string_view s){
    const std::array<std::string_view,8> k={"reservoir","pump","compressor","air_tank","valve","hydraulic","pneumatic","gauge"};
    auto it=std::find(k.begin(),k.end(),s);return it==k.end()?-1:int(it-k.begin());
}
bool vec_ok(Vec3 v){return std::isfinite(v.x)&&std::isfinite(v.y)&&std::isfinite(v.z)&&std::max({std::abs(v.x),std::abs(v.y),std::abs(v.z)})<=10000;}
bool bounded(double v,double lo,double hi){return std::isfinite(v)&&v>=lo&&v<=hi;}
}
bool physical_joint(std::string_view kind){return one(kind,{"weld","hinge","pin","slider","suspension","servo_joint"});}
double spring_force(double length,double rest,double speed,double stiffness,double damping,double limit,bool tension_only){
    if(!std::isfinite(length)||!std::isfinite(rest)||!std::isfinite(speed)||!std::isfinite(stiffness)||!std::isfinite(damping)||!std::isfinite(limit)||limit<0)return 0;
    return -std::clamp((length-rest)*stiffness+speed*damping,tension_only?0.:-limit,limit);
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
Part* Workshop::find(int id){for(auto& p:state_.parts)if(p.id==id)return &p;return nullptr;}
const Part* Workshop::find(int id)const{for(auto& p:state_.parts)if(p.id==id)return &p;return nullptr;}
int Workshop::add(std::string_view kind,Vec3 position){
    auto s=spec(kind);if(!s||!vec_ok(position)||state_.parts.size()>=max_parts||next_id_>1000000)return 0;
    Part p;p.id=next_id_++;p.kind=kind;p.position=position;p.dimensions=s->size;p.mass=s->mass;
    p.air=one(kind,{"compressor","air_tank","pneumatic"});
    if(p.air)p.pressure_limit=300;
    if(kind=="button"){p.control_min=0;p.control_max=1;}
    if(kind=="altitude_sensor")p.gain=50;
    if(kind=="sensor")p.gain=10;
    if(kind=="water_sensor")p.gain=4;
    if(kind=="rubble")p.anchored=false;
    if(kind=="gyro_sensor")p.gain=180;
    if(kind=="air_tank")p.fluid_volume=0;
    state_.parts.push_back(p);return p.id;
}
bool Workshop::erase(int id){
    auto n=state_.parts.size();std::erase_if(state_.parts,[&](const Part& p){return p.id==id;});
    std::erase_if(state_.links,[&](const Link& l){return l.a==id||l.b==id;});return state_.parts.size()!=n;
}
void Workshop::clear(){state_=State{};next_id_=1;}
std::string Workshop::validate(const State& s){
    if(auto error=validate_terrain(s.terrain);!error.empty())return error;
    if(s.parts.size()>max_parts||s.links.size()>max_links||!bounded(s.gravity,0,30)||!vec_ok(s.wind)||s.weather<0||s.weather>2||!bounded(s.hour,0,24)||!bounded(s.day_minutes,1,60)||!bounded(s.snap_step,.05,5)||s.performance<0||s.performance>2||s.extra_json.size()>4194304)return "Limite ou gravidade inválida.";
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
           p.teeth<4||p.teeth>128||p.sun_teeth<1||p.ring_teeth<1||p.channel<0||p.channel>8||
           !bounded(p.period,.05,60)||!bounded(p.duty,0,1)||!bounded(p.threshold,-1,1)||!bounded(p.gain,-1000,1000)||!bounded(p.bias,-1,1)||
           !bounded(p.control_min,-1,1)||!bounded(p.control_max,p.control_min,1)||!bounded(p.control_rest,p.control_min,p.control_max)||
           !bounded(p.spring_rate,1,10000)||!bounded(p.damping,0,1000)||!bounded(p.suspension_travel,.05,2)||!bounded(p.suspension_force,1,5000)||
           !bounded(p.camera_fov,20,120)||!bounded(p.camera_tilt,-90,90)||!bounded(p.tooth_pitch,.005,.5)||!bounded(p.gear_thickness,.05,2)||!bounded(p.tooth_depth,.01,.5)||
           !bounded(p.durability,1,10000)||!bounded(p.health,0,p.durability)||!bounded(p.drill_radius,.5,8)||!bounded(p.drill_rate,.01,10)||
           !bounded(p.pump_rate,.001,10)||!bounded(p.pump_head,.1,100)||!bounded(p.grip_reach,.1,5)||!bounded(p.grip_force,1,5000)||!bounded(p.cargo_limit,.1,1000)||
           !bounded(p.drum_radius,.05,2)||!bounded(p.cable_min,.1,100)||!bounded(p.cable_max,p.cable_min,100)||!bounded(p.cable_strength,1,10000)||
           !bounded(p.linear_travel,.05,5)||!bounded(p.crank_radius,.01,2)||!bounded(p.servo_range,1,180)||!bounded(p.servo_torque,1,1500)||
           !bounded(p.friction,0,2)||!bounded(p.bounce,0,1)||!bounded(p.roughness,-1,1)||!bounded(p.metallic,-1,1)||p.worm_starts<1||p.worm_starts>8||p.name.size()>256||p.finish_color.size()>16||p.extra_json.size()>65536||
           !bounded(p.control,-1,1)||p.logic_mode<0||p.logic_mode>3||p.count_limit<1||p.count_limit>1000||p.program.size()>4096)return "Peça ou propriedade inválida.";
    }
    std::unordered_set<std::string> unique,ports;
    std::unordered_set<int> wired,terminal;
    std::array<std::unordered_map<int,std::vector<int>>,4> graphs;
    std::unordered_map<int,int> signal_count;
    std::unordered_set<int> circuit_nodes;
    int ropes=0;std::unordered_map<int,int> guides;
    for(const auto& l:s.links){
        if(!by.contains(l.a)||!by.contains(l.b)||l.a==l.b||!bounded(l.length,l.kind=="linear_drive"?-10000:0,10000)||l.rope_segments<0||l.rope_segments>12||(l.rope_segments>0&&l.rope_segments<3)||l.cable_nodes<3||l.cable_nodes>12||!bounded(l.rope_radius,.025,.12)||!bounded(l.rope_density,.05,.8)||!bounded(l.cable_radius,.025,.09)||l.extra_json.size()>65536)return "Conexão inválida.";
        auto a=by[l.a],b=by[l.b];auto k=std::string_view(l.kind);
        auto port=[&](int id,std::string_view name){return ports.insert(std::to_string(id)+":"+std::string(name)).second;};
        if(!unique.insert(std::to_string(l.a)+":"+std::to_string(l.b)+":"+l.kind).second)return "Conexão duplicada.";
        if(drive(k)){
            if(!spec(a->kind)->rotor||!spec(b->kind)->rotor||b->kind=="motor")return "Transmissão incompatível.";
            if(k=="planet_ring"&&b->kind!="planetary")return "Coroa requer planetária.";
            if(one(k,{"diff_left","diff_right"})&&(a->kind!="differential"||!port(l.a,k)))return "Saída diferencial inválida.";
            if(k=="gear"&&(!one(a->kind,{"gear","sprocket"})||!one(b->kind,{"gear","sprocket"})))return "Escolha duas engrenagens.";
            if(k=="bevel_drive"&&(a->kind!="bevel"||b->kind!="bevel"))return "Escolha engrenagens cônicas.";
            if(k=="worm_drive"&&(a->kind!="worm"||!one(b->kind,{"gear","sprocket"})))return "Sem-fim requer engrenagem.";
            if(!port(l.b,k=="planet_ring"?"ring":"drive"))return "Entrada mecânica ocupada.";
            graphs[0][l.a].push_back(l.b);
        }else if(k=="wire"){
            if(!source(a->kind)||!(source(b->kind)||load(b->kind)))return "Cabo incompatível.";
            wired.insert(l.a);wired.insert(l.b);graphs[1][l.a].push_back(l.b);
        }else if(one(k,{"terminal_p","terminal_n"})){
            if(!component(a->kind)||!one(b->kind,{"ground","circuit_node"})||!port(l.a,k))return "Terminal inválido.";
            terminal.insert(l.a);circuit_nodes.insert(l.b);if(circuit_nodes.size()>32)return "Limite de 32 nós elétricos.";
        }else if(k=="hose"){
            bool compatible=(a->kind=="reservoir"&&b->kind=="pump")||
                (one(a->kind,{"pump","compressor","air_tank","valve"})&&one(b->kind,{"air_tank","valve","hydraulic","pneumatic","gauge"}));
            if(!compatible||a->air!=b->air||!port(l.b,"hose"))return "Mangueira incompatível.";
            graphs[2][l.a].push_back(l.b);
        }else if(k=="fluid_actuator"){
            if(!one(a->kind,{"hydraulic","pneumatic"})||!port(l.a,k))return "Haste incompatível.";
        }else if(k=="signal"){
            bool from=spec(a->kind)->rotor||one(a->kind,{"battery","switch","timer","logic","resistor","fuse","relay","lever","button","pot","comparator","signal_math","speed_sensor","tilt_sensor","accel_sensor","gyro_sensor","altitude_sensor","pwm","counter","filter","gauge","hydraulic","pneumatic","controller","circuit_node","ground","capacitor","transistor","sensor","water_sensor","servo","piston"});
            bool to=one(b->kind,{"display","meter","voltmeter","torque_meter","logic","relay","motor","thruster","brake","clutch","comparator","signal_math","led","pump","compressor","valve","hydraulic","pneumatic","pwm","counter","filter","controller","transistor","servo","piston","gripper","water_pump"});
            if(!from||!to)return "Porta de sinal incompatível.";
            int count=++signal_count[l.b];if((b->kind=="controller"&&count>4)||(!one(b->kind,{"logic","signal_math","controller"})&&count>1))return "Entradas de sinal ocupadas.";
            graphs[3][l.a].push_back(l.b);
        }else if(physical_joint(k)){
            auto& j=l.joint;double range=k=="slider"?10:179;
            if(j.axis<0||j.axis>2||!vec_ok(j.pivot)||std::max({std::abs(j.pivot.x),std::abs(j.pivot.y),std::abs(j.pivot.z)})>10||!bounded(j.lower,-range,range)||!bounded(j.upper,j.lower,range)||!bounded(j.break_distance,.05,2)||!bounded(j.break_impulse,5,2000))return "Parâmetros de junta inválidos.";
            if(k=="suspension"&&(a->kind!="strut"||b->kind!="wheel_hub"||!port(l.a,"strut")||!port(l.b,"hub")||l.length<.12||l.length>2.5))return "Suspensão incompatível.";
            if(k=="servo_joint"&&(a->kind!="servo"||!port(l.a,"servo_out")||!port(l.b,"servo_in")))return "Servo incompatível.";
            auto first=std::min(l.a,l.b),second=std::max(l.a,l.b);if(!port(first,"joint:"+std::to_string(second)))return "Já existe junta física entre estas peças.";
        }else if(k=="actuator"){if(a->kind!="piston"||!port(l.a,k))return "Atuador incompatível.";
        }else if(k=="linear_drive"){if(!one(a->kind,{"rack","crank"})||!port(l.a,k))return "Saída linear incompatível.";
        }else if(k=="physical_rope"){if(++ropes>4||l.length<.5||l.length>13.44)return "Corda física excede limite.";
        }else if(k=="winch_cable"){if(a->kind!="winch"||!port(l.a,k)||l.length<a->cable_min||l.length>a->cable_max)return "Cabo de guincho inválido.";
        }else if(k=="winch_guide"){if(a->kind!="winch"||b->kind!="pulley"||++guides[l.a]>3)return "Guia incompatível.";
        }else if(one(k,{"water_intake","water_outlet"})){if(a->kind!="water_pump"||b->kind!="water_port"||!port(l.a,k)||!port(l.b,"water_port"))return "Terminal de água incompatível.";
        }else if(k=="damper"&&a->kind!="damper")return "Origem deve ser amortecedor.";
        else if(!one(k,{"rope","spring","damper"}))return "Conexão inválida.";
    }
    int segmented=0;for(auto& l:s.links)if(l.kind=="winch_cable"&&l.segmented){if(++segmented>2||guides[l.a]>0)return "Cabo segmentado não suporta guia ou mais de dois cabos.";}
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
    Link link{a,b,std::string(kind),length};if(kind=="physical_rope")link.length*=1.12;if(kind=="winch_cable"){auto* p=find(a);if(p&&p->cable_min<=p->cable_max)link.length=std::clamp(length,p->cable_min,p->cable_max);}if(kind=="slider"){link.joint.axis=0;link.joint.lower=-.5;link.joint.upper=.5;}state_.links.push_back(std::move(link));
    auto e=validate(state_);if(!e.empty())state_.links.pop_back();return e;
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
    for(auto p:assembly.parts){if(id>1000000)return "Limite de IDs.";ids[p.id]=id;p.id=id++;p.position.x+=offset.x;p.position.y+=offset.y;p.position.z+=offset.z;added.push_back(p.id);next.parts.push_back(std::move(p));}
    for(auto l:assembly.links){l.a=ids.at(l.a);l.b=ids.at(l.b);l.runtime_length=0;next.links.push_back(std::move(l));}
    auto err=replace(std::move(next));if(err.empty())inserted=std::move(added);return err;
}
bool Workshop::translate(const std::vector<int>& ids,Vec3 offset){
    if(ids.empty()||!vec_ok(offset))return false;State next=state_;std::unordered_set<int> keep(ids.begin(),ids.end());for(auto& p:next.parts)if(keep.contains(p.id)){p.position.x+=offset.x;p.position.y+=offset.y;p.position.z+=offset.z;}return replace(std::move(next)).empty();
}
bool Workshop::rotate_group(const std::vector<int>& ids,int axis,double rad){
    if(ids.empty()||axis<0||axis>2||!std::isfinite(rad))return false;State next=state_;std::unordered_set<int> keep(ids.begin(),ids.end());Vec3 center{};int count=0;
    for(auto& p:next.parts)if(keep.contains(p.id)){center.x+=p.position.x;center.y+=p.position.y;center.z+=p.position.z;++count;}if(!count)return false;
    center={center.x/count,center.y/count,center.z/count};double s=std::sin(rad),c=std::cos(rad);
    for(auto& p:next.parts)if(keep.contains(p.id)){double a[3]={p.position.x-center.x,p.position.y-center.y,p.position.z-center.z};int i=(axis+1)%3,j=(axis+2)%3;double x=a[i];a[i]=c*x-s*a[j];a[j]=s*x+c*a[j];p.position={a[0]+center.x,a[1]+center.y,a[2]+center.z};
        if(axis==0)p.rotation.x+=rad;else if(axis==1)p.rotation.y+=rad;else p.rotation.z+=rad;}
    return replace(std::move(next)).empty();
}
std::vector<TerrainMesh> generate_terrain(msl_context* ctx,const TerrainState& state,const std::vector<SectorKey>& keys){
    if(!ctx||keys.empty()||keys.size()>MSL_MAX_SECTORS)return {};
    std::vector<msl_sector> sectors;std::vector<msl_edit> edits;
    for(auto k:keys)sectors.push_back({k[0],k[1]});
    for(auto [k,value]:state.edits)edits.push_back({k[0],k[1],float(value)});
    std::vector<msl_vertex> vertices(keys.size()*MSL_SECTOR_VERTICES);std::vector<uint32_t> counts(keys.size());
    if(msl_terrain_batch(ctx,sectors.data(),sectors.size(),edits.data(),edits.size(),vertices.data(),vertices.size(),counts.data(),counts.size())!=MSL_OK)return {};
    std::vector<TerrainMesh> result;result.reserve(keys.size());
    for(size_t i=0;i<keys.size();++i){auto begin=vertices.begin()+i*MSL_SECTOR_VERTICES;result.push_back({keys[i],{begin,begin+counts[i]}});}
    return result;
}
std::vector<TerrainMesh> Workshop::terrain_batch(const std::vector<SectorKey>& keys){return generate_terrain(ctx_.get(),state_.terrain,keys);}
bool Workshop::step(double dt,const std::array<double,8>& channels){
    if(!ctx_||!bounded(dt,0,1))return false;
    for(auto x:channels)if(!bounded(x,-1,1))return false;
    auto& p=state_.parts;size_t n=p.size();
    std::unordered_map<int,size_t> ix;ix.reserve(n);for(size_t i=0;i<n;++i)ix[p[i].id]=i;
    std::vector<std::vector<size_t>> wires(n),inputs(n);
    std::vector<int> pos(n,-2),neg(n,-2),hose(n,-1),actuator(n,-1);
    for(const auto& l:state_.links){
        size_t a=ix.at(l.a),b=ix.at(l.b);
        if(l.kind=="wire")wires[b].push_back(a);
        if(l.kind=="signal")inputs[b].push_back(a);
        if(l.kind=="terminal_p")pos[a]=int(b);
        if(l.kind=="terminal_n")neg[a]=int(b);
        if(l.kind=="hose")hose[b]=int(a);
        if(l.kind=="fluid_actuator")actuator[a]=int(b);
    }
    for(auto& q:p){
        q.power=0;q.amps=0;q.measured_voltage=0;q.signal_in=0;
        if(one(q.kind,{"timer","pwm","controller"}))q.elapsed+=dt;
        if(q.channel&&one(q.kind,{"lever","button","pot"})){
            double a=channels[size_t(q.channel-1)];
            q.control=q.kind=="button"?(a>.5?q.control_max:q.control_rest):q.control_min+(q.control_max-q.control_min)*(a+1)*.5;
        }
    }
    std::vector<double> memo(n);std::vector<uint8_t> mark(n,0);
    std::function<double(size_t)> logic=[&](size_t i)->double{
        if(mark[i]==2)return memo[i];if(mark[i]==1)return 0;mark[i]=1;
        auto& q=p[i];auto k=std::string_view(q.kind);double value=q.signal;
        std::vector<double> in;in.reserve(inputs[i].size());for(auto j:inputs[i])in.push_back(logic(j));
        double first=in.empty()?0:in[0];
        if(k=="battery")value=q.charge/q.capacity;
        else if(k=="switch")value=q.enabled?1:0;
        else if(one(k,{"lever","button","pot"}))value=q.enabled?q.control*(q.control_invert?-1:1):0;
        else if(k=="comparator")value=!in.empty()&&first>=q.threshold?1:0;
        else if(k=="signal_math")value=std::accumulate(in.begin(),in.end(),0.)*q.gain+q.bias;
        else if(k=="timer")value=std::fmod(q.elapsed,q.period)<q.period*.5?1:0;
        else if(k=="pwm")value=std::fmod(q.elapsed,q.period)<q.period*(in.empty()?q.duty:std::clamp(first,0.,1.))?1:0;
        else if(k=="counter")value=double(q.pulse_count)/q.count_limit;
        else if(k=="filter")value=q.filter;
        else if(k=="controller"){auto r=evaluate(q.program,in,q.elapsed);q.program_error=r.error;value=q.enabled?r.value:0;}
        else if(k=="logic"){int on=int(std::count_if(in.begin(),in.end(),[](double x){return x>.5;}));value=q.logic_mode==0?(!in.empty()&&on==int(in.size())):q.logic_mode==1?on>0:q.logic_mode==2?on==0:on%2;}
        else if(one(k,{"circuit_node","ground"}))value=q.node_voltage/12;
        else if(k=="capacitor")value=q.cap_voltage/12;
        else if(k=="transistor")value=q.enabled&&first>=q.threshold?1:0;
        else if(one(k,{"gauge","hydraulic","pneumatic"}))value=q.pressure/q.pressure_limit;
        else if(k=="tilt_sensor")value=q.sensor_value;
        else if(one(k,{"speed_sensor","accel_sensor","gyro_sensor","altitude_sensor","sensor","water_sensor"}))value=q.enabled?q.sensor_value/std::max(q.gain,.1):0;
        else if(spec(k)->rotor)value=q.rpm/600;
        mark[i]=2;return memo[i]=q.signal=std::clamp(value,-1.,1.);
    };
    for(size_t i=0;i<n;++i){
        for(auto j:inputs[i]){double value=logic(j);if(std::abs(value)>std::abs(p[i].signal_in))p[i].signal_in=value;}
    }
    for(size_t i=0;i<n;++i){auto& q=p[i];
        if(q.kind=="counter"){bool high=q.signal_in>.5;if(high&&!q.last_high)q.pulse_count=(q.pulse_count+1)%(q.count_limit+1);q.last_high=high;}
        else if(q.kind=="filter")q.filter+=(q.signal_in-q.filter)*(1-std::exp(-dt/std::max(q.period,.01)));
    }
    for(size_t i=0;i<n;++i){auto& q=p[i];double v=q.channel?channels[size_t(q.channel-1)]:1.;q.live_input=!inputs[i].empty()&&one(q.kind,{"motor","thruster","brake","clutch","led","pump","compressor","valve","hydraulic","pneumatic","servo","piston","gripper","water_pump"})?v*q.signal_in:v;}
    auto command=[](const Part& q){return q.live_input;};
    // The directional wire path is re-evaluated after every fuse/charge change.
    std::function<bool(size_t,std::vector<size_t>&,std::vector<bool>&)> path=[&](size_t i,std::vector<size_t>& route,std::vector<bool>& seen){
        auto& q=p[i];if(seen[i])return false;seen[i]=true;
        if(!q.enabled||(q.kind=="relay"&&q.signal_in<.5))return false;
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
            src.amps+=amps;if(q.kind=="led")q.power*=std::clamp(command(q),0.,1.);if(src.kind=="battery")src.charge=std::max(0.,src.charge-volts*amps*dt);}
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
            else if(q.kind=="relay")g=q.signal_in>=.5?50:1e-8;
            else if(q.kind=="transistor")g=q.signal_in>=q.threshold?1/std::max(q.resistance,.02):1e-8;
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
        if(q.kind=="motor"&&q.enabled){m.flags|=MSL_MECH_MOTOR;m.base_rpm=q.target_rpm*command(q)*q.power*(q.load_feedback?std::clamp(1.-q.load_fraction*.6,.15,1.):1.);m.motor_torque=q.torque_limit*std::clamp(q.power,0.,4.)*std::abs(command(q));}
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
        if(one(l.kind,{"gear","cross_belt","bevel_drive"}))m.ratio*=-1;
        if(l.kind=="bevel_drive")m.ratio*=double(src.teeth)*src.scale/std::max(1.,double(q.teeth)*q.scale);
        if(l.kind=="worm_drive")m.ratio*=double(src.worm_starts)/std::max(1,q.teeth);
        if(q.kind=="gearbox")m.ratio*=q.gear_ratio;
        if(q.kind=="brake")m.ratio*=1-std::clamp(std::abs(command(q)),0.,1.);
        if(q.kind=="clutch"&&(!q.enabled||std::abs(command(q))<.1))m.ratio=0;
    }
    for(auto& m:mechanical_)m.branches=std::max(1u,m.branches);
    if(msl_mechanical_step(ctx_.get(),mechanical_.data(),n,mechanical_out_.data(),n)!=MSL_OK)return false;
    for(size_t i=0;i<n;++i){p[i].rpm=mechanical_out_[i].rpm;p[i].torque=mechanical_out_[i].torque;p[i].phase=std::fmod(p[i].phase+p[i].rpm*6.283185307179586/60*dt,6.283185307179586);}
    for(auto& q:p){if(q.kind=="rack")q.mechanism_position=std::clamp(q.mechanism_position+q.rpm/60*dt*q.tooth_pitch*q.teeth,-q.linear_travel,q.linear_travel);else if(q.kind=="crank")q.mechanism_position=std::sin(q.phase)*q.crank_radius;else if(q.kind=="piston")q.mechanism_position=std::clamp(q.live_input*q.power,-1.,1.)*q.stroke;}
    for(auto& l:state_.links)if(l.kind=="winch_cable"){auto& q=p[ix.at(l.a)];if(l.runtime_length<=0)l.runtime_length=l.length;if(q.enabled)l.runtime_length=std::clamp(l.runtime_length-q.rpm/60*6.28318530718*q.drum_radius*dt,q.cable_min,q.cable_max);}
    for(size_t i=0;i<n;++i)if(one(p[i].kind,{"display","meter","voltmeter","torque_meter"})&&!inputs[i].empty()){
        auto& source=p[inputs[i][0]];auto& dest=p[i];
        if(dest.kind=="meter")dest.sensor_value=source.amps;
        else if(dest.kind=="voltmeter")dest.sensor_value=source.kind=="battery"?source.voltage:source.measured_voltage;
        else if(dest.kind=="torque_meter")dest.sensor_value=source.torque;
        else dest.sensor_value=spec(source.kind)->rotor?source.rpm:source.signal;
    }
    return true;
}
}
