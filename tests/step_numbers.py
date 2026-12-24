# SPDX-License-Identifier: MPL-2.0
"""Check the actual Steps numbers and gaps in the simulator's default theme (#119)."""
from pathlib import Path
import sys

from PIL import Image


def check(path, length):
    image = Image.open(path).convert('L')
    bright = []
    for i in range(16):
        x, y = 4 + 29 * (i % 8), 46 + 50 * (i // 8)
        # The number occupies the first text row. Ignore the cell frame and lock dot.
        if image.crop((x + 4, y + 3, x + 20, y + 12)).getextrema()[1] > 200:
            bright.append(i + 1)
        if image.crop((x - 2, y + 3, x, y + 38)).getextrema()[1] > 200:
            raise AssertionError(f'{path}: unexpected measure divider before cell {i + 1}')
    expected = list(range(1, length + 1, 4))
    if bright != expected:
        raise AssertionError(f'{path}: highlighted cells {bright}, expected {expected}')
    print(f'{path}: {bright}')


screens = Path(sys.argv[1])
check(screens / 'pages/steps.png', 16)
check(screens / 'meter/meter_steps.png', 12)
check(screens / 'meter/meter_scaled.png', 16)
check(screens / 'meter/meter_second.png', 16)
