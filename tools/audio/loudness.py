"""Lautheit und Spitzen: bewertet wie das Ohr (K-Kurve), in kurzen Fenstern, damit auch ein Schlag von 0,2 s zählt."""
import numpy as np
from scipy.signal import bilinear, lfilter, resample_poly


def _weigh(x, rate):
    # Vorfilter und Hochpass aus ITU-R BS.1770, für jede Abtastrate berechnet
    f, gain, q = 1681.974450955533, 3.999843853973347, .7071752369554196
    k, v = np.tan(np.pi * f / rate), 10 ** (gain / 20)
    b = v ** .4996667741545416
    a0 = 1 + k / q + k * k
    x = lfilter([(v + b * k / q + k * k) / a0, 2 * (k * k - v) / a0, (v - b * k / q + k * k) / a0], [1, 2 * (k * k - 1) / a0, (1 - k / q + k * k) / a0], x, axis=0)
    f, q = 38.13547087602444, .5003270373238773
    k = np.tan(np.pi * f / rate)
    a0 = 1 + k / q + k * k
    return lfilter([1, -2, 1], [1, 2 * (k * k - 1) / a0, (1 - k / q + k * k) / a0], x, axis=0)


def loudest(x, rate, window=.1):
    """Lautestes Fenster in dB. Der Maßstab, nach dem Varianten angeglichen werden."""
    y = _weigh(x if x.ndim == 2 else x[:, None], rate)
    n = min(len(y), int(window * rate))
    power = np.convolve((y ** 2).sum(axis=1), np.ones(n) / n, 'valid')
    return -.691 + 10 * np.log10(max(power.max(), 1e-12))


def overall(x, rate):
    y = _weigh(x if x.ndim == 2 else x[:, None], rate)
    return -.691 + 10 * np.log10(max((y ** 2).sum(axis=1).mean(), 1e-12))


def true_peak(x):
    """Spitze zwischen den Abtastwerten (vierfach überabgetastet), in dBTP."""
    return 20 * np.log10(max(np.abs(resample_poly(x, 4, 1, axis=0)).max(), 1e-9))


def limit(x, rate, ceiling=-1.2):
    """Vorausschauender Begrenzer: senkt nur die Spitzen, ohne zu pumpen."""
    top = 10 ** (ceiling / 20)
    mono = np.abs(x) if x.ndim == 1 else np.abs(x).max(axis=1)
    if mono.max() <= top: return x
    n = int(.004 * rate) | 1
    from scipy.ndimage import minimum_filter1d, uniform_filter1d
    need = np.minimum(1, top / np.maximum(mono, 1e-9))
    gain = uniform_filter1d(minimum_filter1d(need, 2 * n + 1), n)
    return x * (gain if x.ndim == 1 else gain[:, None])
