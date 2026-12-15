#pragma once
#include "msl/workshop.hpp"
#include <godot_cpp/classes/control.hpp>
#include <godot_cpp/variant/packed_vector2_array.hpp>
#include <algorithm>
#include <cmath>
#include <limits>
namespace godot {
class MSLLibraryPreview:public Control{
 GDCLASS(MSLLibraryPreview,Control)
protected:
 static void _bind_methods(){}
public:
 msl::app::State data;bool valid=false;
 void clear(){data=msl::app::State{};valid=false;queue_redraw();}
 void set_state(msl::app::State state){data=std::move(state);valid=true;queue_redraw();}
 void _draw() override{
  auto size=get_size();draw_rect(Rect2(Vector2(),size),Color(.10,.12,.17));if(!valid||data.parts.empty())return;
  double lo_x=1e12,lo_z=1e12,hi_x=-1e12,hi_z=-1e12;for(auto& p:data.parts){double r=std::max(p.dimensions.x,p.dimensions.z)*p.scale*.65;if(p.kind=="gear"||p.kind=="sprocket"||p.kind=="bevel")r=std::max(r,p.teeth*p.tooth_pitch*p.scale);lo_x=std::min(lo_x,p.position.x-r);lo_z=std::min(lo_z,p.position.z-r);hi_x=std::max(hi_x,p.position.x+r);hi_z=std::max(hi_z,p.position.z+r);}
  double scale=std::min(std::max(1.,double(size.x)-28)/std::max(.2,hi_x-lo_x),std::max(1.,double(size.y)-28)/std::max(.2,hi_z-lo_z));auto project=[&](double x,double z){return Vector2(size.x*.5+(x-(lo_x+hi_x)*.5)*scale,size.y*.5+(z-(lo_z+hi_z)*.5)*scale);};
  for(auto& l:data.links){const msl::app::Part* a=nullptr,*b=nullptr;for(auto& p:data.parts){if(p.id==l.a)a=&p;if(p.id==l.b)b=&p;}if(a&&b)draw_line(project(a->position.x,a->position.z),project(b->position.x,b->position.z),Color(.66,.55,.90,.7),1.2,true);}
  std::vector<const msl::app::Part*> order;for(auto& p:data.parts)order.push_back(&p);std::stable_sort(order.begin(),order.end(),[](auto* a,auto* b){return a->position.y<b->position.y;});for(auto* p:order){auto* s=msl::app::spec(p->kind);uint32_t c=s?s->color:0x909090;Color color(float((c>>16)&255)/255,float((c>>8)&255)/255,float(c&255)/255);if(!p->finish_color.empty())color=Color::from_string(String::utf8(p->finish_color.c_str()),color);double x=p->dimensions.x*p->scale*.5,z=p->dimensions.z*p->scale*.5;if(p->kind=="gear"||p->kind=="sprocket"||p->kind=="bevel"){double r=p->teeth*p->tooth_pitch*p->scale*scale;draw_circle(project(p->position.x,p->position.z),std::max(2.,r),color);continue;}double co=std::cos(p->rotation.y),si=std::sin(p->rotation.y);PackedVector2Array poly;for(auto q:std::initializer_list<std::pair<int,int>>{{-1,-1},{1,-1},{1,1},{-1,1}})poly.append(project(p->position.x+q.first*x*co+q.second*z*si,p->position.z-q.first*x*si+q.second*z*co));auto a=project(p->position.x-x*co,p->position.z+x*si),b=project(p->position.x+x*co,p->position.z-x*si);draw_line(a,b,color,std::max(1.,2*z*scale),false);for(int i=0;i<4;++i)draw_line(poly[i],poly[(i+1)%4],color.lightened(.20),1,true);}
 }
};
}
