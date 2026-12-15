#pragma once
#include "msl/workshop.hpp"
namespace msl::app {
struct PulleyGuide {Vec3 center,axis;double radius=.4,friction=0;};
struct PulleyContact {Vec3 entry,exit;double wrap=0;int direction=1;bool tangent=false;};
struct CableRoute {std::vector<PulleyContact> contacts;double length=0;bool tangent=true;};
CableRoute routed_cable(Vec3 start,Vec3 end,const std::vector<PulleyGuide>& guides);
std::vector<Vec3> route_polyline(Vec3 start,Vec3 end,const std::vector<PulleyGuide>& guides,const CableRoute& route);
std::vector<double> span_tensions(double tension,const std::vector<PulleyGuide>& guides,const CableRoute& route,bool reeling);
}
