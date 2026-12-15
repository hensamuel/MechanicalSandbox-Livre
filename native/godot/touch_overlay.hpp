#pragma once
#include "msl/workshop.hpp"
#include <godot_cpp/classes/control.hpp>
#include <godot_cpp/classes/font.hpp>
#include <algorithm>
#include <cmath>
#include <functional>
#include <unordered_map>
namespace godot {
class MSLTouchOverlay : public Control {
    GDCLASS(MSLTouchOverlay,Control)
protected:
    static void _bind_methods(){}
public:
    msl::app::State* state=nullptr;
    std::function<void(int,double)> send;
    std::function<void()> changed;
    std::unordered_map<int,int> owners;
    bool editing=false,exploration=false;int selected=-1;
    double radius(int i)const{if(!state)return 24;auto s=get_size();return std::clamp(std::min(s.x,s.y)*state->touch_layout[i].size*.5*state->touch_size,22.,std::max(22.,std::min(s.x,s.y)*.24));}
    Vector2 center(int i)const{double r=radius(i);auto s=get_size();auto& q=state->touch_layout[i];return Vector2(std::lerp(r,std::max(r,double(s.x)-r),q.x),std::lerp(r,std::max(r,double(s.y)-r),q.y));}
    double axis(int i)const{auto& q=state->panel[i];return q.value>=q.rest?std::clamp((q.value-q.rest)/std::max(.001,q.high-q.rest),0.,1.):-std::clamp((q.rest-q.value)/std::max(.001,q.rest-q.low),0.,1.);}
    int pick(Vector2 pos)const{if(!state||!is_visible())return -1;for(int i=5;i>=0;--i)if(center(i).distance_to(pos)<=radius(i))return i;return -1;}
    bool owns(int id)const{return owners.contains(id);}
    bool begin(int id,Vector2 pos){int i=pick(pos);if(i<0||owners.contains(id)||std::any_of(owners.begin(),owners.end(),[&](auto& q){return q.second==i;}))return false;owners[id]=i;selected=i;if(!editing&&i>=2&&state->panel[i+2].mode>=3){auto& q=state->panel[i+2];send(i+2,q.mode==4&&std::abs(q.value-q.high)<.001?q.low:q.high);}else move(id,pos);queue_redraw();return true;}
    void move(int id,Vector2 pos){if(!owns(id)||!state)return;int i=owners[id];auto& q=state->touch_layout[i];double r=radius(i);if(editing){auto s=get_size();q.x=std::clamp((pos.x-r)/std::max(1.,s.x-2*r),0.,1.);q.y=std::clamp((pos.y-r)/std::max(1.,s.y-2*r),0.,1.);if(changed)changed();}
        else if(i<2){auto a=((pos-center(i))/r).limit_length();double n=a.length(),z=state->touch_deadzone;a=n<=z?Vector2():a.normalized()*((n-z)/(1-z));send(i*2,msl::app::touch_axis(state->panel[i*2],a.x));send(i*2+1,msl::app::touch_axis(state->panel[i*2+1],-a.y));}
        else if(state->panel[i+2].mode<3)send(i+2,msl::app::touch_axis(state->panel[i+2],std::clamp((center(i).y-pos.y)/r,-1.,1.)));queue_redraw();}
    void end(int id){if(!owns(id))return;int i=owners[id];owners.erase(id);if(!editing&&state){if(i<2){send(i*2,state->panel[i*2].rest);send(i*2+1,state->panel[i*2+1].rest);}else{auto& q=state->panel[i+2];if(q.mode==1||q.mode==3)send(i+2,q.rest);}}queue_redraw();}
    void release(){while(!owners.empty())end(owners.begin()->first);}
    void resize_selected(double delta){if(state&&selected>=0){auto& q=state->touch_layout[selected];q.size=std::clamp(q.size+delta,.14,.48);if(changed)changed();queue_redraw();}}
    String name(int i)const{auto& n=state->panel[i].name;return n.empty()?String::num_int64(i+1):String::utf8(n.c_str());}
    void _draw() override{if(!state)return;auto font=get_theme_default_font();double a=state->touch_opacity;for(int i=0;i<6;++i){auto c=center(i);double r=radius(i);Color accent(.74,.63,.97,a);draw_circle(c,r,Color(.08,.09,.13,a*.84));draw_arc(c,r,0,6.28318530718,40,editing&&selected==i?accent:Color(.65,.68,.76,a),2,true);
            if(i<2){draw_line(c-Vector2(r*.7,0),c+Vector2(r*.7,0),Color(.9,.9,1,a*.25));draw_line(c-Vector2(0,r*.7),c+Vector2(0,r*.7),Color(.9,.9,1,a*.25));auto v=Vector2(axis(i*2),-axis(i*2+1)).limit_length();draw_circle(c+v*r*.7,r*.23,accent);if(font.is_valid())draw_string(font,c+Vector2(-r,-r-3),name(i*2)+" / "+name(i*2+1),HORIZONTAL_ALIGNMENT_CENTER,r*2,12,Color(1,1,1,a));}
            else{draw_circle(c,r*.60,std::abs(axis(i+2))>.02?accent:Color(.30,.34,.43,a));if(font.is_valid()){draw_string(font,c+Vector2(-r,-r-3),name(i+2),HORIZONTAL_ALIGNMENT_CENTER,r*2,12,Color(1,1,1,a));if(!exploration)draw_string(font,c+Vector2(-r,5),String::num(state->panel[i+2].value*100,0)+"%",HORIZONTAL_ALIGNMENT_CENTER,r*2,12,Color(1,1,1,a));}}}}
};
}
