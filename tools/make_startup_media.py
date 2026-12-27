#!/usr/bin/env python3
"""Convert the intro master offline; FFmpeg is never needed by the game."""
import argparse
from pathlib import Path
import subprocess
import tempfile

PART_BYTES = 8 * 1024 * 1024

def convert(source, dest):
    dest.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory() as work:
        video = Path(work) / 'trailer.mpg'
        audio = Path(work) / 'trailer.ogg'
        subprocess.run(['ffmpeg','-v','fatal','-y','-i',str(source),'-map','0:v:0','-an',
            '-vf','scale=1280:720:force_original_aspect_ratio=decrease,pad=1280:720:(ow-iw)/2:(oh-ih)/2,setsar=1',
            '-r','24','-pix_fmt','yuv420p','-c:v','mpeg1video','-b:v','2800k','-maxrate','3200k',
            '-bufsize','4800k','-g','24','-bf','2','-f','mpeg',str(video)],check=True)
        subprocess.run(['ffmpeg','-v','error','-y','-i',str(source),'-map','0:a:0','-vn',
            '-c:a','libvorbis','-q:a','5','-ar','48000','-ac','2',str(audio)],check=True)
        parts=[]
        with video.open('rb') as stream:
            while chunk := stream.read(PART_BYTES): parts.append(chunk)
        if not 1<=len(parts)<=16: raise ValueError('Unexpected part count')
        for old in dest.glob('trailer.mpg.[0-9][0-9][0-9]'): old.unlink()
        for i,chunk in enumerate(parts,1): (dest/f'trailer.mpg.{i:03d}').write_bytes(chunk)
        (dest/'trailer.ogg').write_bytes(audio.read_bytes())
        (dest/'trailer.parts').write_text(f'{len(parts)}\n',encoding='ascii')
        print(f'{len(parts)} video parts; {video.stat().st_size} bytes')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('source',type=Path)
    p.add_argument('--destination',type=Path,default=Path(__file__).resolve().parents[1]/'assets/startup')
    a=p.parse_args()
    convert(a.source,a.destination)
