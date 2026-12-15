#pragma once
#include "msl/core.h"
#include <array>
namespace msl {
constexpr int world_min=-192, world_max=192, step=2, side=193;
using Heights=std::array<float,side*side>;
double height(double x,double z) noexcept;
double seeded_height(double x,double z,uint32_t seed) noexcept;
uint32_t sector_local(msl_sector key,const std::array<float,169>& edits,msl_vertex* out,bool procedural,uint32_t seed) noexcept;
uint32_t sector(msl_sector key,const Heights& edits,msl_vertex* out,bool procedural=false,uint32_t seed=0) noexcept;
}
