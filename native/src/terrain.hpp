#pragma once
#include "msl/core.h"
#include <array>
namespace msl {
constexpr int world_min=-192, world_max=192, step=2, side=193;
using Heights=std::array<float,side*side>;
double height(double x,double z) noexcept;
uint32_t sector(msl_sector key,const Heights& edits,msl_vertex* out) noexcept;
}
