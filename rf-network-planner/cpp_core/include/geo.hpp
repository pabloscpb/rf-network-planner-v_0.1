#pragma once
#include "types.hpp"
namespace rf {
double haversine_m(double lat1, double lon1, double lat2, double lon2);
double initial_bearing_deg(double lat1, double lon1, double lat2, double lon2);
double normalize_angle(double degrees);
}
