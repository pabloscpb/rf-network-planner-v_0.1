# RF Network Planner (`rf-network-planner`)

A hybrid **C++17 + Python** terrestrial radio-frequency (RF) coverage and interference planning tool. It evaluates multi-station wireless scenarios over a geographic grid and exports coverage metrics (`RSRP`, `Best Server`, and `SINR`) along with visual maps.

## Architecture

The project splits heavy numerical evaluation and geospatial/visualization tasks into two decoupled layers:

* **Calculation Core (`cpp_core/` in C++17):**
  * Parses JSON scenario definitions (`planner.cpp`) and validates grid and station parameters.
  * Computes geodesic distances, bearings, and angle normalization (`geo.cpp`).
  * Models directional antenna gain using horizontal beamwidth, vertical elevation/downtilt, and azimuth (`antenna.cpp`).
  * Evaluates path loss (`fspl`, `cost231_hata`, and a simplified `terrain_diffraction` knife-edge approximation) and per-cell `RSRP`, `best_server`, and `SINR` (`propagation.cpp`, `planner.cpp`).
* **Orchestration, DEM Sampling & Plotting (`python_app/` in Python 3.10+):**
  * Validates scenario schemas, runs the compiled C++ engine, measures execution time, and verifies output generation (`runner.py`).
  * Loads GeoTIFF/DEM elevation datasets and samples terrain heights with CRS reprojection support (`io_dem.py`).
  * Renders heatmaps and categorical maps for `RSRP`, `SINR`, and `Best Server` (`plot_maps.py`).

## Project Structure

```text
rf-network-planner/
├── configs/
│   └── scenario_base.json
├── cpp_core/
│   ├── include/
│   │   ├── antenna.hpp
│   │   ├── geo.hpp
│   │   ├── planner.hpp
│   │   ├── propagation.hpp
│   │   └── types.hpp
│   ├── src/
│   │   ├── antenna.cpp
│   │   ├── geo.cpp
│   │   ├── main.cpp
│   │   ├── planner.cpp
│   │   └── propagation.cpp
│   └── tests/
│       └── test_models.cpp
├── data/
│   └── outputs/
└── python_app/
    ├── io_dem.py
    ├── plot_maps.py
    ├── requirements.txt
    └── runner.py
