#include "msl/workshop.hpp"
#include "msl/part_geometry.hpp"
#include "msl/creature_geometry.hpp"
#include <algorithm>
#include <cmath>
#include <random>
#include <numeric>
#include <queue>
namespace msl::app {
namespace {int ix(Item i){return int(i);} Inventory cost(std::initializer_list<std::pair<Item,int>> rows){Inventory r{};for(auto [i,n]:rows)r[ix(i)]=n;return r;}bool finite(double v,double lo,double hi){return std::isfinite(v)&&v>=lo&&v<=hi;}int price(Item i){switch(i){case Item::wood:case Item::stone:case Item::seed:case Item::berry:return 2;case Item::wheat:case Item::coal:case Item::ore:return 3;case Item::copper:case Item::iron:case Item::meat:case Item::bread:return 5;case Item::sand:case Item::clay:return 2;case Item::glass:case Item::brick:case Item::copper_wire:return 4;case Item::steel:return 8;case Item::egg:case Item::milk:return 3;case Item::wool:case Item::leather:return 5;case Item::cooked_meat:return 7;case Item::iron_sword:return 18;case Item::iron_armor:return 42;case Item::pickaxe:case Item::axe:case Item::hoe:return 12;default:return 0;}}}
namespace {
uint32_t climate_hash(uint32_t h){h^=h>>16;h*=0x7feb352du;h^=h>>15;h*=0x846ca68bu;return h^(h>>16);}
double climate_noise(double x,double z,uint32_t seed){x=std::clamp(x,-10000.,10000.)/150;z=std::clamp(z,-10000.,10000.)/150;int a=int(std::floor(x)),b=int(std::floor(z));double u=x-a,v=z-b;u=u*u*(3-2*u);v=v*v*(3-2*v);auto sample=[&](int i,int j){return double(climate_hash(seed^uint32_t(i)*73856093u^uint32_t(j)*19349663u))/4294967295.;};return std::lerp(std::lerp(sample(a,b),sample(a+1,b),u),std::lerp(sample(a,b+1),sample(a+1,b+1),u),v);}
}
ClimateSample climate_at(const TerrainState& t,double x,double z,double age,double hour,bool seasons){
    ClimateSample q;if(!std::isfinite(x)||!std::isfinite(z)||!std::isfinite(age)||!std::isfinite(hour))return q;
    uint32_t seed=uint32_t(t.seed);double warmth=climate_noise(x,z,seed^0x38a9df1u);q.moisture=climate_noise(x,z,seed^0x91bf207u);
    q.season=seasons?int(std::fmod(std::max(0.,age)/2880.,4.)):0;
    double season=seasons?std::array<double,4>{0,7,-1,-10}[q.season]:0;
    q.temperature=3+warmth*34+season+5*std::cos((hour-14)*.2617993878)-std::max(0.,surface_height(t,x,z))*.35;
    uint32_t tick=uint32_t(std::fmod(std::max(0.,age)/180.,4294967295.)),hash=climate_hash(seed^tick*0x9e3779b9u);double chance=double(hash%1000)/1000;
    q.weather=chance<q.moisture*.35?2:chance<.65?1:0;double angle=double((hash>>10)%6283)/1000,speed=1+double((hash>>23)%20)*.45+(q.weather==2?3:0);q.wind_x=std::cos(angle)*speed;q.wind_z=std::sin(angle)*speed;return q;
}
std::string_view season_name(int i){static constexpr std::string_view names[]={"Primavera","Verão","Outono","Inverno"};return i>=0&&i<4?names[i]:"?";}
Biome biome_at(const TerrainState& t,double x,double z){if(!std::isfinite(x)||!std::isfinite(z))return Biome::meadow;if(t.climate_profile==1){auto q=climate_at(t,x,z,0,14,false);double h=surface_height(t,x,z);if(h>8)return Biome::mountain;if(q.temperature<13)return Biome::tundra;if(q.temperature>28&&q.moisture<.45)return Biome::desert;if(q.moisture>.70)return Biome::wetland;if(q.moisture>.48)return Biome::forest;if(q.moisture<.24)return Biome::rocky;return Biome::meadow;}int a=int(std::floor(std::clamp(x,-10000.,10000.)/72)),b=int(std::floor(std::clamp(z,-10000.,10000.)/72));uint32_t h=uint32_t(t.seed)^uint32_t(a)*73856093u^uint32_t(b)*19349663u;h^=h>>16;h*=0x7feb352du;h^=h>>15;h*=0x846ca68bu;h^=h>>16;return Biome(h%4);}
std::string_view biome_name(Biome b){static constexpr std::string_view names[]={"Pradaria","Floresta","Região rochosa","Terras úmidas","Deserto","Tundra","Serra"};return int(b)>=0&&int(b)<7?names[int(b)]:"?";}
std::string_view item_name(Item i){static constexpr std::string_view names[]={"Madeira","Pedra","Minério de ferro","Cobre","Ferro","Carvão","Sementes","Trigo","Frutas","Carne","Pão","Moedas","Picareta","Machado","Enxada","Areia","Argila","Vidro","Tijolo","Aço","Fio de cobre","Ovo","Leite","Lã","Couro","Carne assada","Espada de ferro","Armadura de ferro"};return ix(i)>=0&&ix(i)<item_count?names[ix(i)]:"?";}
std::string_view entity_name(EntityKind k){static constexpr std::string_view names[]={"Árvore","Arbusto","Rocha","Minério","Vaca","Ovelha","Galinha","Lobo","Morador","Plantação","Casa","Mercado","Poço","Baú","Depósito de areia","Depósito de argila","Mochila perdida","Ruína antiga","Javali","Criatura noturna"};return int(k)>=0&&int(k)<20?names[int(k)]:"?";}
const std::vector<Recipe>& recipes(){static const std::vector<Recipe> r={{"Picareta",Item::pickaxe,1,cost({{Item::wood,2},{Item::stone,3}})},{"Machado",Item::axe,1,cost({{Item::wood,2},{Item::stone,3}})},{"Enxada",Item::hoe,1,cost({{Item::wood,2},{Item::stone,2}})},{"Fundir ferro",Item::iron,1,cost({{Item::ore,2},{Item::coal,1}})},{"Assar pão",Item::bread,2,cost({{Item::wheat,3},{Item::coal,1}})},{"Fundir vidro",Item::glass,2,cost({{Item::sand,3},{Item::coal,1}})},{"Cozer tijolos",Item::brick,4,cost({{Item::clay,3},{Item::coal,1}})},{"Produzir aço",Item::steel,2,cost({{Item::iron,2},{Item::coal,2}})},{"Estirar fio de cobre",Item::copper_wire,4,cost({{Item::copper,1}})},{"Assar carne",Item::cooked_meat,2,cost({{Item::meat,2},{Item::coal,1}})},{"Forjar espada",Item::iron_sword,1,cost({{Item::iron,3},{Item::wood,1}})},{"Forjar armadura",Item::iron_armor,1,cost({{Item::iron,8},{Item::leather,2}})}};return r;}
std::string_view technology_name(int tier){static constexpr std::string_view names[]={"Primitiva","Metalúrgica","Industrial","Elétrica","Automação"};return tier>=0&&tier<5?names[tier]:"?";}
Inventory technology_cost(int next){switch(next){case 1:return cost({{Item::iron,1},{Item::stone,6}});case 2:return cost({{Item::steel,2},{Item::iron,4}});case 3:return cost({{Item::copper_wire,8},{Item::steel,2}});case 4:return cost({{Item::copper_wire,12},{Item::glass,4},{Item::steel,4}});default:return {};}}
std::string research(Life& l){if(!l.enabled)return "Ative o mundo.";if(l.technology>=4)return "Todas as eras estão disponíveis.";if(!pay(l,technology_cost(l.technology+1)))return "Materiais insuficientes para pesquisa.";l.technology++;return {};}
std::string_view recipe_station(size_t n){if(n==3||n==4||n==5||n==6||n==7||n==9)return "furnace";if(n>=8)return "crafting_bench";return {};}
int technology_requirement(std::string_view k){if(k=="rail_segment"||k=="rail_wheel"||k=="vehicle_seat")return 2;if(k=="crafting_bench"||k=="furnace"||k=="item_buffer")return 0;auto cat=part_category(k);if(cat=="Estruturas")return k=="steel_beam"?2:0;if(cat=="Fluidos")return 2;if(cat=="Eletricidade")return 3;if(cat=="Automação"||cat=="Instrumentação")return 4;if(k=="combustion_engine"||k=="industrial_processor"||k=="conveyor"||k=="drill")return 2;if(k=="motor"||k=="brushless_motor"||k=="stepper_motor")return 3;return 1;}
bool hostile(EntityKind k){return k==EntityKind::wolf||k==EntityKind::boar||k==EntityKind::night_stalker;}
std::string_view profession_name(const WorldEntity& e){if(e.kind!=EntityKind::villager)return "Comerciante";switch(e.id%3){case 0:return "Agricultor";case 1:return "Ferreiro";default:return "Carpinteiro";}}
Inventory part_cost(std::string_view kind){auto s=spec(kind);if(!s)return {};int n=std::clamp(int(std::ceil(s->mass)),1,12);if(kind=="rail_segment")return cost({{Item::steel,4},{Item::wood,3}});if(kind=="rail_wheel")return cost({{Item::steel,4},{Item::iron,2}});if(kind=="vehicle_seat")return cost({{Item::wood,2},{Item::leather,2},{Item::iron,1}});if(kind=="crafting_bench")return cost({{Item::wood,6}});if(kind=="furnace")return cost({{Item::stone,10}});if(kind=="wood_wall"||kind=="wood_floor"||kind=="wood_door"||kind=="stairs"||kind=="fence_panel")return cost({{Item::wood,n+2}});if(kind=="stone_wall")return cost({{Item::stone,n+2}});if(kind=="brick_wall"||kind=="roof_panel")return cost({{Item::brick,n+2}});if(kind=="glass_window")return cost({{Item::glass,3},{Item::wood,1}});if(kind=="steel_beam")return cost({{Item::steel,n}});auto cat=part_category(kind);if(cat=="Estruturas")return cost({{Item::wood,n},{Item::stone,n}});if(cat=="Mecânica")return cost({{Item::iron,n},{Item::wood,1}});if(cat=="Fluidos")return cost({{Item::iron,n},{Item::copper,1}});return cost({{Item::copper,n},{Item::iron,1},{Item::coal,1}});}
bool can_pay(const Life& l,const Inventory& c){if(!l.survival)return true;for(int i=0;i<item_count;++i)if(c[i]<0||l.items[i]<c[i])return false;return true;}
bool pay(Life& l,const Inventory& c){if(!can_pay(l,c))return false;if(l.survival)for(int i=0;i<item_count;++i)l.items[i]-=c[i];sync_equipment(l);return true;}
void grant(Life& l,Item i,int n){if(ix(i)>=0&&ix(i)<item_count&&n>0)l.items[ix(i)]=int(std::min<int64_t>(1000000000,int64_t(l.items[ix(i)])+n));}
Inventory mine_loot(const TerrainState& t,VoxelKey key){Inventory out{};if(key[1]<=0||!initial_solid(key))return out;out[ix(Item::stone)]=3;switch(mine_resource(t,key)){case MineResource::iron:out[ix(Item::ore)]=2;break;case MineResource::copper:out[ix(Item::copper)]=2;break;case MineResource::coal:out[ix(Item::coal)]=2;break;default:break;}return out;}
Inventory regional_loot(const TerrainState& t,VoxelKey key){Inventory out{};if(!regional_mineable(t,key))return out;out[ix(Item::stone)]=3;switch(regional_resource(t,key)){case MineResource::iron:out[ix(Item::ore)]=2;break;case MineResource::copper:out[ix(Item::copper)]=2;break;case MineResource::coal:out[ix(Item::coal)]=2;break;default:break;}return out;}
void grant_mine_loot(Life& l,const TerrainState& t,VoxelKey key){if(!l.enabled||!l.rules.do_drops||!t.removed.contains(key))return;auto items=mine_loot(t,key);for(int i=0;i<item_count;++i)grant(l,Item(i),items[i]);}
void initialize_life(Life& l){l.enabled=true;if(l.initialized)return;l.initialized=true;grant(l,Item::berry,3);grant(l,Item::seed,2);}
namespace {
bool livestock(EntityKind kind){return kind>=EntityKind::cow&&kind<=EntityKind::chicken;}
bool mobile_creature(EntityKind kind){return (kind>=EntityKind::cow&&kind<=EntityKind::villager)||kind==EntityKind::boar||kind==EntityKind::night_stalker;}
}
// Distância assinada ao contorno horizontal de cada obstáculo.
double obstacle_clearance(const WorldEntity& o,double x,double z){
    double a,b;
    switch(o.kind){
        case EntityKind::tree: return std::hypot(x-o.x,z-o.z)-.25;
        case EntityKind::ore: case EntityKind::rock:a=.575;b=.47;break;
        case EntityKind::house:a=2;b=1.75;break;
        case EntityKind::well:a=b=.9;break;
        case EntityKind::market:a=1.2;b=.7;break;
        case EntityKind::chest:a=.55;b=.375;break;
        case EntityKind::ruin:a=1.5;b=1.25;break;
        default:return 1.e6;
    }
    double dx=std::abs(x-o.x)-a,dz=std::abs(z-o.z)-b;
    return std::hypot(std::max(0.,dx),std::max(0.,dz))+std::min(0.,std::max(dx,dz));
}
bool nearby(const Life& l,const WorldEntity& e,double r){return std::hypot(e.x-l.px,e.z-l.pz)<=r;}
std::string mark_waypoint(Life& l,const TerrainState& t,const std::string& name){int e=world_radius(t);if(!l.enabled||l.waypoints.size()>=128||name.empty()||name.size()>80||!finite(l.px,-e,e)||!finite(l.pz,-e,e)||!finite(l.py,-10000,10000))return "Marcador inválido ou limite atingido.";l.waypoints.push_back({name,l.px,l.py,l.pz});l.active_waypoint=int(l.waypoints.size())-1;return {};}
std::string delete_waypoint(Life& l,int i){if(i<0||i>=int(l.waypoints.size()))return "Marcador inválido.";l.waypoints.erase(l.waypoints.begin()+i);if(l.active_waypoint==i)l.active_waypoint=-1;else if(l.active_waypoint>i)--l.active_waypoint;return {};}
std::string_view compass_direction(double dx,double dz){if(!std::isfinite(dx)||!std::isfinite(dz)||std::hypot(dx,dz)<.01)return "Aqui";constexpr std::array<std::string_view,8> names{"N","NE","L","SE","S","SO","O","NO"};int i=int(std::floor(std::atan2(dx,-dz)*4/3.141592653589793+.5));return names[(i+8)%8];}
std::string validate_life(const Life& l){if(l.waypoints.size()>128||l.active_waypoint< -1||l.active_waypoint>=int(l.waypoints.size()))return "Marcadores inválidos.";for(auto& p:l.waypoints)if(p.name.empty()||p.name.size()>80||!finite(p.x,-768,768)||!finite(p.z,-768,768)||!finite(p.y,-10000,10000))return "Marcador inválido.";if(!finite(l.health,0,20)||!finite(l.food,0,20)||!finite(l.stamina,0,20)||!finite(l.oxygen,0,20)||!finite(l.age,0,1e12)||!finite(l.temperature,-100,100)||!finite(l.px,-10000,10000)||!finite(l.py,-10000,10000)||!finite(l.pz,-10000,10000)||!finite(l.spawn_x,-768,768)||!finite(l.spawn_z,-768,768)||l.rules.difficulty<0||l.rules.difficulty>3||l.deaths<0||l.technology<0||l.technology>4||l.gathered<0||l.crafted<0||l.explored<0||l.defeated<0||l.next_id<1000001||l.generated.size()>4096)return "Estado de sobrevivência inválido.";for(int n:l.items)if(n<0||n>1000000000)return "Inventário inválido.";for(auto [id,e]:l.entities)if(id!=e.id||id<=0||(id>=1000001&&id>=l.next_id)||int(e.kind)<0||int(e.kind)>19||!finite(e.x,-768,768)||!finite(e.z,-768,768)||!finite(e.hp,0,100)||!finite(e.growth,0,1)||!finite(e.cooldown,0,600)||!finite(e.produce_cooldown,0,600)||!finite(e.juvenile,0,120)||(e.juvenile>0&&!livestock(e.kind))||e.stock<0||e.stock>1000000)return "Entidade inválida.";for(int hp:l.tool_health)if(hp<1||hp>100)return "Durabilidade inválida.";for(int i:l.hotbar)if(i<0||i>=item_count)return "Atalho inválido.";if(l.hotbar_selected<0||l.hotbar_selected>=8||!finite(l.attack_cooldown,0,1))return "Equipamento inválido.";for(auto& [id,e]:l.entities){int64_t total=0;bool merchant=e.kind==EntityKind::market||e.kind==EntityKind::villager;int cap=e.kind==EntityKind::death_cache?1000000000:merchant?10000:256;for(int n:e.stored){if(n<0||n>cap)return "Estoque inválido.";total+=n;}if((e.kind==EntityKind::chest&&total>256)||(total&&e.kind!=EntityKind::chest&&e.kind!=EntityKind::death_cache&&!merchant)||(e.merchant_initialized&&!merchant)||(e.tamed&&e.kind!=EntityKind::wolf))return "Estado de entidade inválido.";}return {};}
void generate_life_sector(Life& l,const TerrainState& t,SectorKey k){int extent=world_radius(t);if(!l.enabled||t.mode!=4||k[0]< -extent||k[0]>=extent||k[1]< -extent||k[1]>=extent||k[0]%24||k[1]%24||l.generated.contains(k))return;l.generated.insert(k);++l.explored;uint32_t seed=uint32_t(t.seed)^uint32_t(k[0])*73856093u^uint32_t(k[1])*19349663u;std::mt19937 rng(seed);std::uniform_real_distribution<double> legacy(2,22);auto u=[&](auto& random){return t.generator==1?2+20*double(random())/4294967296.:legacy(random);};bool central=k[0]>=-192&&k[0]<192&&k[1]>=-192&&k[1]<192;int base=central?1+((k[0]+192)/24*16+(k[1]+192)/24)*32:10000+((k[0]+768)/24*64+(k[1]+768)/24)*32;
 auto add=[&](int slot,EntityKind kind,double x,double z){if(base_water(t,x,z).present||regional_entrance(t,x,z)||(x>=16&&x<=64&&std::abs(z)<10)||(x>=22&&x<=50&&z>=22&&z<=50))return;int id=base+slot;l.entities.try_emplace(id,WorldEntity{id,kind,x,z,kind==EntityKind::night_stalker?12.:hostile(kind)?8.:kind>=EntityKind::cow&&kind<=EntityKind::chicken?5.:1.,0,false,12});};
 auto biome=biome_at(t,k[0]+12,k[1]+12);for(int i=0;i<9;++i){double x=k[0]+u(rng),z=k[1]+u(rng);auto kind=i<3?EntityKind::tree:i<5?EntityKind::bush:i<7?EntityKind::rock:EntityKind::ore;if(biome==Biome::forest&&i==5)kind=EntityKind::tree;if(biome==Biome::rocky&&i<2)kind=EntityKind::ore;if(biome==Biome::wetland&&i==6)kind=EntityKind::clay_deposit;if(biome==Biome::desert){if(i<3)kind=EntityKind::sand_deposit;if(i==3)continue;}if(biome==Biome::tundra&&i<2)kind=EntityKind::rock;if(biome==Biome::mountain&&i<4)kind=EntityKind::ore;add(i,kind,x,z);}for(int i=0;i<2;++i){double x=k[0]+u(rng),z=k[1]+u(rng);add(14+i,i==0?EntityKind::sand_deposit:EntityKind::clay_deposit,x,z);}
 if(l.rules.animal_spawn)for(int i=0;i<4;++i){double x=k[0]+u(rng),z=k[1]+u(rng);add(10+i,EntityKind(int(EntityKind::cow)+(i==3&&seed%3?2:i)),x,z);}
 if(t.generator==1&&l.rules.hostile_spawn){if(seed%5==0)add(29,EntityKind::boar,k[0]+u(rng),k[1]+u(rng));if(seed%4==0)add(30,EntityKind::night_stalker,k[0]+u(rng),k[1]+u(rng));}if(t.generator==1&&l.rules.technology_progression&&seed%23==0)add(31,EntityKind::ruin,k[0]+12,k[1]+12);
 if(l.rules.npc_spawn&&((k[0]==-72&&k[1]==24)||(k[0]==48&&k[1]==48)||(k[0]==0&&k[1]==24)||(!central&&seed%64==0))){for(int i=0;i<3;++i){add(16+i,EntityKind::house,k[0]+5+i*7,k[1]+5);add(20+i,EntityKind::villager,k[0]+5+i*7,k[1]+12);}add(24,EntityKind::market,k[0]+5,k[1]+19);add(25,EntityKind::well,k[0]+18,k[1]+19);for(int i=0;i<3;++i)add(26+i,EntityKind::crop,k[0]+10+i*2,k[1]+18);}
}
void respawn(Life& l,int extent){if(l.deaths<2147483647)++l.deaths;if(!l.rules.keep_inventory){if(l.rules.death_cache&&l.next_id<2147483646&&std::any_of(l.items.begin(),l.items.end(),[](int n){return n>0;})){int id=l.next_id++;WorldEntity e{id,EntityKind::death_cache,std::clamp(l.px,1.-extent,extent-1.),std::clamp(l.pz,1.-extent,extent-1.)};e.stored=l.items;l.entities.emplace(id,e);}l.items={};l.tool_health={100,100,100};l.sword_equipped=l.armor_equipped=false;l.attack_cooldown=0;}l.health=l.food=l.stamina=l.oxygen=20;l.px=l.spawn_x;l.pz=l.spawn_z;l.py=2;}
std::vector<SectorKey> local_route(SectorKey start,SectorKey goal,const std::function<bool(SectorKey,SectorKey)>& passable,size_t budget){
    if(start==goal||!passable||!budget)return {};budget=std::min<size_t>(budget,1024);
    struct Node{SectorKey p;int g=0,h=0;};auto less=[](const Node& a,const Node& b){if(a.g+a.h!=b.g+b.h)return a.g+a.h>b.g+b.h;if(a.h!=b.h)return a.h>b.h;return a.p>b.p;};std::priority_queue<Node,std::vector<Node>,decltype(less)> open(less);std::map<SectorKey,int> cost;std::map<SectorKey,SectorKey> parent;auto h=[&](SectorKey p){return std::abs(p[0]-goal[0])+std::abs(p[1]-goal[1]);};open.push({start,0,h(start)});cost[start]=0;SectorKey best=start;size_t visited=0;
    constexpr SectorKey dirs[]={{1,0},{0,1},{-1,0},{0,-1}};while(!open.empty()&&visited<budget){auto node=open.top();open.pop();if(cost[node.p]!=node.g)continue;++visited;if(h(node.p)<h(best))best=node.p;if(node.p==goal){best=goal;break;}for(auto d:dirs){SectorKey q{node.p[0]+d[0],node.p[1]+d[1]};if(!passable(node.p,q))continue;int g=node.g+1;auto it=cost.find(q);if(it!=cost.end()&&it->second<=g)continue;cost[q]=g;parent[q]=node.p;open.push({q,g,h(q)});}}
    std::vector<SectorKey> path;for(auto q=best;q!=start;){path.push_back(q);auto it=parent.find(q);if(it==parent.end())return {};q=it->second;}std::reverse(path.begin(),path.end());return path;
}
void life_tick(Life& l,const TerrainState& t,double dt,double hour,bool moving,bool underwater,double fall){if(!l.enabled||!finite(dt,0,1))return;l.age+=dt;if(t.climate_profile==1){auto climate=climate_at(t,l.px,l.pz,l.age,hour,l.rules.seasons);double target=climate.temperature-(underwater?5:0);l.temperature+=(target-l.temperature)*(1-std::exp(-dt/20));if(l.survival&&l.rules.temperature_damage&&l.rules.difficulty>0){double stress=std::max(0.,-5-l.temperature)+std::max(0.,l.temperature-42);l.health=std::max(0.,l.health-stress*dt*.025*(l.armor_equipped?.65:1));}}l.attack_cooldown=std::max(0.,l.attack_cooldown-dt);sync_equipment(l);if(l.survival){auto& r=l.rules;if(r.hunger&&r.difficulty>0)l.food=std::max(0.,l.food-dt*(moving?.025:.006));if(r.natural_regeneration&&l.food>=16)l.health=std::min(20.,l.health+dt*.14);if(l.food<=0&&r.hunger&&r.difficulty>0)l.health=std::max(0.,l.health-dt*.15);l.stamina=std::clamp(l.stamina+dt*(moving?-.12:.7),0.,20.);l.oxygen=std::clamp(l.oxygen+dt*(underwater?-1:4),0.,20.);if(r.drowning&&l.oxygen<=0)l.health=std::max(0.,l.health-dt*2);if(r.fall_damage&&fall>9)l.health=std::max(0.,l.health-(fall-9)*.65);}
 if(l.health<=0)respawn(l,world_radius(t));l.entity_clock+=dt;if(l.entity_clock<.2)return;dt=l.entity_clock;l.entity_clock=0;
 std::map<SectorKey,std::vector<const WorldEntity*>> obstacles,occupied_cells;
 for(auto& [id,e]:l.entities)if(!e.removed){SectorKey key{int(std::floor(e.x/8)),int(std::floor(e.z/8))};occupied_cells[key].push_back(&e);if(e.kind==EntityKind::house||e.kind==EntityKind::well||e.kind==EntityKind::market||e.kind==EntityKind::chest||e.kind==EntityKind::ruin||e.kind==EntityKind::tree||e.kind==EntityKind::rock||e.kind==EntityKind::ore)obstacles[key].push_back(&e);}
 size_t route_budget=8;for(auto it=l.npc_routes.begin();it!=l.npc_routes.end();){auto entity=l.entities.find(it->first);if(entity==l.entities.end()||entity->second.removed||!nearby(l,entity->second,56))it=l.npc_routes.erase(it);else ++it;}
 auto space_free=[&](const WorldEntity& e){int gx=int(std::floor(e.x/8)),gz=int(std::floor(e.z/8));for(int a=-1;a<=1;++a)for(int b=-1;b<=1;++b){auto it=occupied_cells.find({gx+a,gz+b});if(it!=occupied_cells.end())for(auto* q:it->second)if(q->id!=e.id&&!q->removed&&std::hypot(e.x-q->x,e.z-q->z)<1.5)return false;}return true;};
 for(auto& [id,e]:l.entities){if(e.removed){if(l.rules.resource_regrowth&&(e.kind==EntityKind::tree||e.kind==EntityKind::bush)){e.cooldown=std::max(0.,e.cooldown-dt);if(e.cooldown==0&&!nearby(l,e,6)){if(space_free(e)){e.removed=false;occupied_cells[{int(std::floor(e.x/8)),int(std::floor(e.z/8))}].push_back(&e);}else e.cooldown=60;}}else if(l.rules.hostile_spawn&&(e.kind==EntityKind::boar||e.kind==EntityKind::night_stalker)){e.cooldown=std::max(0.,e.cooldown-dt);if(e.cooldown==0&&!nearby(l,e,12)&&space_free(e)){e.hp=e.kind==EntityKind::boar?8:12;e.removed=false;}}continue;}e.juvenile=std::max(0.,e.juvenile-dt);e.cooldown=std::max(0.,e.cooldown-dt);if(livestock(e.kind)&&e.cooldown==0)e.growth=0;e.produce_cooldown=std::max(0.,e.produce_cooldown-dt);if((e.kind==EntityKind::villager||e.kind==EntityKind::market)&&e.cooldown==0){if(e.merchant_initialized){for(int i=0;i<item_count;++i)if(price(Item(i))&&e.stored[i]<12){bool produce=true;if(l.rules.villager_work&&e.kind==EntityKind::villager){Item item=Item(i);int role=e.id%3;produce=role==0?(item==Item::wheat||item==Item::berry||item==Item::seed||item==Item::bread):role==1?(item==Item::iron||item==Item::steel||item==Item::copper_wire):item==Item::wood||item==Item::axe||item==Item::hoe;}if(produce)++e.stored[i];}}else if(e.stock<12)++e.stock;e.cooldown=30;}if(e.kind==EntityKind::crop&&l.rules.crop_growth){double rate=1;if(l.rules.crop_irrigation){bool wet=t.water.rain;for(int a=-1;a<=1&&!wet;++a)for(int b=-1;b<=1&&!wet;++b){auto it=obstacles.find({int(std::floor(e.x/8))+a,int(std::floor(e.z/8))+b});if(it!=obstacles.end())for(auto* o:it->second)if(o->kind==EntityKind::well&&std::hypot(o->x-e.x,o->z-e.z)<7){wet=true;break;}}for(int a=-1;a<=1&&!wet;++a)for(int b=-1;b<=1&&!wet;++b){double x=e.x+a*2,z=e.z+b*2;wet=sample_water(t,x,surface_height(t,x,z),z).present;}rate=wet?1.:.2;}if(t.climate_profile==1&&l.rules.seasons){auto q=climate_at(t,e.x,e.z,l.age,hour,true);rate*=std::clamp((q.temperature+2)/16.,.1,1.);}e.growth=std::min(1.,e.growth+dt*rate/90);}if(mobile_creature(e.kind)&&nearby(l,e,48)){
    const double body_radius=fauna::radius(e.kind)*fauna::maturity(e);
    auto navigable=[&](double x,double z,bool leaving){
        int gx=int(std::floor(x/8)),gz=int(std::floor(z/8));
        for(int a=-1;a<=1;++a)for(int b=-1;b<=1;++b){
            auto it=obstacles.find({gx+a,gz+b});if(it==obstacles.end())continue;
            for(auto* o:it->second){
                double gap=obstacle_clearance(*o,x,z);
                if(gap<body_radius&&(!leaving||gap<=obstacle_clearance(*o,e.x,e.z)+.00001))return false;
            }
        }
        return true;
    };
    double a=std::sin(l.age*.17+id)*3+id;double speed=hostile(e.kind)?1.2:.45;if(e.kind==EntityKind::night_stalker&&hour>=6&&hour<=18)speed=0;double dx=std::cos(a),dz=std::sin(a);bool seek=false;double goal_x=0,goal_z=0;if(e.kind==EntityKind::villager&&l.rules.villager_schedule){const WorldEntity* target=nullptr;double best=24;auto goal=hour<6||hour>=19?EntityKind::house:hour<12?EntityKind::well:EntityKind::market;int gx=int(std::floor(e.x/8)),gz=int(std::floor(e.z/8));for(int a=-3;a<=3;++a)for(int b=-3;b<=3;++b){auto it=obstacles.find({gx+a,gz+b});if(it==obstacles.end())continue;for(auto* o:it->second)if(o->kind==goal){double dist=std::hypot(o->x-e.x,o->z-e.z);if(dist<best){best=dist;target=o;}}}if(target){if(best>2.8){dx=(target->x-e.x)/best;dz=(target->z-e.z)/best;seek=true;goal_x=target->x-dx*2.9;goal_z=target->z-dz*2.9;}else speed=0;}}if(e.kind==EntityKind::wolf&&e.tamed){double dist=std::hypot(l.px-e.x,l.pz-e.z);if(dist>3&&dist<40){dx=(l.px-e.x)/dist;dz=(l.pz-e.z)/dist;seek=true;goal_x=l.px-dx*2.5;goal_z=l.pz-dz*2.5;}else speed=0;}
 if(hostile(e.kind)&&!e.tamed&&l.survival&&l.rules.mob_damage&&l.rules.difficulty>0&&(e.kind==EntityKind::boar||hour<6||hour>18)&&nearby(l,e,10)){double dist=std::max(.01,std::hypot(l.px-e.x,l.pz-e.z));dx=(l.px-e.x)/dist;dz=(l.pz-e.z)/dist;seek=true;goal_x=l.px;goal_z=l.pz;if(dist<1.8&&std::abs(l.py-surface_height(t,e.x,e.z)-1)<2.5)l.health=std::max(0.,l.health-dt*.8*l.rules.difficulty*(l.armor_equipped?.5:1.));}
 double bound=world_radius(t)-1.;
 if(livestock(e.kind)&&e.hp<5&&nearby(l,e,7)){double dist=std::hypot(e.x-l.px,e.z-l.pz);if(dist>.01){dx=(e.x-l.px)/dist;dz=(e.z-l.pz)/dist;speed=1.4;}}
 if(livestock(e.kind)&&e.hp>=5&&!seek){
    // O animal segue o alimento selecionado e descansa em intervalos individuais.
    int index=e.kind==EntityKind::chicken?ix(Item::seed):ix(Item::wheat);
    double d=std::hypot(e.x-l.px,e.z-l.pz);
    if(l.hotbar[l.hotbar_selected]==index&&(!l.survival||l.items[index]>0)&&d<7.5){
        if(d>1.65){dx=(l.px-e.x)/d;dz=(l.pz-e.z)/d;speed=.86;seek=true;goal_x=l.px-dx*1.45;goal_z=l.pz-dz*1.45;}
        else speed=0;
    }else if(std::fmod(l.age+double(id%53)*.79,13.)<3.1)speed=0;
 }
 if(seek&&speed>0){
    auto cell=[](double x,double z){return SectorKey{int(std::floor(x/2)),int(std::floor(z/2))};};auto start=cell(e.x,e.z),goal=cell(goal_x,goal_z);auto& cache=l.npc_routes[id];
    auto pass=[&](SectorKey from,SectorKey to){double x=2*to[0]+1,z=2*to[1]+1;if(std::abs(x)>bound||std::abs(z)>bound||base_water(t,x,z).present||regional_entrance(t,x,z)||std::abs(surface_height(t,x,z)-surface_height(t,2*from[0]+1,2*from[1]+1))>1.4)return false;return navigable(x,z,false);};
    if((cache.expires<=l.age||cache.goal!=goal)&&route_budget){--route_budget;cache.goal=goal;cache.expires=l.age+1.8;cache.steps=local_route(start,goal,pass,192);}
    while(!cache.steps.empty()&&cache.steps.front()==start)cache.steps.erase(cache.steps.begin());if(!cache.steps.empty()){auto step=cache.steps.front();double x=step[0]*2+1-e.x,z=step[1]*2+1-e.z,dist=std::hypot(x,z);if(dist>.1){dx=x/dist;dz=z/dist;}}
 }
 // Soft separation prevents animals and NPCs from converging on a single point.
 if(speed>0){double sx=0,sz=0;int cx=int(std::floor(e.x/8)),cz=int(std::floor(e.z/8));for(int a=-1;a<=1;++a)for(int b=-1;b<=1;++b){auto it=occupied_cells.find({cx+a,cz+b});if(it==occupied_cells.end())continue;for(auto* q:it->second){if(q->id==id||q->removed||!mobile_creature(q->kind))continue;double vx=e.x-q->x,vz=e.z-q->z,d=std::hypot(vx,vz);if(d>=1.5)continue;if(d<.001){vx=id<q->id?-1.:1.;vz=0;d=.001;}double weight=(1.5-d)/1.5;sx+=vx/std::max(d,1.)*weight;sz+=vz/std::max(d,1.)*weight;}}dx+=2*sx;dz+=2*sz;double norm=std::hypot(dx,dz);if(norm>1){dx/=norm;dz/=norm;}}
 if(speed<=0)continue;
 const double ground=surface_height(t,e.x,e.z);
 auto advance=[&](double vx,double vz){
    double x=std::clamp(e.x+vx*dt*speed,-bound,bound),z=std::clamp(e.z+vz*dt*speed,-bound,bound);
    if(std::abs(l.py-ground-1)<2.1){
        double next=std::hypot(l.px-x,l.pz-z);
        if(next<body_radius+.39&&next<std::hypot(l.px-e.x,l.pz-e.z))return false;
    }
    if(!navigable(x,z,true)||base_water(t,x,z).present||regional_entrance(t,x,z)||
       std::abs(surface_height(t,x,z)-ground)>=1)return false;
    e.x=x;e.z=z;return true;
 };
 if(!advance(dx,dz)){
    double side=(id%2==0?1.:-1.);
    if(!advance(-side*dz,side*dx))advance(side*dz,-side*dx);
 }
 }}
 if(l.health<=0)respawn(l,world_radius(t));}
std::string craft(Life& l,size_t n){auto& r=recipes();if(n>=r.size())return "Receita inválida.";if(!pay(l,r[n].cost))return "Materiais insuficientes.";grant(l,r[n].output,r[n].amount);l.crafted+=r[n].amount;return {};}
std::string eat(Life& l,Item i){int n=i==Item::berry?2:i==Item::bread||i==Item::cooked_meat?6:i==Item::meat||i==Item::milk||i==Item::egg?2:0;if(!n)return "Não é alimento.";if(!pay(l,cost({{i,1}})))return "Sem alimento.";l.food=std::min(20.,l.food+n);return {};}
void sync_equipment(Life& l){if(l.survival){if(!l.items[ix(Item::iron_sword)])l.sword_equipped=false;if(!l.items[ix(Item::iron_armor)])l.armor_equipped=false;}}
std::string equip(Life& l,Item i){if(i!=Item::iron_sword&&i!=Item::iron_armor)return "Selecione espada ou armadura.";if(l.survival&&!l.items[ix(i)])return "Equipamento não fabricado.";if(i==Item::iron_sword)l.sword_equipped=!l.sword_equipped;else l.armor_equipped=!l.armor_equipped;return {};}
std::string collect_animal_product(Life& l,int id){auto it=l.entities.find(id);if(it==l.entities.end()||it->second.removed||!nearby(l,it->second))return "Selecione um animal próximo.";auto& e=it->second;if(e.kind!=EntityKind::cow&&e.kind!=EntityKind::sheep&&e.kind!=EntityKind::chicken)return "Animal sem produto coletável.";if(e.juvenile>0)return "Filhote em crescimento.";if(e.produce_cooldown>0)return "Produto ainda não disponível.";e.produce_cooldown=90;if(l.rules.do_drops)grant(l,e.kind==EntityKind::cow?Item::milk:e.kind==EntityKind::sheep?Item::wool:Item::egg,1);return {};}
void use_tool(Life& l,Item tool){int k=int(tool)-int(Item::pickaxe);if(!l.survival||!l.rules.tool_wear||k<0||k>=3||l.items[ix(tool)]<=0)return;if(--l.tool_health[k]<=0){--l.items[ix(tool)];l.tool_health[k]=100;}}
std::string retrieve_death_cache(Life& l,int id){auto it=l.entities.find(id);if(it==l.entities.end()||it->second.removed||it->second.kind!=EntityKind::death_cache||!nearby(l,it->second))return "Mochila perdida fora do alcance.";auto& e=it->second;for(int i=0;i<item_count;++i){int n=std::min(e.stored[i],1000000000-l.items[i]);l.items[i]+=n;e.stored[i]-=n;}if(std::none_of(e.stored.begin(),e.stored.end(),[](int n){return n>0;}))e.removed=true;return {};}
std::string interact(Life& l,int id,bool harvest){auto it=l.entities.find(id);if(it==l.entities.end()||it->second.removed||!nearby(l,it->second))return "Aproxime-se da entidade.";auto& e=it->second;if(!harvest)return std::string(entity_name(e.kind));auto drop=[&](Item i,int n){if(l.rules.do_drops){grant(l,i,n);l.gathered+=n;}};switch(e.kind){case EntityKind::tree:drop(Item::wood,l.items[ix(Item::axe)]?5:2);use_tool(l,Item::axe);e.removed=true;e.cooldown=300;break;case EntityKind::bush:drop(Item::berry,3);drop(Item::seed,2);e.removed=true;e.cooldown=120;break;case EntityKind::rock:drop(Item::stone,l.items[ix(Item::pickaxe)]?5:2);use_tool(l,Item::pickaxe);e.removed=true;break;case EntityKind::ore:if(l.survival&&!l.items[ix(Item::pickaxe)])return "Fabrique uma picareta.";drop(Item::ore,3);drop(Item::copper,2);drop(Item::coal,2);use_tool(l,Item::pickaxe);e.removed=true;break;case EntityKind::death_cache:return retrieve_death_cache(l,id);case EntityKind::ruin:drop(Item::brick,6);drop(Item::coin,5);drop(Item::iron,2);e.removed=true;break;case EntityKind::sand_deposit:drop(Item::sand,5);e.removed=true;break;case EntityKind::clay_deposit:drop(Item::clay,4);e.removed=true;break;case EntityKind::crop:if(e.growth<1)return "Plantação ainda crescendo.";drop(Item::wheat,3);drop(Item::seed,2);e.growth=0;break;case EntityKind::cow:case EntityKind::sheep:case EntityKind::chicken:case EntityKind::wolf:case EntityKind::boar:case EntityKind::night_stalker:if(l.attack_cooldown>0)return "Aguarde o próximo ataque.";if(e.tamed)return "Animal domesticado protegido.";sync_equipment(l);l.attack_cooldown=.6;e.hp=std::max(0.,e.hp-(l.sword_equipped?5.:2.));if(e.hp==0){e.removed=true;++l.defeated;e.cooldown=240;if(e.kind==EntityKind::night_stalker)drop(Item::coin,3);else drop(Item::meat,2);if(e.kind==EntityKind::cow)drop(Item::leather,2);if(e.kind==EntityKind::sheep)drop(Item::wool,1);}break;default:return "Use o comércio com moradores ou mercado.";}return {};}
int trade_price(const Life& l,const WorldEntity& e,Item i,bool buy){int base=price(i);if(!base)return 0;if(!l.rules.dynamic_economy)return buy?base:std::max(1,base/2);int stock=e.merchant_initialized?e.stored[ix(i)]:std::min(12,e.stock);int ask=std::max(1,base+(stock<4?(base+1)/2:stock>24?-base/4:0));return buy?ask:std::max(1,ask/2);}
std::string trade(Life& l,int id,Item i,int n,bool buy){auto it=l.entities.find(id);int p=price(i);if(it==l.entities.end()||it->second.removed||!nearby(l,it->second)||!(it->second.kind==EntityKind::villager||it->second.kind==EntityKind::market)||n<1||n>100||!p)return "Comércio inválido.";auto& e=it->second;if(!e.merchant_initialized){for(int j=0;j<item_count;++j)if(price(Item(j)))e.stored[j]=std::min(12,e.stock);e.merchant_initialized=true;}int unit=trade_price(l,e,i,buy);if(buy){if(e.stored[ix(i)]<n||l.items[ix(i)]>1000000000-n||!pay(l,cost({{Item::coin,unit*n}})))return "Estoque ou moedas insuficientes.";e.stored[ix(i)]-=n;grant(l,i,n);}else{if(e.stored[ix(i)]>10000-n||l.items[ix(Item::coin)]>1000000000-unit*n||!pay(l,cost({{i,n}})))return "Sem mercadoria ou estoque cheio.";e.stored[ix(i)]+=n;grant(l,Item::coin,unit*n);}return {};}
std::string feed_animal(Life& l,const TerrainState& t,int id){
    auto it=l.entities.find(id);
    if(it==l.entities.end()||it->second.removed||!nearby(l,it->second)||!livestock(it->second.kind))return "Selecione um animal próximo.";
    auto& e=it->second;
    if(e.juvenile>0)return "Filhote em crescimento.";
    if(e.cooldown>0)return "Animal já alimentado.";
    Item food=e.kind==EntityKind::chicken?Item::seed:Item::wheat;
    if(!pay(l,cost({{food,1}})))return "Sem alimento adequado.";
    // For livestock only, growth=1 denotes the active feeding/breeding window.
    // Keep it distinct from the post-breeding cooldown and persist it using the existing codec.
    e.cooldown=60;e.growth=1;e.hp=std::min(5.,e.hp+2);
    if(!l.rules.animal_spawn||l.next_id>=2147483646)return {};
    WorldEntity* partner=nullptr;double best=4;
    for(auto& [other,b]:l.entities){
        if(other==id||b.removed||b.kind!=e.kind||b.growth!=1||b.cooldown<=0||b.juvenile>0)continue;
        double d=std::hypot(b.x-e.x,b.z-e.z);
        if(d<best){partner=&b;best=d;}
    }
    if(!partner)return {};
    double mx=(e.x+partner->x)*.5,mz=(e.z+partner->z)*.5,bound=world_radius(t)-1.;
    double ground=surface_height(t,mx,mz);
    for(double radius:{1.8,2.8})for(int i=0;i<8;++i){
        double angle=i*0.7853981633974483;
        double x=mx+radius*std::cos(angle),z=mz+radius*std::sin(angle);
        if(std::abs(x)>bound||std::abs(z)>bound||base_water(t,x,z).present||regional_entrance(t,x,z)||std::abs(surface_height(t,x,z)-ground)>1)continue;
        bool free=true;
        for(const auto& [other,q]:l.entities){
            if(q.removed)continue;
            double clearance=(q.kind==EntityKind::house||q.kind==EntityKind::market||q.kind==EntityKind::ruin)?3.:1.2;
            if(std::hypot(q.x-x,q.z-z)<clearance){free=false;break;}
        }
        if(!free)continue;
        e.growth=partner->growth=0;e.cooldown=partner->cooldown=120;
        int next=l.next_id++;
        WorldEntity child{next,e.kind,x,z,5,0,false,0,120};
        child.juvenile=120;
        l.entities.emplace(next,child);
        return {};
    }
    return {};
}
std::string build_structure(Life& l,const TerrainState& t,EntityKind kind,double x,double z){if(!l.enabled||t.mode!=4||(kind!=EntityKind::house&&kind!=EntityKind::chest))return "Construção inválida.";double bound=world_radius(t)-4.;if(!finite(x,-bound,bound)||!finite(z,-bound,bound)||std::hypot(x-l.px,z-l.pz)>5||base_water(t,x,z).present)return "Local inválido.";double radius=kind==EntityKind::house?4:1.5;if(std::hypot(x-l.px,z-l.pz)<(kind==EntityKind::house?2.6:1.))return "Afaste-se da construção.";for(auto& [id,e]:l.entities)if(!e.removed&&std::hypot(e.x-x,e.z-z)<radius+(e.kind==EntityKind::house?2:0))return "Local ocupado.";double height=surface_height(t,x,z);for(double a:{-1.,1.})for(double b:{-1.,1.})if(std::abs(surface_height(t,x+a*radius*.45,z+b*radius*.45)-height)>.65||base_water(t,x+a*radius*.45,z+b*radius*.45).present)return "Terreno inadequado.";auto materials=kind==EntityKind::house?cost({{Item::wood,16},{Item::stone,12}}):cost({{Item::wood,6}});if(l.next_id>=2147483646||!pay(l,materials))return "Materiais insuficientes.";int id=l.next_id++;l.entities.emplace(id,WorldEntity{id,kind,x,z,1,0,false,0});return {};}
std::string chest_transfer(Life& l,int id,Item item,int amount,bool deposit){auto it=l.entities.find(id);int i=ix(item);if(it==l.entities.end()||it->second.kind!=EntityKind::chest||it->second.removed||!nearby(l,it->second)||i<0||i>=item_count||amount<=0||amount>256)return "Baú ou quantidade inválida.";auto& stored=it->second.stored;if(deposit){if(l.items[i]<amount||std::accumulate(stored.begin(),stored.end(),0)+amount>256)return "Inventário insuficiente ou baú cheio.";l.items[i]-=amount;stored[i]+=amount;sync_equipment(l);}else{if(stored[i]<amount||l.items[i]>1000000000-amount)return "Quantidade indisponível.";stored[i]-=amount;l.items[i]+=amount;}return {};}
std::string tame_wolf(Life& l,int id){auto it=l.entities.find(id);if(it==l.entities.end()||it->second.removed||it->second.kind!=EntityKind::wolf||!nearby(l,it->second)||it->second.tamed)return "Selecione um lobo selvagem próximo.";if(!pay(l,cost({{Item::meat,3}})))return "São necessárias três carnes.";it->second.tamed=true;return {};}
std::string plant(Life& l,const TerrainState& t,double x,double z){double bound=world_radius(t)-1.;if(!finite(x,-bound,bound)||!finite(z,-bound,bound)||std::hypot(x-l.px,z-l.pz)>5||base_water(t,x,z).present||!l.enabled)return "Local inválido.";for(auto& [id,e]:l.entities)if(!e.removed&&std::hypot(e.x-x,e.z-z)<1)return "Local ocupado.";if(l.survival&&!l.items[ix(Item::hoe)])return "Fabrique uma enxada.";if(l.next_id>=2147483646||!pay(l,cost({{Item::seed,1}})))return "Sem sementes.";int id=l.next_id++;l.entities.emplace(id,WorldEntity{id,EntityKind::crop,x,z,1,0,false,0});use_tool(l,Item::hoe);return {};}
}
