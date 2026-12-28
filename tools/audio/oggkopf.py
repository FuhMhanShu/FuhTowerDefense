"""Kanäle, Abtastrate und Länge einer OGG-Datei, nur aus den Kopfdaten, ohne ffmpeg."""
import struct


def read(path):
    data = path.read_bytes()
    at = data.index(b'\x01vorbis')
    channels, rate = struct.unpack('<BI', data[at + 11:at + 16])
    last = data.rindex(b'OggS')
    frames = struct.unpack('<q', data[last + 6:last + 14])[0]
    return channels, rate, frames / rate, len(data)
