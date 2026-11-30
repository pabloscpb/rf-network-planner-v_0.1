#pragma once
#include <string>
#include <vector>

namespace rf {
struct Point { double lat{}, lon{}, elevation_m{}; };
struct Grid { double min_lat{}, max_lat{}, min_lon{}, max_lon{}, elevation_m{}; int rows{}, cols{}; };
struct Station {
    std::string id; double lat{}, lon{}, height_m{}, eirp_dbm{}, azimuth_deg{}, beamwidth_deg{120}, downtilt_deg{};
};
struct Scenario {
    double frequency_mhz{1800}, noise_figure_db{7}, bandwidth_hz{1e7};
    std::string propagation_model{"free_space"}; Grid grid; std::vector<Station> stations;
};
struct Result { Point point; double rsrp_dbm{}, sinr_db{}; int best_server{-1}; };
}
