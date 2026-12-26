"""Contrôle hors moteur des exports R16 de Constantinople. Python sans dépendances."""
import argparse
import array
import math
import sys
from pathlib import Path


def check(path):
    side = math.isqrt(path.stat().st_size // 2)
    if side not in (1009, 2017) or path.stat().st_size != 2 * side**2:
        raise ValueError(f"{path}: dimensions R16 inattendues")
    samples = array.array("H")
    with path.open("rb") as src:
        samples.fromfile(src, side**2)
    if sys.byteorder != "little":
        samples.byteswap()

    # Frontiere exporte les centres à partir de la bordure (-0.5,-0.5).
    def elevation(x, y):
        col = round((52.5 + x) * (side - 1) / 500)
        row = round((21.5 + y) * (side - 1) / 375)
        return (samples[row * side + col] - 32768) / 400

    def width(y):
        start = 89 if y <= 10 else 85
        end = next(x for x in range(start, 200) if elevation(x, y) >= 0)
        return 3 * (end - start)

    widths = [width(y) for y in range(-21, 55)]
    crest = (max(samples) - 32768) / 400
    floor = (min(samples) - 32768) / 400
    tower = elevation(69, 7)
    print(path, "m", "Bosphore", min(widths), max(widths), "Galata", tower,
          "fond", floor, "sommet", crest)
    return (180 <= min(widths) <= max(widths) <= 240 and 12 <= tower <= 15
            and 55 <= crest <= 65 and floor == -14)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("files", nargs="+", type=Path)
    sys.exit(0 if all([check(p) for p in parser.parse_args().files]) else 1)
