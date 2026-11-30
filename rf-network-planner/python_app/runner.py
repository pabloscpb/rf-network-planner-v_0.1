import argparse
import json
import subprocess
import time
from pathlib import Path


SCHEMA_FIELDS = (
    "frequency_mhz",
    "noise_figure_db",
    "bandwidth_hz",
    "propagation_model",
    "grid",
    "stations",
)


def validate_scenario(scenario: dict) -> None:
    missing = [field for field in SCHEMA_FIELDS if field not in scenario]
    if missing:
        raise ValueError("Faltan campos obligatorios: " + ", ".join(missing))
    stations = scenario["stations"]
    if not isinstance(stations, list) or not stations:
        raise ValueError("El escenario debe contener al menos una estación")
    for station in stations:
        required = ("id", "lat", "lon", "height_m", "eirp_dbm",
                    "azimuth_deg", "beamwidth_deg", "downtilt_deg")
        missing_station = [field for field in required if field not in station]
        if missing_station:
            raise ValueError(
                "Faltan campos en estación: " + ", ".join(missing_station)
            )
    grid = scenario["grid"]
    for field in ("min_lat", "max_lat", "min_lon", "max_lon",
                  "elevation_m", "rows", "cols"):
        if field not in grid:
            raise ValueError("Falta el campo de grid: " + field)
    if grid["rows"] < 2 or grid["cols"] < 2:
        raise ValueError("rows y cols deben ser al menos 2")


def main() -> dict:
    parser = argparse.ArgumentParser()
    parser.add_argument("--config", type=Path, required=True)
    parser.add_argument("--engine", type=Path, required=True)
    parser.add_argument("--output", type=Path, default=Path("data/outputs"))
    args = parser.parse_args()
    if not args.config.is_file():
        raise FileNotFoundError(args.config)
    if not args.engine.is_file():
        raise FileNotFoundError(args.engine)
    with args.config.open("r", encoding="utf-8") as file:
        scenario = json.load(file)
    validate_scenario(scenario)
    args.output.mkdir(parents=True, exist_ok=True)

    started = time.perf_counter()
    subprocess.run(
        [str(args.engine), str(args.config), str(args.output)],
        check=True,
    )
    elapsed = time.perf_counter() - started
    coverage = args.output / "coverage.csv"
    if not coverage.is_file() or coverage.stat().st_size == 0:
        raise RuntimeError("El motor no produjo coverage.csv válido")

    row_count = sum(1 for _ in coverage.open("r", encoding="utf-8")) - 1
    result = {
        "coverage": str(coverage.resolve()),
        "elapsed_seconds": round(elapsed, 6),
        "rows": row_count,
    }
    print(json.dumps(result, ensure_ascii=False))
    return result


if __name__ == "__main__":
    main()
