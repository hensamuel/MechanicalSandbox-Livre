#pragma once
#include "msl/environment.hpp"
#include <array>
#include <map>
#include <string>
#include <string_view>
#include <vector>
#include <functional>
namespace msl::app {
enum class Item:int { wood,stone,ore,copper,iron,coal,seed,wheat,berry,meat,bread,coin,pickaxe,axe,hoe,sand,clay,glass,brick,steel,copper_wire,egg,milk,wool,leather,cooked_meat,iron_sword,iron_armor,count };
constexpr int item_count=int(Item::count);
using Inventory=std::array<int,item_count>;
struct Rules {bool keep_inventory=false,hunger=true,natural_regeneration=true,fall_damage=true,drowning=true,animal_spawn=true,npc_spawn=true,crop_growth=true,daylight_cycle=true,weather_cycle=true,mob_damage=true,do_drops=true,machine_damage=true,crop_irrigation=false,villager_schedule=true,resource_regrowth=true,tool_wear=false,death_cache=false,dynamic_economy=true,technology_progression=false,hostile_spawn=false,villager_work=false,seasons=false,temperature_damage=false,machine_wear=false,structural_loads=false;int difficulty=1;};
inline constexpr std::array<std::pair<const char*,bool Rules::*>,26> rule_fields{{{"keepInventory",&Rules::keep_inventory},{"doHunger",&Rules::hunger},{"naturalRegeneration",&Rules::natural_regeneration},{"fallDamage",&Rules::fall_damage},{"drowningDamage",&Rules::drowning},{"doAnimalSpawning",&Rules::animal_spawn},{"doNPCSpawning",&Rules::npc_spawn},{"doCropGrowth",&Rules::crop_growth},{"doDaylightCycle",&Rules::daylight_cycle},{"doWeatherCycle",&Rules::weather_cycle},{"mobDamage",&Rules::mob_damage},{"doEntityDrops",&Rules::do_drops},{"machineDamage",&Rules::machine_damage},{"doCropIrrigation",&Rules::crop_irrigation},{"doVillagerSchedules",&Rules::villager_schedule},{"doResourceRegrowth",&Rules::resource_regrowth},{"doToolWear",&Rules::tool_wear},{"doDeathCache",&Rules::death_cache},{"doEconomySimulation",&Rules::dynamic_economy},{"doTechnologyProgression",&Rules::technology_progression},{"doMobSpawning",&Rules::hostile_spawn},{"doVillagerWork",&Rules::villager_work},{"doSeasons",&Rules::seasons},{"doTemperatureDamage",&Rules::temperature_damage},{"doMachineWear",&Rules::machine_wear},{"doStructuralLoads",&Rules::structural_loads}}};
enum class EntityKind:int { tree,bush,rock,ore,cow,sheep,chicken,wolf,villager,crop,house,market,well,chest,sand_deposit,clay_deposit,death_cache,ruin,boar,night_stalker };
struct WorldEntity {int id=0;EntityKind kind=EntityKind::tree;double x=0,z=0,hp=1,growth=0;bool removed=false;int stock=12;double cooldown=0;bool tamed=false;Inventory stored{};bool merchant_initialized=false;double produce_cooldown=0,juvenile=0;};
struct Waypoint {std::string name;double x=0,y=0,z=0;};
struct Life {bool enabled=false,survival=false,initialized=false;Rules rules;Inventory items{};std::array<int,3> tool_health{100,100,100};std::array<int,8> hotbar{int(Item::pickaxe),int(Item::axe),int(Item::hoe),int(Item::berry),int(Item::bread),int(Item::meat),int(Item::wood),int(Item::stone)};int hotbar_selected=0;bool sword_equipped=false,armor_equipped=false;double attack_cooldown=0;double entity_clock=0;double temperature=22;double health=20,food=20,stamina=20,oxygen=20,age=0,px=0,py=2,pz=0,spawn_x=0,spawn_z=0;int deaths=0,next_id=1000001,technology=0;int64_t gathered=0,crafted=0,explored=0,defeated=0;std::map<int,WorldEntity> entities;std::set<SectorKey> generated;std::vector<Waypoint> waypoints;int active_waypoint=-1;struct RouteCache{SectorKey goal{};std::vector<SectorKey> steps;double expires=0;};std::map<int,RouteCache> npc_routes;};
struct Recipe {std::string_view name;Item output;int amount;Inventory cost;};
enum class Biome:int { meadow,forest,rocky,wetland,desert,tundra,mountain };
struct ClimateSample {double temperature=22,moisture=.5;int season=0,weather=0;double wind_x=0,wind_z=0;};
ClimateSample climate_at(const TerrainState&,double x,double z,double age,double hour,bool seasons);
std::string_view season_name(int);
Biome biome_at(const TerrainState&,double x,double z);
std::string_view biome_name(Biome);
std::string_view item_name(Item);
std::string_view entity_name(EntityKind);
const std::vector<Recipe>& recipes();
Inventory part_cost(std::string_view kind);
bool can_pay(const Life&,const Inventory&);
bool pay(Life&,const Inventory&);
void grant(Life&,Item,int);
Inventory mine_loot(const TerrainState&,VoxelKey);
Inventory regional_loot(const TerrainState&,VoxelKey);
void grant_mine_loot(Life&,const TerrainState&,VoxelKey);
void initialize_life(Life&);
std::string validate_life(const Life&);
std::string mark_waypoint(Life&,const TerrainState&,const std::string&);
std::string delete_waypoint(Life&,int);
std::string_view compass_direction(double dx,double dz);
void generate_life_sector(Life&,const TerrainState&,SectorKey);
void life_tick(Life&,const TerrainState&,double dt,double hour,bool moving,bool underwater,double fall_speed);
std::string craft(Life&,size_t recipe);
int technology_requirement(std::string_view kind);
std::string_view technology_name(int);
Inventory technology_cost(int next);
std::string research(Life&);
std::string_view recipe_station(size_t);
std::string_view profession_name(const WorldEntity&);
bool hostile(EntityKind);
std::vector<SectorKey> local_route(SectorKey start,SectorKey goal,const std::function<bool(SectorKey,SectorKey)>& passable,size_t budget=256);
std::string eat(Life&,Item);
std::string equip(Life&,Item);
std::string collect_animal_product(Life&,int id);
void sync_equipment(Life&);
std::string interact(Life&,int id,bool harvest);
std::string trade(Life&,int id,Item item,int amount,bool buy);
int trade_price(const Life&,const WorldEntity&,Item,bool buy);
void use_tool(Life&,Item);
std::string retrieve_death_cache(Life&,int id);
std::string plant(Life&,const TerrainState&,double x,double z);
std::string feed_animal(Life&,const TerrainState&,int id);
std::string build_structure(Life&,const TerrainState&,EntityKind,double x,double z);
std::string chest_transfer(Life&,int id,Item,int amount,bool deposit);
std::string tame_wolf(Life&,int id);
void respawn(Life&,int extent=192);
double obstacle_clearance(const WorldEntity&,double x,double z);
bool nearby(const Life&,const WorldEntity&,double range=5);
}
