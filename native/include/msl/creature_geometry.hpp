#pragma once
#include "msl/workshop.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace msl::app {
// Um lote por articulação. Todos os indivíduos da espécie compartilham as mesmas malhas.
namespace fauna {
using E=EntityKind;
enum Bone { trunk, skull, tail, hip0,hip1,hip2,hip3, knee0,knee1,knee2,knee3, wing0,wing1, count };
struct Piece {
    int parent=-1;
    Vec3 offset;
    std::vector<msl_vertex> vertices;
};
using Body=std::array<Piece,count>;
inline constexpr double pi=3.141592653589793;
inline bool person(E k){return k==E::villager||k==E::night_stalker;}
inline double size(E k){
    switch(k){case E::chicken:return .51;case E::cow:return 1.08;case E::wolf:return .81;
        case E::sheep:return .85;case E::boar:return .88;default:return 1.;}
}
inline double maturity(const WorldEntity& e){return 1.-.45*std::clamp(e.juvenile/120.,0.,1.);}
inline double radius(E k){return k==E::chicken?.19:k==E::cow?.46:person(k)?.30:k==E::wolf?.29:.36;}
inline double height(E k){return k==E::chicken?.69:person(k)?1.86:k==E::cow?1.45:k==E::sheep?1.1:k==E::wolf?1.03:.97;}
inline double stride(E k){return k==E::chicken?.43:k==E::wolf?.98:person(k)?1.27:k==E::cow?1.35:1.04;}
inline double gait_phase(double phase,double distance,E kind,double growth){
    return std::fmod(phase+std::max(0.,distance)*2*pi/(stride(kind)*std::max(.55,growth)),2*pi);
}

// Seções elípticas no eixo longitudinal. Os perfis permitem afinar o focinho, a cauda e o pescoço.
struct Ring {double x,y,ry,rz;};
struct Builder {
    Body body{};
    int slot=trunk;
    void joint(int index,int parent,Vec3 at){slot=index;body[index].parent=parent;body[index].offset=at;}
    void profile(std::initializer_list<Ring> sections,unsigned rgb,double z=0,int sides=10){
        auto point=[=](Ring r,int i){
            auto angle=i*(2*pi/sides);
            return Vec3{r.x,r.y+r.ry*std::cos(angle),z+r.rz*std::sin(angle)};
        };
        auto triangle=[&](Vec3 a,Vec3 b,Vec3 c){
            Vec3 u{c.x-a.x,c.y-a.y,c.z-a.z},v{b.x-a.x,b.y-a.y,b.z-a.z};
            Vec3 n{u.y*v.z-u.z*v.y,u.z*v.x-u.x*v.z,u.x*v.y-u.y*v.x};
            double length=std::sqrt(n.x*n.x+n.y*n.y+n.z*n.z);
            if(length<1e-10)return;
            float shade=float(.91+.09*n.y/length);
            for(auto p:{a,b,c})body[slot].vertices.push_back({float(p.x),float(p.y),float(p.z),
                float(n.x/length),float(n.y/length),float(n.z/length),
                float(rgb>>16&255)/255*shade,float(rgb>>8&255)/255*shade,float(rgb&255)/255*shade,1});
        };
        auto a=sections.begin();
        for(auto b=a+1;b!=sections.end();++a,++b)for(int i=0;i<sides;i++){
            auto p=point(*a,i),q=point(*b,i),r=point(*b,i+1),s=point(*a,i+1);
            triangle(p,q,r);triangle(p,r,s);
        }
    }
    void oval(double x,double y,double z,double rx,double ry,double rz,unsigned color,int sides=8){
        profile({{x-rx,y,0,0},{x-rx*.65,y,ry*.77,rz*.77},{x,y,ry,rz},
                 {x+rx*.65,y,ry*.77,rz*.77},{x+rx,y,0,0}},color,z,sides);
    }
};
inline Body mesh(E k){
    Builder b;
    constexpr unsigned dark=0x231f22,hoof=0x41322d,wool=0xefe9dc,amber=0xe39638;
    bool chicken=k==E::chicken,cow=k==E::cow,wolf=k==E::wolf,sheep=k==E::sheep,boar=k==E::boar;
    unsigned coat=cow?0xa45934:sheep?wool:wolf?0x78838e:chicken?0xf3dfb9:0x704532;
    unsigned face=sheep?0x50423b:coat;
    if(person(k)){
        bool enemy=k==E::night_stalker;
        unsigned skin=enemy?0x69767c:0xca9066,cloth=enemy?0x303647:0x536b85;
        b.oval(0,1.14,0,.20,.39,.29,cloth);
        b.oval(0,.97,0,.205,.075,.28,0x50392d);
        b.oval(0,1.47,0,.135,.15,.13,skin);
        b.joint(skull,trunk,{0,1.5,0});
        b.oval(0,.17,0,.185,.215,.185,skin,10);
        b.oval(.17,.13,0,.06,.053,.05,skin);
        b.oval(-.027,.315,0,.195,.113,.20,enemy?0x282536:0x4b3226);
        if(!enemy){b.oval(0,.334,0,.28,.03,.28,0xad7942,10);b.oval(-.018,.395,0,.17,.085,.18,0xb78c59);}
        for(int i=0;i<2;++i){
            double side=i?1.:-1.;
            b.slot=skull;b.oval(.162,.202,.084*side,.023,.026,.021,enemy?0xe97437:dark,6);
            b.joint(hip0+i,trunk,{0,.82,.129*side});b.oval(0,-.19,0,.114,.254,.102,0x374256);
            b.joint(knee0+i,hip0+i,{0,-.393,0});b.oval(0,-.178,0,.09,.222,.087,0x30394b);
            b.oval(.052,-.356,0,.166,.071,.103,hoof);
            b.joint(hip2+i,trunk,{0,1.41,.325*side});b.oval(0,-.204,0,.09,.291,.096,cloth);
            b.oval(.02,-.506,0,.089,.147,.083,skin);
        }
        return std::move(b.body);
    }
    if(chicken){
        b.profile({{-.57,.78,0,0},{-.32,.72,.264,.24},{.02,.66,.34,.31},{.34,.68,.27,.22},{.48,.76,0,0}},coat);
        b.oval(.30,.902,0,.19,.29,.18,0xe8bf82);
        for(int i=0;i<2;i++){b.joint(wing0+i,trunk,{.145,.786,i?.241:-.241});
            b.profile({{-.64,-.083,0,0},{-.345,-.115,.153,.067},{-.075,-.087,.163,.10},{.12,-.058,0,0}},0xc0834d,0,8);}
    }else{
        double chest=wolf?.80:boar?.83:.89,width=wolf?.227:boar?.32:.34;
        b.profile({{-.747,.88,0,0},{-.586,.86,.27,width*.80},{-.372,.86,.336,width},
            {.04,chest,wolf?.249:.342,width*.97},{.404,chest,.354,width*.94},{.62,chest+.04,.245,width*.63},
            {.69,chest+.09,0,0}},coat,0,12);
        b.oval(.491,chest+.142,0,.252,.333,.242,coat);
        if(cow){
            b.oval(-.325,.869,0,.269,.337,.347,0xf6ebd5,10);
            b.oval(.226,.968,0,.19,.242,.32,0xf6ebd5,10);
            b.oval(-.337,.561,0,.185,.121,.155,0xde9b86);
        }else if(sheep){
            for(int i=0;i<5;++i)b.oval(-.49+i*.232,1.058+(i%2)*.03,0,.256,.228,.34,0xfbf5e6);
        }else if(wolf){
            b.oval(.422,.78,0,.239,.298,.24,0xd8d3c3);b.oval(-.07,1.041,0,.48,.112,.20,0x505967);
        }else if(boar)b.oval(.125,1.127,0,.48,.13,.185,0x4b3127);
    }
    b.joint(tail,trunk,{chicken?-.39:-.606,chicken?.81:.931,0});
    if(chicken)b.profile({{-.354,.359,0,0},{-.231,.18,.167,.104},{-.1,.03,.16,.14},{.071,0,0,0}},0x804c3b);
    else if(wolf)b.profile({{-.64,-.235,0,0},{-.456,-.172,.119,.096},{-.233,-.05,.123,.109},{.061,0,0,0}},0x56606a);
    else if(cow){b.oval(-.101,-.243,0,.04,.351,.04,coat,6);b.oval(-.103,-.567,0,.062,.12,.054,hoof,6);}
    else b.oval(-.102,-.062,0,.163,.079,.071,coat);
    b.joint(skull,trunk,{chicken?.304:boar?.565:.613,chicken?1.014:boar?.877:wolf?1.015:1.092,0});
    if(chicken){
        b.oval(.073,.061,0,.196,.202,.172,coat,10);
        b.profile({{.198,.047,0,0},{.231,.044,.065,.089},{.434,.004,0,0}},amber,0,6);
        b.oval(.088,.245,0,.121,.084,.057,0xb9332c);
        b.oval(.165,-.116,0,.061,.091,.061,0xc44531);
    }else{
        b.profile({{-.164,.061,0,0},{.029,.068,.214,.194},{.221,.013,.213,.20},
            {.32,-.055,.14,.155},{wolf?.525:.462,-.123,.09,.106},{wolf?.575:.515,-.127,0,0}},face);
        unsigned nose=cow?0xd89986:boar?0xb87760:dark;
        b.oval(wolf?.549:.479,-.11,0,wolf?.069:.106,wolf?.065:.112,wolf?.082:.151,nose);
        if(cow)b.oval(.143,.15,0,.095,.128,.106,0xf8ebd7);
        for(int s:{-1,1}){
            if(wolf||boar)b.profile({{-.095,.175,0,0},{-.047,.34,.115,.034},{.046,.212,.072,.071},{.094,.17,0,0}},face,s*.131,6);
            else b.oval(-.026,.122,s*.24,.141,.072,.143,face,6);
            if(cow)b.profile({{-.082,.206,0,0},{-.052,.302,.125,.03},{.016,.223,.05,.04},{.072,.17,0,0}},0xe1c292,s*.134,6);
            if(cow||boar)b.oval(.564,-.099,s*.058,.018,.025,.027,hoof,6);
            if(boar)b.oval(.389,-.137,s*.142,.034,.089,.031,wool,6);
        }
    }
    for(int s:{-1,1})b.oval(chicken?.163:.219,chicken?.10:.075,s*(chicken?.134:.177),.033,.037,.029,dark,6);
    for(int i=0;i<(chicken?2:4);++i){
        double x=chicken?.005:i<2?.413:-.418,z=(i%2?1.:-1.)*(chicken?.133:wolf?.149:.201);
        double h=chicken?.445:wolf?.65:.685,rad=chicken?.039:wolf?.069:.084;
        b.joint(hip0+i,trunk,{x,h,z});
        b.oval(0,-h*.167,0,rad*1.4,h*.367,rad*1.36,chicken?amber:face);
        b.joint(knee0+i,hip0+i,{0,-h*.492,0});
        b.oval(0,-h*.196,0,rad*.874,h*.296,rad*.88,chicken?amber:cow?wool:face);
        b.oval(.031,-h*.508+(chicken?.032:.062),0,chicken?.124:.122,chicken?.032:.062,rad*1.11,chicken?amber:hoof);
    }
    return std::move(b.body);
}
} // namespace fauna
} // namespace msl::app
