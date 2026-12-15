#include "msl/part_geometry.hpp"
#include <algorithm>
#include <cmath>
#include <iomanip>
#include <sstream>
#include <limits>
namespace msl::app {
namespace {
constexpr double pi=3.141592653589793,tau=2*pi;
bool is(std::string_view k,std::initializer_list<std::string_view> a){return std::find(a.begin(),a.end(),k)!=a.end();}
Vec3 add(Vec3 a,Vec3 b){return {a.x+b.x,a.y+b.y,a.z+b.z};}
Vec3 sub(Vec3 a,Vec3 b){return {a.x-b.x,a.y-b.y,a.z-b.z};}
Vec3 mul(Vec3 a,double s){return {a.x*s,a.y*s,a.z*s};}
Vec3 cross(Vec3 a,Vec3 b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
Vec3 unit(Vec3 a){double n=std::sqrt(a.x*a.x+a.y*a.y+a.z*a.z);return n>1e-12?mul(a,1/n):Vec3{};}
Vec3 rotate(Vec3 v,Vec3 r){double c=std::cos(r.x),s=std::sin(r.x);v={v.x,v.y*c-v.z*s,v.y*s+v.z*c};c=std::cos(r.y);s=std::sin(r.y);v={v.x*c+v.z*s,v.y,-v.x*s+v.z*c};c=std::cos(r.z);s=std::sin(r.z);return {v.x*c-v.y*s,v.x*s+v.y*c,v.z};}
using M=Motion;
struct Builder{
 PartGeometry g;
 Builder(){double inf=std::numeric_limits<double>::infinity();g.minimum={inf,inf,inf};g.maximum={-inf,-inf,-inf};}
 std::vector<msl_vertex>& group(M m){for(auto& x:g.groups)if(x.motion==m)return x.vertices;g.groups.push_back({m,{}});return g.groups.back().vertices;}
 void tri(Vec3 a,Vec3 b,Vec3 c,double shade,M m){auto n=unit(cross(sub(b,a),sub(c,a)));auto& out=group(m);for(auto p:{a,c,b}){g.minimum={std::min(g.minimum.x,p.x),std::min(g.minimum.y,p.y),std::min(g.minimum.z,p.z)};g.maximum={std::max(g.maximum.x,p.x),std::max(g.maximum.y,p.y),std::max(g.maximum.z,p.z)};msl_vertex v{};v.x=p.x;v.y=p.y;v.z=p.z;v.nx=n.x;v.ny=n.y;v.nz=n.z;v.r=v.g=v.b=shade;v.a=1;out.push_back(v);}}
 void quad(Vec3 a,Vec3 b,Vec3 c,Vec3 d,double sh,M m){tri(a,b,c,sh,m);tri(a,c,d,sh,m);}
 void box(Vec3 s,Vec3 pos={},double sh=1,M m=M::fixed,bool col=false,Vec3 rot={}){std::vector<Vec3> v;for(int z:{-1,1})for(int y:{-1,1})for(int x:{-1,1})v.push_back(add(pos,rotate({x*s.x*.5,y*s.y*.5,z*s.z*.5},rot)));for(auto q:std::initializer_list<std::array<int,4>>{{0,2,3,1},{4,5,7,6},{0,4,6,2},{1,3,7,5},{0,1,5,4},{2,6,7,3}})quad(v[q[0]],v[q[1]],v[q[2]],v[q[3]],sh,m);if(col)g.colliders.push_back({Shape::box,s,pos,rot,{}});}
 void cyl(double r,double h,Vec3 pos={},double sh=1,M m=M::fixed,bool col=false,Vec3 rot={},double top=-1){if(top<0)top=r;auto point=[&](double a,double y,double rad){return add(pos,rotate({rad*std::cos(a),y,rad*std::sin(a)},rot));};auto bot=point(0,-h*.5,0),upper=point(0,h*.5,0);for(int i=0;i<20;++i){double a=tau*i/20,b=tau*(i+1)/20;auto l=point(a,-h*.5,r),k=point(b,-h*.5,r),u=point(a,h*.5,top),v=point(b,h*.5,top);quad(l,u,v,k,sh,m);tri(bot,l,k,sh*.84,m);tri(upper,v,u,sh,m);}if(col){if(std::abs(top-r)<1e-6)g.colliders.push_back({Shape::cylinder,{2*r,h,2*r},pos,rot,{}});else{Collider c{Shape::convex,{2*r,h,2*r},pos,rot,{}};for(int i=0;i<12;++i){double a=tau*i/12;c.points.push_back({r*std::cos(a),-h*.5,r*std::sin(a)});c.points.push_back({top*std::cos(a),h*.5,top*std::sin(a)});}g.colliders.push_back(std::move(c));}}}
 void gear(double r,double depth,double h,int teeth,double top,double twist=0){int n=teeth*4;auto point=[&](int i,double y,double f){double a=tau*i/n+twist*(y/h+.5);double rad=(i%4==1||i%4==2?r:r-depth)*f;return Vec3{rad*std::cos(a),y,rad*std::sin(a)};};for(int i=0;i<n;++i){int j=(i+1)%n;auto a=point(i,-h*.5,1),b=point(j,-h*.5,1),c=point(j,h*.5,top),d=point(i,h*.5,top);quad(a,d,c,b,1,M::spin);tri({0,-h*.5,0},a,b,.77,M::spin);tri({0,h*.5,0},c,d,1,M::spin);}g.colliders.push_back({Shape::cylinder,{2*(r-depth),h,2*(r-depth)},{},{},{}});cyl(r*.28,h*1.18,{},.52,M::spin);}
};
}
std::string_view part_category(std::string_view k){if(is(k,{"block","vehicle_seat","rail_segment","crafting_bench","furnace","wood_wall","stone_wall","brick_wall","wood_floor","roof_panel","wood_door","glass_window","steel_beam","stairs","fence_panel","item_buffer","custom_block","beam","plate","weight","tube","rubble","bucket","hook","float","wing","rudder","control_surface"}))return "Estruturas";if(is(k,{"motor","rail_wheel","industrial_processor","combustion_engine","variable_propeller","traction_tire","stepper_motor","brushless_motor","variable_gearbox","progressive_clutch","tensioner","rotor","helical_gear","ratchet","bearing","marine_propeller","gear","axle","wheel","pulley","sprocket","flywheel","gearbox","brake","clutch","planetary","differential","propeller","bevel","worm","rack","crank","track","winch","conveyor","drill","strut","wheel_hub","spring","damper","piston","servo","thruster","gripper"}))return "Mecânica";if(is(k,{"reservoir","fuel_tank","hydraulic_motor","pump","compressor","air_tank","valve","directional_valve","hydraulic","double_cylinder","pneumatic","gauge","water_pump","water_port"}))return "Fluidos";if(is(k,{"battery","regulated_supply","solar_panel","wind_turbine","battery_charger","dc_converter","ac_inverter","ac_rectifier","inductor","generator","switch","resistor","fuse","lamp","led","diode","capacitor","circuit_node","ground","relay","transistor"}))return "Eletricidade";if(k.find("sensor")!=std::string_view::npos||is(k,{"camera","display","oscilloscope","meter","voltmeter","torque_meter"}))return "Instrumentação";return "Automação";}
std::string geometry_key(const Part& p){std::ostringstream s;s<<p.kind<<':'<<std::setprecision(17)<<p.dimensions.x<<':'<<p.dimensions.y<<':'<<p.dimensions.z<<':'<<p.scale<<':'<<p.teeth<<':'<<p.tooth_pitch<<':'<<p.gear_thickness<<':'<<p.tooth_depth<<':'<<p.drum_radius<<':'<<p.worm_starts<<':'<<p.sun_teeth<<':'<<p.ring_teeth<<':'<<p.helix_angle<<':'<<p.bore;return s.str();}
PartGeometry part_geometry(const Part& p){
 Builder b;auto k=std::string_view(p.kind);Vec3 s=mul(p.dimensions,p.scale);double x=s.x,y=s.y,z=s.z,r=std::min(x,z)*.5;auto fixed=M::fixed,spin=M::spin;
 auto box=[&](double a,double c,double d,Vec3 pos={},double sh=1,M m=M::fixed,bool col=false,Vec3 rot={}){b.box({x*a,y*c,z*d},pos,sh,m,col,rot);};
 auto cyl=[&](double rad,double h,Vec3 pos={},double sh=1,M m=M::fixed,bool col=false,Vec3 rot={}){b.cyl(rad,h,pos,sh,m,col,rot);};
 if(is(k,{"gear","sprocket","bevel","helical_gear","ratchet"})){double outer=std::clamp(p.teeth*p.tooth_pitch*p.scale,.08,8.);b.gear(outer,std::min(outer*.45,p.tooth_depth*p.scale),p.gear_thickness*p.scale,std::clamp(p.teeth,4,128),k=="bevel"?.58:1.,k=="helical_gear"?std::clamp(std::tan(p.helix_angle*pi/180)*p.gear_thickness*p.scale/outer,-.7,.7):0.);}
 else if(k=="bearing"){for(int side:{-1,1}){box(.24,1,1,{side*x*.38,0,0},.75,fixed,true);box(.52,1,.24,{0,0,side*z*.38},.75,fixed,true);}cyl(r*.28,y*1.18,{},.92,spin);}
 else if(k=="wheel"||k=="traction_tire"){double rr=std::min(x,y)*.5;cyl(rr,z,{},.28,spin,true,{pi*.5,0,0});cyl(rr*.60,z*1.04,{},.82,spin,false,{pi*.5,0,0});for(int i=0;i<5;++i)box(.68,.11,1.05,{},.52,spin,false,{0,0,i*tau/5});}
 else if(is(k,{"pulley","flywheel","brake","clutch","progressive_clutch","planetary"})){cyl(r*.8,y*.65,{},.63,spin);for(int side:{-1,1})cyl(r,y*.18,{0,side*y*.4,0},1,spin);cyl(r*.23,y*1.10,{},.42,spin);b.g.colliders.push_back({Shape::cylinder,{2*r,y,2*r},{},{},{}});}
 else if(k=="worm"){cyl(r*.65,y,{},.65,spin,true);int starts=std::clamp(p.worm_starts,1,8);for(int j=0;j<starts;++j)for(int i=0;i<48;++i){double t=(i+.5)/48.,a=t*tau*3+j*tau/starts;b.box({r*.5,y*.045,r*.27},{r*.77*std::cos(a),y*(t-.5),r*.77*std::sin(a)},.91,spin,false,{0,-a,.14});}}
 else if(is(k,{"axle","tube","water_port","capacitor","led","lamp","water_sensor"})){cyl(r,y,{},.85,k=="axle"?spin:fixed,true);cyl(r*.78,y*.08,{0,y*.51,0},.54,k=="axle"?spin:fixed);}
 else if(is(k,{"piston","hydraulic","double_cylinder","pneumatic","damper","strut","spring","tensioner"})){cyl(r,y*.63,{0,-y*.185,0},.76,fixed,true);cyl(r*.43,y*.48,{0,y*.22,0},1,M::stroke);cyl(r*.65,y*.10,{0,y*.46,0},.64,M::stroke);if(is(k,{"spring","strut","tensioner"}))for(int i=0;i<6;++i)cyl(r*1.02,y*.045,{0,y*(i*.105-.32),0},1);cyl(r*.95,y*.10,{0,-y*.46,0},.48);}
 else if(k=="item_buffer"){box(1,.85,1,{0,-y*.075,0},.8,fixed,true);box(1,.15,1,{0,y*.425,0},1,fixed,true);for(int side:{-1,1})box(.08,.95,1.02,{side*x*.4,0,0},.53);}
 else if(k=="bucket"){double t=.12;box(1,t,1,{0,-y*(1-t)*.5,0},.86,fixed,true);for(int side:{-1,1})box(t,1,1,{side*x*(1-t)*.5,0,0},1,fixed,true);box(1,1,t,{0,0,-z*(1-t)*.5},.84,fixed,true);box(1,.24,t,{0,-y*.38,z*(1-t)*.5},.65,fixed,true);}
 else if(k=="hook"){box(.28,1,.55,{-x*.31,0,0},1,fixed,true);box(.9,.22,.55,{0,-y*.39,0},.8,fixed,true);box(.25,.48,.55,{x*.325,-y*.17,0},1,fixed,true);}
 else if(k=="gripper"){box(1,.5,1,{0,y*.2,0},.65,fixed,true);for(int side:{-1,1})box(.18,1.15,.48,{side*x*.37,-y*.46,0},1,side<0?M::jaw_left:M::jaw_right,true);}
 else if(is(k,{"motor","industrial_processor","combustion_engine","hydraulic_motor","stepper_motor","brushless_motor","generator","pump","compressor","water_pump","servo","gearbox","variable_gearbox","differential","winch"})){box(1,.18,1,{0,-y*.41,0},.62,fixed,true);if(k=="winch"){for(int side:{-1,1})box(.14,.95,1,{side*x*.43,0,0},.75,fixed,true);double rad=std::min({p.drum_radius*p.scale,y*.43,z*.43});cyl(rad,x*.68,{},.55,spin,false,{0,0,pi*.5});for(int side:{-1,1})cyl(rad*1.17,x*.06,{side*x*.34,0,0},1,spin,false,{0,0,pi*.5});}else{box(.86,.79,.82,{0,y*.03,0},.83,fixed,true);cyl(r*.29,y*.22,{0,y*.47,0},1,spin);for(int i=0;i<4;++i)box(.94,.045,.87,{0,y*(i*.16-.23),0},.55);}}
 else if(is(k,{"track","conveyor"})){box(.9,.66,.91,{},.48,fixed,true);box(.98,.10,.83,{0,y*.37,0},.45,fixed,true);for(int side:{-1,1})cyl(std::min(y*.34,z*.18),x*.88,{0,0,side*z*.34},.74,fixed,false,{0,0,pi*.5});for(int i=0;i<12;++i)box(.99,.13,.075,{0,y*.43,z*(i/12.-.46)},.85,M::belt);box(1,.13,.96,{0,-y*.43,0},.30,fixed,true);}
 else if(k=="rack"){box(.76,.45,1,{0,-y*.23,0},.65,M::stroke,true);for(int i=0;i<12;++i)box(.94,.52,.061,{0,y*.23,z*(i/12.-.46)},1,M::stroke);}
 else if(k=="crank"){cyl(r*.75,y*.7,{},.65,spin,true);box(.85,.25,.23,{x*.13,y*.45,0},1,spin);cyl(r*.16,y*.5,{x*.32,y*.6,0},.8,spin);}
 else if(k=="drill"||k=="thruster"){b.cyl(r*.92,y,{},.85,k=="drill"?spin:fixed,true,{},r*.16);cyl(r*.46,y*.15,{0,-y*.46,0},.45,k=="drill"?spin:fixed);}
 else if(k=="propeller"||k=="marine_propeller"||k=="rotor"||k=="variable_propeller"){cyl(r*.19,y,{},.65,spin);for(int i=0;i<3;++i)box(.48,.35,.17,{std::cos(i*tau/3)*x*.28,0,-std::sin(i*tau/3)*x*.28},1,spin,false,{0,i*tau/3,0});b.g.colliders.push_back({Shape::cylinder,{2*r,y,2*r},{},{},{}});}
 else if(k=="air_tank"||k=="reservoir"||k=="fuel_tank"){cyl(std::min(x,y)*.48,z*.91,{},.90,fixed,true,{pi*.5,0,0});box(.55,.12,.7,{0,-y*.47,0},.53);cyl(r*.19,y*.16,{0,y*.46,0},.54);}
 else if(k=="rudder"){box(.48,1,.12,{0,0,-z*.42},.56,fixed,true);box(.82,.85,.84,{0,0,z*.06},1,fixed,true);}
 else if(k=="wing"||k=="control_surface"){box(1,1,.74,{0,0,-z*.11},1,fixed,true);box(.88,.64,.27,{0,0,z*.36},.67);}
 else if(k=="float"){b.cyl(std::min(y,z)*.48,x,{},.86,fixed,true,{0,0,pi*.5},std::min(y,z)*.38);}
 else if(is(k,{"block","beam","plate","weight","rubble"})){box(1,1,1,{},1,fixed,true);if(k=="beam")for(int side:{-1,1})box(1,.12,.99,{0,side*y*.44,0},.58);}
 else if(k=="wheel_hub"){box(.85,1,.82,{},.63,fixed,true);cyl(std::min(x,y)*.42,z*.60,{0,0,z*.42},1,fixed,true,{pi*.5,0,0});}
 else if(is(k,{"wood_wall","wood_floor","wood_door","roof_panel"})){box(1,1,1,{},.9,fixed,true);if(k=="wood_wall"||k=="wood_door"){for(int i=1;i<5;++i)box(.012,1,1.02,{x*(i/5.-.5),0,0},.55);if(k=="wood_door")for(int side:{-1,1})box(.09,.045,.25,{x*.36,y*.05,side*z*.56},.45);}}
 else if(is(k,{"stone_wall","brick_wall"})){box(1,1,1,{},.9,fixed,true);for(int i=1;i<8;++i)box(1,.013,1.02,{0,y*(i/8.-.5),0},.55);}
 else if(k=="glass_window"){box(1,1,.3,{},.88,fixed,true);for(int side:{-1,1}){box(.08,1,1,{side*x*.46,0,0},.48,fixed,true);box(.84,.10,1,{0,side*y*.45,0},.48,fixed,true);}box(.05,.80,1,{},.58);}
 else if(k=="steel_beam"){for(int side:{-1,1})box(1,.99,.19,{0,0,side*z*.405},.9,fixed,true);box(.22,1,.62,{},.7,fixed,true);}
 else if(k=="stairs"){for(int i=0;i<6;++i){double a=(i+1)/6.;box(1,a,1./6.,{0,y*(a-1)*.5,z*((i+.5)/6.-.5)},.85+.1*i/6,fixed,true);}}
 else if(k=="fence_panel"){for(int side:{-1,1}){box(.10,1,1,{side*x*.45,0,0},.9,fixed,true);box(.9,.12,.65,{0,side*y*.26,0},.8,fixed,true);}}
 else if(k=="crafting_bench"){box(1,.18,1,{0,y*.41,0},1,fixed,true);for(int a:{-1,1})for(int b:{-1,1})box(.15,.82,.22,{a*x*.40,-y*.09,b*z*.37},.65,fixed,true);}
 else if(k=="furnace"){box(1,1,.85,{0,0,-z*.075},.8,fixed,true);box(.65,.42,.10,{0,-y*.1,z*.40},.23);box(.54,.08,.12,{0,-y*.31,z*.43},.43);}
 else if(k=="vehicle_seat"){box(.85,.19,.88,{0,-y*.13,0},.75,fixed,true);box(.84,.60,.18,{0,y*.25,z*.36},.87,fixed,true);box(.45,.40,.45,{0,-y*.32,0},.5,fixed,true);}
 else if(k=="rail_segment"){for(int a:{-1,1})box(.11,.40,1,{a*x*.36,y*.30,0},1,fixed,true);for(int i=0;i<6;++i)box(1,.60,.12,{0,-y*.20,z*((i+.5)/6-.5)},.60,fixed,true);}
 else if(k=="rail_wheel"){cyl(std::min(y,z)*.22,x,{},.65,spin,true,{0,0,pi*.5});for(int a:{-1,1}){cyl(std::min(y,z)*.47,x*.12,{a*x*.39,0,0},.82,spin,true,{0,0,pi*.5});cyl(std::min(y,z)*.5,x*.04,{a*x*.32,0,0},.72,spin,false,{0,0,pi*.5});}}
 else if(k=="custom_block"){if(p.bore<.01)box(1,1,1,{},1,fixed,true);else{double t=(1-p.bore)*.5;for(int side:{-1,1}){box(t,1,1,{side*x*(1-t)*.5,0,0},1,fixed,true);box(p.bore,1,t,{0,0,side*z*(1-t)*.5},1,fixed,true);}}}
 else if(k=="inductor"){box(1,.25,1,{0,-y*.37,0},.55,fixed,true);for(int i=0;i<7;++i)cyl(r*.72,y*.09,{0,y*(i*.10-.12),0},i%2?.76:1);}
 else if(k=="solar_panel"){box(1,1,1,{},.75,fixed,true);for(int a=0;a<6;++a)for(int b=0;b<4;++b)box(.15,.08,.22,{x*((a+.5)/6-.5),y*.54,z*((b+.5)/4-.5)},.95);}
 else if(k=="wind_turbine"){box(.13,.8,.7,{0,-y*.1,0},.63,fixed,true);cyl(std::min(x,y)*.075,z*.65,{0,y*.15,z*.18},.8,fixed,true,{pi*.5,0,0});for(int i=0;i<3;++i)box(.07,.45,.15,{std::sin(i*tau/3)*x*.20,y*.15+std::cos(i*tau/3)*y*.20,z*.36},.9,fixed,false,{0,0,-i*tau/3});}
 else if(k=="battery"||k=="regulated_supply"||k=="battery_charger"||k=="dc_converter"||k=="ac_inverter"||k=="ac_rectifier"){box(1,.84,1,{0,-y*.08,0},.82,fixed,true);for(int side:{-1,1})cyl(r*.17,y*.18,{side*x*.3,y*.43,0},side>0?1:.42);}
 else if(k=="resistor"||k=="diode"||k=="fuse"){b.cyl(std::min(y,z)*.40,x*.63,{},.8,fixed,true,{0,0,pi*.5});for(int side:{-1,1})b.cyl(std::min(y,z)*.13,x*.20,{side*x*.4,0,0},.52,fixed,false,{0,0,pi*.5});if(k=="resistor")for(int i=0;i<3;++i)b.cyl(std::min(y,z)*.42,x*.045,{x*(i*.15-.2),0,0},i==1?.42:1,fixed,false,{0,0,pi*.5});else if(k=="diode")b.cyl(std::min(y,z)*.42,x*.065,{x*.2,0,0},1,fixed,false,{0,0,pi*.5});else for(int side:{-1,1})b.cyl(std::min(y,z)*.44,x*.10,{side*x*.29,0,0},1,fixed,false,{0,0,pi*.5});}
 else if(k=="ground"||k=="circuit_node"){box(1,.55,1,{0,-y*.225,0},.54,fixed,true);cyl(r*.28,y*.56,{0,y*.22,0},1);if(k=="ground")for(int i=0;i<3;++i)box(.8-i*.2,.04,.08,{0,y*.28,z*(i*.21-.21)},.25);}
 else if(k=="relay"||k=="transistor"||k=="controller"){box(1,.36,1,{0,-y*.32,0},.60,fixed,true);if(k=="relay"){box(.71,.66,.68,{0,y*.08,0},.89,fixed,true);b.cyl(r*.18,y*.45,{x*.12,y*.22,0},.48);}else if(k=="transistor"){box(.67,.64,.7,{0,y*.09,0},.47,fixed,true);for(int i=0;i<3;++i)box(.08,.12,.32,{x*(i*.24-.24),-y*.22,z*.38},1);}else{box(.89,.17,.85,{0,-y*.04,0},.44);box(.43,.35,.45,{0,y*.21,0},.94);for(int side:{-1,1})for(int i=0;i<4;++i)box(.11,.12,.10,{side*x*.42,y*.03,z*(i*.22-.33)},.95);}}
 else if(is(k,{"lever","button","switch","pot","valve","directional_valve"})){box(1,.52,1,{0,-y*.24,0},.52,fixed,true);cyl(r*.48,y*.52,{0,y*.24,0},1);if(k=="lever"||k=="switch")box(.18,1.0,.20,{0,y*.7,0},.92,fixed,false,{0,0,.35});}
 else if(k=="rail_occupancy_sensor"){box(.4,.8,.4,{0,-y*.1,0},.6,fixed,true);box(1,.3,1,{0,y*.32,0},1,fixed,true);}
 else if(is(k,{"camera","sensor","current_sensor","voltage_sensor","speed_sensor","tilt_sensor","accel_sensor","gyro_sensor","altitude_sensor"})){box(1,.86,.86,{},.64,fixed,true);cyl(std::min(x,y)*.27,z*.23,{0,0,-z*.51},1,fixed,false,{pi*.5,0,0});}
 else if(is(k,{"display","oscilloscope","meter","voltmeter","torque_meter","gauge"})){box(1,1,.85,{},.67,fixed,true);box(.82,.68,.08,{0,0,-z*.47},.23);}
 else {box(1,.78,1,{0,-y*.11,0},.65,fixed,true);box(.68,.22,.62,{0,y*.39,0},1);for(int side:{-1,1})for(int i=0;i<3;++i)box(.13,.17,.16,{side*x*.43,-y*.14,z*(i*.29-.29)},.46);}
 return std::move(b.g);
}
}
