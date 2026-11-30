#pragma once
#include "types.hpp"
namespace rf {
double antenna_gain_db(const Station& station, const Point& receiver,
                       double bearing_deg, double distance_m);
}
