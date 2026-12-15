#pragma once
#include "msl/core.h"
#include <array>
#include <map>
#include <set>
#include <vector>
#include <string>

namespace msl::app {
struct TerrainState {
    int mode=0;
    std::map<std::array<int,2>,double> edits;
    std::set<std::array<int,3>> removed;
};
using SectorKey=std::array<int,2>;
using VoxelKey=std::array<int,3>;
struct TerrainMesh { SectorKey key{};std::vector<msl_vertex> vertices; };
struct WaterSample {bool present=false;double height=0,vx=0,vz=0;};
constexpr int terrain_extent=96;
constexpr int sector_size=24;
constexpr int voxel_chunk=4;
std::string validate_terrain(const TerrainState&);
double surface_height(const TerrainState&,double x,double z);
std::vector<SectorKey> all_sectors();
std::vector<SectorKey> sculpt(TerrainState&,double x,double z,double radius,double amount);
bool initial_solid(VoxelKey);
bool occupied(const TerrainState&,VoxelKey);
bool carve(TerrainState&,VoxelKey);
std::vector<VoxelKey> mine_chunks();
std::vector<msl_vertex> mine_mesh(const TerrainState&,VoxelKey chunk);
WaterSample base_water(const TerrainState&,double x,double z);
std::vector<msl_vertex> base_water_mesh();
}
