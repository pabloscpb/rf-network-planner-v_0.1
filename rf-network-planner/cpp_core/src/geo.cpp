#include "geo.hpp"
#include <cmath>
namespace rf {
namespace { constexpr double pi = 3.14159265358979323846; constexpr double earth = 6371000.0; }
double haversine_m(double a, double b, double c, double d) {
    const double p1=a*pi/180, p2=c*pi/180, dp=(c-a)*pi/180, dl=(d-b)*pi/180;
    const double h=std::sin(dp/2)*std::sin(dp/2)+std::cos(p1)*std::cos(p2)*std::sin(dl/2)*std::sin(dl/2);
    return 2*earth*std::atan2(std::sqrt(h), std::sqrt(1-h));
}
double initial_bearing_deg(double a,double b,double c,double d) {
    const double p1=a*pi/180,p2=c*pi/180,dl=(d-b)*pi/180;
    return normalize_angle(std::atan2(std::sin(dl)*std::cos(p2),std::cos(p1)*std::sin(p2)-std::sin(p1)*std::cos(p2)*std::cos(dl))*180/pi);
}
double normalize_angle(double d) {
    d=std::fmod(d,360.0);
    if(d<0)d+=360.0;
    return d;
}
}
