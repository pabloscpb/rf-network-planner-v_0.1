from pathlib import Path
from typing import Sequence

import numpy as np


def load_dem(path: str | None):
    if not path:
        return None
    try:
        import rasterio
    except ImportError as exc:
        raise RuntimeError("Instala rasterio para leer GeoTIFF/DEM") from exc
    dem_path = Path(path)
    if not dem_path.is_file():
        raise FileNotFoundError(dem_path)
    with rasterio.open(dem_path) as src:
        nodata = src.nodata
        elevation = src.read(1, masked=True).filled(np.nan).astype(np.float64)
        if nodata is not None:
            elevation[elevation == nodata] = np.nan
        return elevation, src.transform, src.crs


def sample_elevation(
    coordinates: Sequence[tuple[float, float]],
    dem_result,
    fallback_m: float,
) -> np.ndarray:
    if dem_result is None:
        return np.full(len(coordinates), fallback_m, dtype=np.float64)

    try:
        import rasterio
        from rasterio.transform import rowcol
        from rasterio.warp import transform
    except ImportError as exc:
        raise RuntimeError("Se requieren rasterio y pyproj para muestrear el DEM") from exc

    elevation, dem_transform, dem_crs = dem_result
    lats = np.asarray([lat for lat, _ in coordinates], dtype=np.float64)
    lons = np.asarray([lon for _, lon in coordinates], dtype=np.float64)
    if dem_crs is not None and dem_crs != rasterio.crs.CRS.from_epsg(4326):
        xs, ys = transform("EPSG:4326", dem_crs, lons, lats)
    else:
        xs, ys = lons, lats

    sampled = np.full(len(coordinates), np.nan, dtype=np.float64)
    rows, cols = rowcol(dem_transform, xs, ys)
    for index, (row, col) in enumerate(zip(rows, cols)):
        if 0 <= row < elevation.shape[0] and 0 <= col < elevation.shape[1]:
            value = float(elevation[row, col])
            if np.isfinite(value):
                sampled[index] = value
    finite_fallback = sampled.copy()
    finite_fallback[~np.isfinite(finite_fallback)] = fallback_m
    return finite_fallback
