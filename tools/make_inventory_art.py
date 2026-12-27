#!/usr/bin/env python3
"""Hintergrund der Ausrüstungstafel (assets/hud/wilma.png): ein warmer Lichtschein, vor dem die Engine Wilma mit ihrer Ausrüstung zeigt."""
from pathlib import Path

import numpy as np
from PIL import Image

W, H = 320, 390
y, x = np.mgrid[0:H, 0:W]
glow = np.exp(-(((x - W / 2) / (W * .36)) ** 2 + ((y - H * .42) / (H * .42)) ** 2))[..., None]
ground = np.exp(-(((x - W / 2) / (W * .26)) ** 2 + ((y - H + 17) / 10.) ** 2))[..., None]
back = np.array([58., 50., 66.]) * (1 - glow) + np.array([214., 176., 118.]) * glow
Image.fromarray((back * (1 - .6 * ground)).clip(0, 255).astype("uint8")).save(Path(__file__).resolve().parent.parent / "assets/hud/wilma.png")
