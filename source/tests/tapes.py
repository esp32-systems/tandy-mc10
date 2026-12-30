#!/usr/bin/env python3
# *******************************************************************************************
# *******************************************************************************************
#
#      Name :      tapes.py
#      Purpose :   Starts every tape there is, and says which didn't load or stopped with an error
#      Date :      30th December 2026
#      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
#
# *******************************************************************************************
# *******************************************************************************************
#
#       python3 tapes.py <file or directory> ... [--out <directory>] [--jobs <n>] [--after <frames>]
#
#       Directories and .zip files are looked through for .c10 and .cas files, and the same one isn't run twice. Each is
#       loaded and run, by itself, for as long as it needs to load and then --after frames (900). Its picture is left in
#       the directory, and results.txt has a line for each : how it ended, and the first line on its screen.
#
import argparse,hashlib,os,re,subprocess,sys,tempfile,zipfile
from concurrent.futures import ThreadPoolExecutor

ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)),"../.."))
EMULATOR = os.path.join(ROOT,"build/mc10")
QUIET = dict(os.environ,SDL_VIDEODRIVER = "dummy",SDL_AUDIODRIVER = "dummy")
BYTES_A_FRAME = 2.6                                                             # Of a tape, if it was all 0s

def Tapes(places):
    seen = set()
    for place in places:
        paths = [ os.path.join(base,n) for base,_,names in os.walk(place) for n in sorted(names) ] if os.path.isdir(place) else [ place ]
        for path in paths:
            found = []
            if path.lower().endswith(".zip") and zipfile.is_zipfile(path):
                with zipfile.ZipFile(path) as z: found = [ (n.split("/")[-1],z.read(n)) for n in z.namelist() if n.lower().endswith((".c10",".cas")) ]
            elif path.lower().endswith((".c10",".cas")):
                with open(path,"rb") as f: found = [ (os.path.basename(path),f.read()) ]
            for name,data in found:
                key = hashlib.sha256(data).digest()
                if data and key not in seen: seen.add(key);yield name,data

def Screen(ram): return [ "".join("#" if c & 0x80 else chr(((c & 0x3F) ^ 0x20) + 0x20) for c in ram[y * 32:y * 32 + 32]).rstrip() for y in range(16) ]

def Run(n,name,data,out,after):
    with tempfile.TemporaryDirectory() as d:
        with open(d + "/t.c10","wb") as f: f.write(data)
        name = "{0:04d} {1}".format(n,re.sub(r"[^\w .()+-]","_",name))
        frames = int(500 + len(data) / BYTES_A_FRAME + after)
        try:
            r = subprocess.run([ EMULATOR,"-storage",d,"-headless","-speed","0","-frames",str(frames),"-load",d + "/t.c10","-dump",d + "/ram",
                                 "-screenshot",d + "/p.ppm" ],env = QUIET,capture_output = True,text = True,timeout = 120)
        except subprocess.TimeoutExpired: return name,"HUNG",""
        if r.returncode != 0 or not os.path.exists(d + "/ram"): return name,"CRASHED {0}".format(r.returncode),r.stderr[-80:]
        with open(d + "/ram","rb") as f: lines = Screen(f.read()[0x4000:0x4200])
        subprocess.run([ "convert",d + "/p.ppm","-crop","960x720+160+0","+repage","-resize","320x240",os.path.join(out,name + ".png") ],check = False)
    text = "\n".join(lines)
    error = re.search(r"\?\s?(\w\w) ERROR",text)
    how = "error " + error.group(1) if error else "not started" if "MICROCOLOR" in text and "RUN" not in text else \
          "ended" if any(l == "OK" for l in lines[-3:] + lines[:0]) or re.search(r"\nOK\n#?\s*$",text + "\n") else "runs"
    return name,how,next((l.strip() for l in lines if l.strip(" #")),"")

def Main():
    p = argparse.ArgumentParser()
    p.add_argument("places",nargs = "+");p.add_argument("--out",default = "tapes");p.add_argument("--jobs",type = int,default = max(1,(os.cpu_count() or 2) // 2))
    p.add_argument("--after",type = int,default = 900)
    args = p.parse_args()
    os.makedirs(args.out,exist_ok = True)
    counts = {}
    with ThreadPoolExecutor(args.jobs) as pool,open(os.path.join(args.out,"results.txt"),"w") as f:
        for name,how,line in pool.map(lambda t: Run(t[0],*t[1],args.out,args.after),enumerate(Tapes(args.places))):
            counts[how] = counts.get(how,0) + 1
            f.write("{0:<60} {1:<14} {2}\n".format(name[:60],how,line));f.flush()
    print(", ".join("{0} : {1}".format(k,v) for k,v in sorted(counts.items(),key = lambda x: -x[1])))

if __name__ == "__main__": Main()
