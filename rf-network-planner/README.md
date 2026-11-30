# RF Network Planner

Planificador híbrido de cobertura terrestre RF:

- C++17 calcula geometría esférica, ganancia direcional, pérdidas y SINR.
- Python valida el escenario, opcionalmente muestrea un GeoTIFF, ejecuta el motor y genera mapas.
- Los resultados se intercambian mediante JSON y CSV.

## Supuestos y límites

- Haversine usa una Tierra esférica con radio de 6371 km.
- `fspl` implementa espacio libre.
- `cost231_hata` usa COST-231 Hata para entorno urbano, 1500-2000 MHz, distancias aproximadas de 1-20 km y alturas de Tx de 30-200 m.
- `terrain_diffraction` combina COST-231 Hata con una aproximación de filo de cuchillo. No procesa un perfil completo del terreno ni reemplaza un motor ITU/Longley-Rice.
- Sin DEM, todas las cotas usan `grid.elevation_m`.
- La potencia y el SINR son aproximaciones de planificación, no certificación normativa.

## Compilación con CMake y MSYS2

Abra `MSYS2 UCRT64` y ejecute:

```bash
pacman -S --needed mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-cmake
cd "/c/Users/pablo/OneDrive/Escritorio/Testeo/Pruebac++/rf-network-planner"
cmake -S . -B build -G "Ninja" -DCMAKE_CXX_COMPILER=g++ -DRF_ENABLE_OPENMP=ON
cmake --build build --config Release
ctest --test-dir build --output-on-failure -C Release
```

Si no usa CMake:

```bash
g++ -std=c++17 -Wall -Wextra -I cpp_core/include \
  cpp_core/src/geo.cpp cpp_core/src/antenna.cpp cpp_core/src/propagation.cpp \
  cpp_core/src/planner.cpp cpp_core/src/main.cpp -o build/rf_planner.exe

g++ -std=c++17 -Wall -Wextra -I cpp_core/include \
  cpp_core/src/geo.cpp cpp_core/src/antenna.cpp cpp_core/src/propagation.cpp \
  cpp_core/src/planner.cpp cpp_core/tests/test_models.cpp -o build/test_models.exe
./build/test_models.exe
```

## Entorno Python

```powershell
py -3.13 -m venv .venv
.\.venv\Scripts\python -m pip install -r python_app\requirements.txt
```

Ejecutar el motor y generar todos los mapas:

```powershell
.\.venv\Scripts\python python_app\runner.py `
  --config configs\scenario_base.json `
  --engine build\rf_planner.exe `
  --output data\outputs

.\.venv\Scripts\python python_app\plot_maps.py `
  --input data\outputs\coverage.csv `
  --output data\outputs\rsrp_map.png `
  --config configs\scenario_base.json
```

La salida incluye `data/outputs/coverage.csv`, `rsrp_map.png`, `rsrp_map_sinr.png` y `rsrp_map_best_server.png`.

## Mapas generados

Ejemplo de visualización RSRP:

![RSRP](data/outputs/rsrp_map.png)

Ejemplo de relación señal/interferencia:

![SINR](data/outputs/rsrp_map_sinr.png)

Ejemplo de celdas servidoras:

![Best Server](data/outputs/rsrp_map_best_server.png)

## Estructura

- `cpp_core/include/` contiene estructuras y interfaces públicas.
- `cpp_core/src/` contiene el motor de cálculo y el parser JSON.
- `cpp_core/tests/test_models.cpp` contiene pruebas de modelos.
- `python_app/runner.py` valida y ejecuta el motor.
- `python_app/io_dem.py` carga y muestrea GeoTIFF.
- `python_app/plot_maps.py` produce RSRP, SINR y Best Server.
