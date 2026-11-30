#include "antenna.hpp"
#include "geo.hpp"
#include <cmath>
#include <algorithm>
namespace rf {
namespace { constexpr double pi = 3.14159265358979323846; }
double antenna_gain_db(const Station& s,const Point& receiver,double bearing,double distance) {
    const double delta=std::abs(normalize_angle(bearing-s.azimuth_deg));
    const double angle=std::min(delta,360.0-delta);
    const double horizontal=std::min(12.0*std::pow(angle/std::max(1.0,s.beamwidth_deg),2),30.0);
    const double height_difference=std::max(0.1,s.height_m);
    const double elevation=std::atan2(height_difference,std::max(1.0,distance))*180.0/pi;
    const double vertical=std::min(12.0*std::pow((elevation-s.downtilt_deg)/10.0,2),20.0);
    return -horizontal-vertical;
}
}
