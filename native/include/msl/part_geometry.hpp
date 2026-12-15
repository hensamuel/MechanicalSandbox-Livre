#pragma once
#include "msl/workshop.hpp"
namespace msl::app {
enum class Motion {fixed,spin,stroke,belt,jaw_left,jaw_right};
enum class Shape {box,cylinder,convex};
struct Collider{Shape shape;Vec3 size,position,rotation;std::vector<Vec3> points;};
struct MeshGroup{Motion motion;std::vector<msl_vertex> vertices;};
struct PartGeometry{std::vector<MeshGroup> groups;std::vector<Collider> colliders;Vec3 minimum,maximum;};
PartGeometry part_geometry(const Part&);
std::string geometry_key(const Part&);
std::string_view part_category(std::string_view);
}
