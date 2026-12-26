"""Generate optional Landscape layer weights next to a campaign height export."""
import argparse
from pathlib import Path
from math import isqrt, ceil
import numpy as np


def masks(path):
    side = isqrt(path.stat().st_size // 2)
    if side not in (1009, 2017) or 2 * side**2 != path.stat().st_size:
        raise ValueError(f"{path}: expected a square 1009 or 2017 R16")
    z = np.fromfile(path, dtype="<u2").reshape(side, side).astype('f')
    z -= 32768
    z /= 400
    dx, dy = 1500 / (side - 1), 1125 / (side - 1)
    gy, gx = np.gradient(z, dy, dx)
    slope = np.degrees(np.arctan(np.hypot(gx, gy)))
    # Coast distance on the two physical axes. No wrapping across map edges.
    sea = z < 0
    dist = np.where(sea, np.float32(0), np.float32(12))
    for _ in range(ceil(12 / min(dx, dy))):
        pad = np.pad(dist, 1, mode='edge')
        for x, y in ((1,0),(-1,0),(0,1),(0,-1),(1,1),(1,-1),(-1,1),(-1,-1)):
            neighbour = pad[1+y:side+1+y, 1+x:side+1+x]
            np.minimum(dist, neighbour + np.hypot(x*dx, y*dy), out=dist)
    for name, strength in (("Pente", (slope - 18) / 12), ("Cote", 1 - dist / 12)):
        t = np.clip(strength, 0, 1)
        weight = np.rint(255 * t*t*(3 - 2*t)).astype("u1")
        weight[sea] = 0
        target = path.with_name(path.stem + "_" + name + ".r8")
        weight.tofile(target)
        print(target, weight.size, np.count_nonzero(weight))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("files", nargs="+", type=Path)
    for file in parser.parse_args().files:
        masks(file)
