"""Run after world.py. Encode scalar depth as G16, without filtering or gamma."""
from pathlib import Path
from concurrent.futures import ThreadPoolExecutor
import argparse, json, os, struct, subprocess, zlib
import numpy as np

TIMES = [('Day',4096,48,0),('Night',4096,38,7),('Dusk',3072,24,90)]
MOON_ARC = [('Moonrise',3072,24,-16),('Moonset',3072,20,48)]
THEMES = ('Forest','SakuraShrine','MistyIceLake','MoonBamboo','ScarletClock','SakuraShrine_Hanami')

def chunk(key,data):
    return struct.pack('>I',len(data))+key+data+struct.pack('>I',zlib.crc32(key+data))

def save(file,field):
    h,w=field.shape
    rows=b''.join(b'\0'+r.tobytes() for r in field.astype('>u2'))
    file.write_bytes(b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',struct.pack('>IIBBBBB',w,h,16,0,0,0,0))+
                     chunk(b'IDAT',zlib.compress(rows,4))+chunk(b'IEND',b''))

def bake(theme,light,side,elev,yaw):
    name='T_SunDepth_'+theme+'_'+light
    lunar=light in ('Night','Moonrise','Moonset')
    key=theme+'_Night' if lunar and not theme.endswith('_Hanami') else theme
    world=args.source/manifest[key]['file']
    if world.stat().st_size!=36*manifest[key]['triangles']:raise ValueError('Stale geometry '+key)
    buf=args.out/(name+'.u16')
    subprocess.run([str(args.exe.resolve()),str(world),str(buf),str(side),str(elev),str(yaw)],check=True)
    heights=np.fromfile(buf,'<u2').reshape(side,side)
    if np.count_nonzero(heights)<.035*side*side or heights.max()>=65535:
        raise ValueError('Invalid coverage or depth overflow: '+name)
    save(args.out/(name+'.png'),heights)

if __name__=='__main__':
    root=Path(os.environ.get('BAKA_SHADOW_WORK',Path(__file__).resolve().parents[3]/'Saved/StaticLight'))
    parser=argparse.ArgumentParser()
    parser.add_argument('--exe',type=Path,default=root/'bake.exe')
    parser.add_argument('--source',type=Path,default=root/'geo')
    parser.add_argument('--out',type=Path,default=root/'maps')
    parser.add_argument('--themes',nargs='+',choices=THEMES,default=THEMES)
    parser.add_argument('--moon-arc',action='store_true',
                        help='Only bake the two additional depths for each night map')
    args=parser.parse_args()
    manifest=json.loads((args.source/'manifest.json').read_text(encoding='utf-8'))['maps']
    args.out.mkdir(parents=True,exist_ok=True)
    if not args.moon_arc:
        save(args.out/'T_SunDepth_Empty.png',np.zeros((8,8),np.uint16))
    with ThreadPoolExecutor(max_workers=4) as pool:
        tasks=[]
        for theme in args.themes:
            times=[] if args.moon_arc else list(TIMES)
            if not theme.endswith('_Hanami'):
                times.extend(MOON_ARC)
            tasks.extend(pool.submit(bake,theme,*light) for light in times)
        for job in tasks:job.result()
