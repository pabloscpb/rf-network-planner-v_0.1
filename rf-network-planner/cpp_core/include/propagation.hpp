#pragma once
#include "types.hpp"
namespace rf {
double free_space_loss_db(double distance_m, double frequency_mhz);
double cost231_hata_loss_db(double distance_m, double frequency_mhz, double hb_m, double hm_m = 1.5);
double diffraction_loss_db(double tx_height_m, double rx_height_m, double distance_m,
                           double terrain_delta_m, double frequency_mhz);
double received_power_dbm(const Station&, const Point&, const Scenario&);
}
