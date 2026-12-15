#pragma once
#include "msl/workshop.hpp"
#include <godot_cpp/classes/control.hpp>
#include <godot_cpp/classes/font.hpp>
#include <cmath>
#include <algorithm>
namespace godot {
class MSLWorldMap:public Control {
    GDCLASS(MSLWorldMap,Control)
protected:
    static void _bind_methods(){}
public:
    const msl::app::State* state=nullptr;
    bool local=false;
    void _draw() override{
        if(!state)return;
        auto& l=state->life;auto& t=state->terrain;
        double radius=msl::app::world_radius(t),extent=local?std::min(radius,192.):radius,cx=local?l.px:0,cz=local?l.pz:0;
        auto size=get_size();double side=std::max(1.,std::min(double(size.x)-12,double(size.y)-28));Vector2 origin((size.x-side)*.5,4);
        auto point=[&](double x,double z){return origin+Vector2((x-cx+extent)*side/(2*extent),(z-cz+extent)*side/(2*extent));};
        auto visible=[&](double x,double z){return std::abs(x-cx)<=extent&&std::abs(z-cz)<=extent;};
        draw_rect(Rect2(origin,Vector2(side,side)),Color(.09,.12,.17));
        const Color colors[]={Color(.32,.55,.31),Color(.22,.43,.28),Color(.44,.65,.36),Color(.39,.49,.40),Color(.72,.60,.35),Color(.70,.77,.81),Color(.48,.47,.48)};
        for(auto k:l.generated){double x=std::max(double(k[0]),cx-extent),z=std::max(double(k[1]),cz-extent),x2=std::min(double(k[0]+24),cx+extent),z2=std::min(double(k[1]+24),cz+extent);if(x2<=x||z2<=z)continue;int biome=std::clamp(int(msl::app::biome_at(t,k[0]+12,k[1]+12)),0,6);draw_rect(Rect2(point(x,z),point(x2,z2)-point(x,z)),colors[biome]);}
        if(visible(l.spawn_x,l.spawn_z))draw_circle(point(l.spawn_x,l.spawn_z),4,Color(1,.78,.25));
        for(int i=0;i<int(l.waypoints.size());++i){auto& p=l.waypoints[i];if(!visible(p.x,p.z))continue;if(i==l.active_waypoint&&visible(l.px,l.pz))draw_line(point(l.px,l.pz),point(p.x,p.z),Color(.85,.65,1),1.5,true);draw_circle(point(p.x,p.z),i==l.active_waypoint?5:3,Color(.77,.54,.96));}
        if(visible(l.px,l.pz))draw_circle(point(l.px,l.pz),4,Color(1,1,1));
        auto font=get_theme_default_font();if(font.is_valid())draw_string(font,Vector2(origin.x,side+20),String("N ↑  •  ")+String::num(2*extent,0)+" m",HORIZONTAL_ALIGNMENT_LEFT,side,12,Color(.9,.9,.9));
    }
};
}
