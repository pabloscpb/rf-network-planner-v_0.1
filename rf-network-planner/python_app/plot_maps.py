import argparse
import csv
import json
from pathlib import Path

import numpy as np


def save_field(rows, field, title, output, stations):
    import matplotlib.pyplot as plt

    lats = np.array([float(row["latitude"]) for row in rows])
    lons = np.array([float(row["longitude"]) for row in rows])
    values = np.array([float(row[field]) for row in rows])
    unique_lats = np.unique(lats)
    unique_lons = np.unique(lons)
    grid = np.full((len(unique_lats), len(unique_lons)), np.nan)
    for lat, lon, value in zip(lats, lons, values):
        r = int(np.where(unique_lats == lat)[0][0])
        c = int(np.where(unique_lons == lon)[0][0])
        grid[r, c] = value

    lat_step = abs(unique_lats[1] - unique_lats[0]) if len(unique_lats) > 1 else 0.01
    lon_step = abs(unique_lons[1] - unique_lons[0]) if len(unique_lons) > 1 else 0.01
    lat_edges = np.r_[unique_lats - lat_step / 2, unique_lats[-1] + lat_step / 2]
    lon_edges = np.r_[unique_lons - lon_step / 2, unique_lons[-1] + lon_step / 2]

    fig, ax = plt.subplots(figsize=(9, 7))
    mesh = ax.pcolormesh(lon_edges, lat_edges, grid, shading="flat", cmap="turbo")
    for station in stations:
        ax.scatter(station["lon"], station["lat"], marker="^", s=90,
                   c="black", edgecolors="white", linewidths=0.8, zorder=5)
    ax.set(xlabel="Longitude", ylabel="Latitude", title=title)
    ax.set_xlim(lon_edges[0], lon_edges[-1])
    ax.set_ylim(lat_edges[0], lat_edges[-1])
    fig.colorbar(mesh, ax=ax, label=field)
    fig.tight_layout()
    output.parent.mkdir(parents=True, exist_ok=True)
    fig.savefig(output, dpi=180)
    plt.close(fig)


def save_best_server(rows, output, stations):
    import matplotlib.pyplot as plt

    lats = np.unique([float(row["latitude"]) for row in rows])
    lons = np.unique([float(row["longitude"]) for row in rows])
    server_ids = sorted({row["best_server"] for row in rows})
    server_index = {server: index for index, server in enumerate(server_ids)}
    grid = np.zeros((len(lats), len(lons)))
    for row in rows:
        r = int(np.where(lats == float(row["latitude"]))[0][0])
        c = int(np.where(lons == float(row["longitude"]))[0][0])
        grid[r, c] = server_index[row["best_server"]]
    lat_step = abs(lats[1] - lats[0]) if len(lats) > 1 else 0.01
    lon_step = abs(lons[1] - lons[0]) if len(lons) > 1 else 0.01
    lat_edges = np.r_[lats - lat_step / 2, lats[-1] + lat_step / 2]
    lon_edges = np.r_[lons - lon_step / 2, lons[-1] + lon_step / 2]

    fig, ax = plt.subplots(figsize=(9, 7))
    mesh = ax.pcolormesh(lon_edges, lat_edges, grid, shading="flat",
                         cmap="tab10", vmin=-0.5,
                         vmax=max(0.5, len(server_ids) - 0.5))
    for station in stations:
        ax.scatter(station["lon"], station["lat"], marker="^", s=90,
                   c="black", edgecolors="white", linewidths=0.8, zorder=5)
    cbar = fig.colorbar(mesh, ax=ax, ticks=range(len(server_ids)))
    cbar.ax.set_yticklabels(server_ids)
    ax.set(xlabel="Longitude", ylabel="Latitude", title="Best server")
    fig.tight_layout()
    output.parent.mkdir(parents=True, exist_ok=True)
    fig.savefig(output, dpi=180)
    plt.close(fig)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--input", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--config", type=Path)
    args = parser.parse_args()
    if not args.input.is_file():
        raise FileNotFoundError(args.input)
    with args.input.open("r", newline="", encoding="utf-8") as file:
        rows = list(csv.DictReader(file))
    if not rows:
        raise ValueError("Coverage CSV is empty")
    stations = []
    if args.config:
        with args.config.open("r", encoding="utf-8") as file:
            stations = json.load(file).get("stations", [])

    stem = args.output.with_suffix("")
    save_field(rows, "rsrp_dbm", "RSRP (dBm)", args.output, stations)
    save_field(rows, "sinr_db", "SINR (dB)", stem.with_name(stem.name + "_sinr.png"), stations)
    save_best_server(rows, stem.with_name(stem.name + "_best_server.png"), stations)
    print(json.dumps({
        "rsrp": str(args.output.resolve()),
        "sinr": str(stem.with_name(stem.name + "_sinr.png").resolve()),
        "best_server": str(stem.with_name(stem.name + "_best_server.png").resolve()),
    }, ensure_ascii=False))


if __name__ == "__main__":
    main()
