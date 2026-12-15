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
void SessionPlayer::exchange(Life& l) noexcept {
    using std::swap;
#define MSL_PLAYER_FIELD(name) swap(name,l.name)
    MSL_PLAYER_FIELD(items);MSL_PLAYER_FIELD(tool_health);MSL_PLAYER_FIELD(hotbar);MSL_PLAYER_FIELD(hotbar_selected);
    MSL_PLAYER_FIELD(sword_equipped);MSL_PLAYER_FIELD(armor_equipped);MSL_PLAYER_FIELD(attack_cooldown);
    MSL_PLAYER_FIELD(temperature);MSL_PLAYER_FIELD(health);MSL_PLAYER_FIELD(food);MSL_PLAYER_FIELD(stamina);MSL_PLAYER_FIELD(oxygen);
    MSL_PLAYER_FIELD(px);MSL_PLAYER_FIELD(py);MSL_PLAYER_FIELD(pz);MSL_PLAYER_FIELD(spawn_x);MSL_PLAYER_FIELD(spawn_z);
    MSL_PLAYER_FIELD(deaths);MSL_PLAYER_FIELD(technology);MSL_PLAYER_FIELD(gathered);MSL_PLAYER_FIELD(crafted);MSL_PLAYER_FIELD(explored);MSL_PLAYER_FIELD(defeated);
    MSL_PLAYER_FIELD(waypoints);MSL_PLAYER_FIELD(active_waypoint);
#undef MSL_PLAYER_FIELD
}
const SessionPlayer* SurvivalSession::player(uint32_t id)const{auto it=players_.find(id);return it==players_.end()?nullptr:&it->second;}
bool SurvivalSession::join(uint32_t id,const State& s){
    if(!id||players_.contains(id)||players_.size()>=max_players||!s.life.enabled||!s.life.survival||s.terrain.mode!=4)return false;
    SessionPlayer p;p.px=p.spawn_x=s.life.spawn_x;p.pz=p.spawn_z=s.life.spawn_z;p.py=surface_height(s.terrain,p.px,p.pz)+1.5;
    p.items[int(Item::berry)]=3;p.items[int(Item::seed)]=2;return players_.emplace(id,std::move(p)).second;
}
bool SurvivalSession::leave(uint32_t id){return players_.erase(id)>0;}
bool SurvivalSession::move(uint32_t id,const State& s,double x,double z,double dt){
    auto it=players_.find(id);if(it==players_.end()||!std::isfinite(x)||!std::isfinite(z)||!std::isfinite(dt)||dt<0||dt>.1||std::abs(x)>1||std::abs(z)>1)return false;
    auto& p=it->second;double norm=std::max(1.,std::hypot(x,z)),bound=world_radius(s.terrain)-1.;
    double nx=std::clamp(p.px+x/norm*4.5*dt,-bound,bound),nz=std::clamp(p.pz+z/norm*4.5*dt,-bound,bound);
    double height=surface_height(s.terrain,nx,nz)+1.5;
    if(std::abs(height-p.py)>1.0||base_water(s.terrain,nx,nz).present||regional_entrance(s.terrain,nx,nz))return false;
    for(auto& [eid,e]:s.life.entities)if(!e.removed&&(e.kind==EntityKind::house||e.kind==EntityKind::tree||e.kind==EntityKind::well||e.kind==EntityKind::rock||e.kind==EntityKind::chest)&&std::hypot(nx-e.x,nz-e.z)<1.1)return false;
    for(auto& part:s.parts)if(part.anchored&&std::abs(part.position.y-height)<part.dimensions.y*part.scale*.5+.8&&std::abs(part.position.x-nx)<part.dimensions.x*part.scale*.5+.3&&std::abs(part.position.z-nz)<part.dimensions.z*part.scale*.5+.3)return false;
    p.px=nx;p.py=height;p.pz=nz;return true;
}
void SurvivalSession::tick(double dt){if(!std::isfinite(dt)||dt<0||dt>1)return;for(auto& [id,p]:players_)p.attack_cooldown=std::max(0.,p.attack_cooldown-dt);}
std::string SurvivalSession::execute(uint32_t id,Workshop& w,const SurvivalCommand& command){
    auto it=players_.find(id);if(it==players_.end()||!w.state().life.survival)return "Jogador ou mundo inválido.";
    auto& p=it->second;auto& l=w.runtime().life;auto& t=w.state().terrain;
    bool needs_entity=command.type==SurvivalCommand::harvest||command.type==SurvivalCommand::trade_item||command.type==SurvivalCommand::chest_item||command.type==SurvivalCommand::feed||command.type==SurvivalCommand::tame;
    if(needs_entity){auto e=l.entities.find(command.entity);if(e==l.entities.end()||e->second.removed||std::hypot(e->second.x-p.px,e->second.z-p.pz)>5||std::abs(surface_height(t,e->second.x,e->second.z)+1.5-p.py)>3)return "Entidade fora do alcance.";}
    if(command.item<0||command.item>=item_count)return "Item inválido.";
    // Single server thread: restore the host's individual fields on every return.
    struct Scope{SessionPlayer& p;Life& l;Scope(SessionPlayer& p,Life& l):p(p),l(l){p.exchange(l);}~Scope(){p.exchange(l);}} scope(p,l);
    auto item=Item(command.item);
    switch(command.type){
        case SurvivalCommand::harvest:return interact(l,command.entity,true);
        case SurvivalCommand::craft_item:return command.recipe>=0?w.craft_at(size_t(command.recipe)):"Receita inválida.";
        case SurvivalCommand::eat_item:return eat(l,item);
        case SurvivalCommand::equip_item:return equip(l,item);
        case SurvivalCommand::trade_item:return trade(l,command.entity,item,command.amount,command.positive);
        case SurvivalCommand::chest_item:return chest_transfer(l,command.entity,item,command.amount,command.positive);
        case SurvivalCommand::plant_crop:return plant(l,t,command.x,command.z);
        case SurvivalCommand::feed:return feed_animal(l,t,command.entity);
        case SurvivalCommand::tame:return tame_wolf(l,command.entity);
        case SurvivalCommand::research_era:return research(l);
    }
    return "Operação inválida.";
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
