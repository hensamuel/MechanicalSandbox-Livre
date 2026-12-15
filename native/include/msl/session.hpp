#pragma once
#include "msl/workshop.hpp"
#include <cstdint>
#include <span>
#include <vector>
namespace msl::app {
inline constexpr uint32_t session_protocol=3, session_max_frame=8*1024*1024;
struct SessionFrame {
    std::vector<uint8_t> bytes;
    size_t offset=0;
    bool push(std::span<const uint8_t>);
    // 0 = incomplete, 1 = frame, -1 = invalid length
    int take(std::string&);
};
std::vector<uint8_t> frame_message(std::string_view);
struct RemoteEdit {
    enum Type {add,connect,remove} type=add;
    int a=0,b=0;
    std::string kind;
    Vec3 position{};
};
std::string apply_remote_edit(Workshop&,const RemoteEdit&,bool running,bool allow_edit,int& created);
// Individual state, deliberately separate from the shared entities, world time and gamerules.
struct SessionPlayer {
    Inventory items{};std::array<int,3> tool_health{100,100,100};
    std::array<int,8> hotbar{int(Item::pickaxe),int(Item::axe),int(Item::hoe),int(Item::berry),int(Item::bread),int(Item::meat),int(Item::wood),int(Item::stone)};
    int hotbar_selected=0;bool sword_equipped=false,armor_equipped=false;
    double attack_cooldown=0,temperature=22,health=20,food=20,stamina=20,oxygen=20,px=0,py=2,pz=0,spawn_x=0,spawn_z=0;
    int deaths=0,technology=0;int64_t gathered=0,crafted=0,explored=0,defeated=0;
    std::vector<Waypoint> waypoints;int active_waypoint=-1;
    void exchange(Life&) noexcept;
};
struct SurvivalCommand {
    enum Type{harvest,craft_item,eat_item,equip_item,trade_item,chest_item,plant_crop,feed,tame,research_era} type=harvest;
    int entity=0,item=0,amount=1,recipe=0;bool positive=true;double x=0,z=0;
};
class SurvivalSession {
    std::map<uint32_t,SessionPlayer> players_;
public:
    static constexpr size_t max_players=8;
    const SessionPlayer* player(uint32_t)const;
    bool join(uint32_t,const State&);
    bool leave(uint32_t);
    bool move(uint32_t,const State&,double axis_x,double axis_z,double server_dt);
    void tick(double server_dt);
    std::string execute(uint32_t,Workshop&,const SurvivalCommand&);
};
}
