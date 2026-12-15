#include "msl/session.hpp"
#include <cmath>
#include <algorithm>
namespace msl::app {
std::vector<uint8_t> frame_message(std::string_view s){
    if(s.empty()||s.size()>session_max_frame)return {};
    uint32_t n=uint32_t(s.size());std::vector<uint8_t> out{uint8_t(n>>24),uint8_t(n>>16),uint8_t(n>>8),uint8_t(n)};
    out.insert(out.end(),s.begin(),s.end());return out;
}
bool SessionFrame::push(std::span<const uint8_t> s){
    if(offset){bytes.erase(bytes.begin(),bytes.begin()+offset);offset=0;}
    if(s.size()>session_max_frame+4||bytes.size()>session_max_frame+4-s.size())return false;
    bytes.insert(bytes.end(),s.begin(),s.end());return true;
}
int SessionFrame::take(std::string& out){
    if(bytes.size()-offset<4)return 0;auto* p=bytes.data()+offset;
    uint32_t n=(uint32_t(p[0])<<24)|(uint32_t(p[1])<<16)|(uint32_t(p[2])<<8)|p[3];
    if(n==0||n>session_max_frame)return -1;if(bytes.size()-offset-4<n)return 0;
    out.assign(reinterpret_cast<const char*>(p+4),n);offset+=n+4;if(offset==bytes.size()){bytes.clear();offset=0;}return 1;
}
std::string apply_remote_edit(Workshop& w,const RemoteEdit& e,bool running,bool allow_edit,int& created){
    created=0;if(!allow_edit||running||w.state().life.survival)return "Edição remota indisponível: oficina pausada em criação.";
    if(e.type==RemoteEdit::add){
        auto* s=spec(e.kind);if(!s)return "Peça desconhecida.";
        auto p=e.position;auto valid=[](double v){return std::isfinite(v)&&std::abs(v)<=10000;};
        if(!valid(p.x)||!valid(p.y)||!valid(p.z))return "Posição inválida.";
        if(w.state().terrain.mode==4){int radius=world_radius(w.state().terrain);if(std::abs(p.x)>radius||std::abs(p.z)>radius)return "Fora do mundo.";}
        for(auto& q:w.state().parts){double r=.5*std::max({q.dimensions.x,q.dimensions.y,q.dimensions.z})*q.scale+.5*std::max({s->size.x,s->size.y,s->size.z});if(std::hypot(std::hypot(p.x-q.position.x,p.y-q.position.y),p.z-q.position.z)<r*.45)return "Posição ocupada.";}
        created=w.add(e.kind,p);return created?"":"Não foi possível adicionar a peça.";
    }
    auto* a=w.find(e.a);if(!a||a->edit_locked)return "Peça inválida ou bloqueada.";
    if(e.type==RemoteEdit::remove)return w.erase(e.a)?"":"Remoção recusada.";
    if(e.type!=RemoteEdit::connect)return "Operação inválida.";
    auto* b=w.find(e.b);if(!b||b->edit_locked||e.a==e.b)return "Destino inválido.";
    auto p=a->position,q=b->position;return w.connect(e.a,e.b,e.kind,std::hypot(std::hypot(p.x-q.x,p.y-q.y),p.z-q.z));
}
}
