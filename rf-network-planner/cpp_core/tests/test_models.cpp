#include "geo.hpp"
#include "propagation.hpp"
#include "antenna.hpp"
#include <cassert>
#include <cmath>
int main() {
    const double one_degree = rf::haversine_m(0,0,0,1);
    assert(std::abs(one_degree-111194.9)<300);
    assert(std::abs(rf::normalize_angle(-10)-350)<1e-9);
    assert(rf::normalize_angle(720)==0);
    assert(rf::normalize_angle(359.25)>=0 && rf::normalize_angle(359.25)<360);

    const double loss1=rf::free_space_loss_db(1000,1800);
    const double loss2=rf::free_space_loss_db(2000,1800);
    assert(std::abs((loss2-loss1)-20*std::log10(2.0))<1e-9);

    rf::Station station;
    station.azimuth_deg=90; station.beamwidth_deg=60;
    station.downtilt_deg=0; station.height_m=30;
    rf::Point receiver{40, -3,650};
    const double axis=rf::antenna_gain_db(station,receiver,90,1000);
    const double azimuth30=rf::antenna_gain_db(station,receiver,120,1000);
    const double azimuth90=rf::antenna_gain_db(station,receiver,180,1000);
    assert(axis>azimuth30 && azimuth30>azimuth90);

    rf::Station tx;
    tx.id="A"; tx.lat=40; tx.lon=-3; tx.height_m=30;
    tx.eirp_dbm=50; tx.azimuth_deg=0; tx.beamwidth_deg=120; tx.downtilt_deg=4;
    rf::Scenario scenario;
    scenario.frequency_mhz=1800; scenario.bandwidth_hz=10000000;
    scenario.noise_figure_db=7; scenario.propagation_model="fspl";
    scenario.grid.elevation_m=650;
    rf::Point near{40.001,-3,650};
    rf::Point far{40.01,-3,650};
    const double near_power=rf::received_power_dbm(tx,near,scenario);
    const double far_power=rf::received_power_dbm(tx,far,scenario);
    assert(std::isfinite(near_power));
    assert(near_power>far_power);
    const double signal=std::pow(10.0,near_power/10.0);
    const double interference=0.02;
    const double noise=std::pow(10.0,(-174+10*std::log10(scenario.bandwidth_hz)+scenario.noise_figure_db)/10.0);
    const double sinr=10*std::log10(signal/(interference+noise));
    assert(std::isfinite(sinr));
    return 0;
}
