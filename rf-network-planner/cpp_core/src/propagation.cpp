#include "propagation.hpp"
#include "antenna.hpp"
#include "geo.hpp"
#include <algorithm>
#include <cmath>
namespace rf {
double free_space_loss_db(double d,double f) { return 32.44+20*std::log10(std::max(d,1.0)/1000.0)+20*std::log10(f); }
double cost231_hata_loss_db(double d,double f,double hb,double hm) {
    // COST-231 Hata: urban/dense-urban use, 1500-2000 MHz, 1-20 km, 30-200 m Tx height.
    const double a=(1.1*std::log10(f)-0.7)*hm-(1.56*std::log10(f)-0.8);
    return 46.3+33.9*std::log10(f)-13.82*std::log10(std::max(hb,1.0))-a+
           (44.9-6.55*std::log10(std::max(hb,1.0)))*std::log10(std::max(d,1.0)/1000.0)+3;
}
double diffraction_loss_db(double tx_height_m,double rx_height_m,double d,double delta,double f_mhz) {
    // Knife-edge approximation; it is not a complete terrain-profile diffraction model.
    (void)tx_height_m; (void)rx_height_m;
    const double wavelength=299792458.0/(std::max(1.0,f_mhz)*1e6);
    const double v=delta*std::sqrt(2.0/(wavelength*std::max(d,1.0)));
    return v<=-0.78?0:6.9+20*std::log10(std::sqrt((v-0.1)*(v-0.1)+1)+v-0.1);
}
double received_power_dbm(const Station& s,const Point& p,const Scenario& sc) {
    const double d=haversine_m(s.lat,s.lon,p.lat,p.lon), bearing=initial_bearing_deg(s.lat,s.lon,p.lat,p.lon);
    double loss;
    if(sc.propagation_model=="cost231_hata") {
        loss=cost231_hata_loss_db(d,sc.frequency_mhz,s.height_m,1.5);
    } else if(sc.propagation_model=="terrain_diffraction") {
        loss=cost231_hata_loss_db(d,sc.frequency_mhz,s.height_m,1.5);
        const double terrain_delta_m=p.elevation_m-sc.grid.elevation_m;
        loss+=diffraction_loss_db(s.height_m,p.elevation_m,d,terrain_delta_m,sc.frequency_mhz);
    } else {
        loss=free_space_loss_db(d,sc.frequency_mhz);
    }
    return s.eirp_dbm+antenna_gain_db(s,p,bearing,d)-loss;
}
}
