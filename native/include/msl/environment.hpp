#pragma once
#include "msl/core.h"
#include <array>
#include <map>
#include <set>
#include <vector>
#include <string>
#include <string_view>

namespace msl::app {
using SectorKey=std::array<int,2>;
using VoxelKey=std::array<int,3>;
struct WaterState {
    bool enabled=false,underground=false,rain=false;
    double rainfall_mm_min=15;
    bool catchment_rain=false;uint32_t rain_cursor=0;double rain_input=0,source_input=0,source_output=0;
    std::map<SectorKey,double> surface,cave;
    std::map<VoxelKey,double> mine;
    std::map<SectorKey,std::array<float,2>> flow;
    std::vector<VoxelKey> mine_order;
};
struct TerrainState {
    int mode=0;
    bool wide=false;
    int seed=12345;
    int generator=0; // 0 = vale legado, 1 = relevo por semente
    int radius=0; // 0 mantém a extensão legada; 192,384,768 para mundos novos
    std::map<std::string,double> scenery_damage;
    std::map<std::array<int,2>,double> edits;
    std::set<std::array<int,3>> removed;
    bool regional_caves=false;
    int climate_profile=0; // 0 mantém biomas legados, 1 usa campos climáticos
    std::set<VoxelKey> regional_removed;
    WaterState water;
};
inline int world_radius(const TerrainState& s){return s.radius?s.radius:(s.wide?192:96);}
inline size_t terrain_edit_budget(const TerrainState& s){size_t side=size_t(world_radius(s))+1;return side*side;}
struct TerrainMesh { SectorKey key{};std::vector<msl_vertex> vertices; };
struct ScenerySpec {std::string id;double x=0,y=0,z=0,scale=1,damage=0;bool tree=false;};
std::vector<ScenerySpec> sector_scenery(const TerrainState&,SectorKey);
std::vector<VoxelKey> affected_mine_chunks(VoxelKey);
struct StreamAnchor {double x=0,z=0,vx=0,vz=0,radius=0;};
struct StreamPlan {std::set<SectorKey> physical,visual,retain;std::vector<SectorKey> priority;};
StreamPlan plan_stream(int extent,double x,double z,int quality,const std::vector<StreamAnchor>& machines);
StreamPlan plan_stream(bool wide,double x,double z,int quality,const std::vector<StreamAnchor>& machines);
std::vector<msl_vertex> terrain_lod(const std::vector<msl_vertex>& full,SectorKey key,int stride);
struct WaterSample {bool present=false;double height=0,vx=0,vz=0;};
struct HydroForce {double submersion=0,lift=0,drag_x=0,drag_y=0,drag_z=0;};
HydroForce hydro_force(WaterSample sample,double y,double height,double volume,double mass,double gravity,double density,double vx,double vy,double vz);
constexpr int terrain_extent=96;
constexpr int sector_size=24;
constexpr int voxel_chunk=4;
std::string validate_terrain(const TerrainState&);
double surface_height(const TerrainState&,double x,double z);
int seed_from_text(std::string_view);
int random_world_seed() noexcept;
std::vector<SectorKey> all_sectors(bool wide=false);
std::vector<SectorKey> region_sectors(double x,double z,int radius,bool wide);
std::vector<SectorKey> region_sectors(double x,double z,int radius,int extent);
std::vector<TerrainMesh> generate_terrain(msl_context*,const TerrainState&,const std::vector<SectorKey>&);
std::vector<SectorKey> sculpt(TerrainState&,double x,double z,double radius,double amount);
bool initial_solid(VoxelKey);
bool occupied(const TerrainState&,VoxelKey);
bool carve(TerrainState&,VoxelKey);
std::vector<VoxelKey> generate_mine_galleries(TerrainState&);
struct RegionalCave {bool present=false;SectorKey sector{};double floor=0;};
RegionalCave regional_cave(const TerrainState&,SectorKey);
SectorKey regional_sector(VoxelKey);
bool regional_entrance(const TerrainState&,double x,double z);
bool regional_inside(const TerrainState&,double x,double y,double z);
bool regional_mineable(const TerrainState&,VoxelKey);
bool regional_rock_at(const TerrainState&,double x,double y,double z,VoxelKey&);
bool carve_regional(TerrainState&,VoxelKey);
void append_regional_cave(const TerrainState&,SectorKey,std::vector<msl_vertex>&);
enum class MineResource {stone,iron,copper,coal};
MineResource mine_resource(const TerrainState&,VoxelKey);
MineResource regional_resource(const TerrainState&,VoxelKey);
std::vector<VoxelKey> collapse(TerrainState&,size_t limit=3);
std::vector<VoxelKey> mine_chunks();
std::vector<msl_vertex> mine_mesh(const TerrainState&,VoxelKey chunk);
WaterSample base_water(const TerrainState&,double x,double z);
std::vector<msl_vertex> base_water_mesh(bool wide=false);
std::vector<msl_vertex> base_water_mesh(int extent);
std::string validate_water(const TerrainState&);
double add_water(TerrainState&,double x,double y,double z,double volume);
double water_volume(const TerrainState&);
double transfer_water(TerrainState&,double ax,double ay,double az,double bx,double by,double bz,double volume);
bool step_water(TerrainState&,msl_context*,double dt);
WaterSample sample_water(const TerrainState&,double x,double y,double z);
std::vector<msl_vertex> dynamic_water_mesh(const TerrainState&);
}
