#!/usr/bin/env python3
# *******************************************************************************************
# *******************************************************************************************
#
#      Name :      compare.py
#      Purpose :   Compares the 6803, its timer, the 6847, BASIC and the sound with MAME's
#      Date :      30th December 2026
#      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
#
# *******************************************************************************************
# *******************************************************************************************
#
#       python3 compare.py [cpu] [screens] [basic] [sound]          all of them, if none is said
#
#       cpu         testrom.py's ROM : every instruction's results and cycles, and the timer's
#       screens     Every value of the latch, with random bytes in memory : 32 pictures, by their colours
#       basic       Lines typed at BASIC, and its screen. It needs the ROM, in build/roms/tandy-mc10
#       sound       SOUND, at five pitches : how long, and its frequency. It needs the ROM too
#
#       python3 compare.py tapes <file> ...              Loads and runs each in both, and compares what is on the screen
#
#       MAME must be installed. It is told to use these ROMs, and says that they aren't Tandy's. Pictures need PIL.
#
import array,os,shutil,subprocess,sys,tempfile,wave
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
import testrom
from concurrent.futures import ThreadPoolExecutor

ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)),"../../.."))
EMULATOR = os.path.join(ROOT,"build/mc10")
ROM = os.path.join(ROOT,"build/roms/tandy-mc10/mc10.rom")
QUIET = dict(os.environ,SDL_VIDEODRIVER = "dummy",SDL_AUDIODRIVER = "dummy")
TAP = 0x06
DUMP = """local n=0
emu.register_frame_done(function() n=n+1
  if n==%d then
    local s=manager.machine.devices[":maincpu"].spaces["program"]
    local f=io.open("theirs.bin","wb")
    for a=0,0x4FFF do f:write(string.char(s:read_u8(0x4000+a))) end
    f:close()
    manager.machine.video:snapshot()
    manager.machine:exit()
  end
end)
"""

def Run(d,rom,frames,theirs = [],ours = [],lua = ""):
    """Run a ROM in both. Returns RAM from each, and leaves theirs.png and ours.ppm in d."""
    os.makedirs(d + "/roms/mc10",exist_ok = True);os.makedirs(d + "/systems/roms/tandy-mc10",exist_ok = True)
    for name in ("/roms/mc10/mc10.rom","/systems/roms/tandy-mc10/mc10.rom"):
        with open(d + name,"wb") as f: f.write(rom)
    with open(d + "/dump.lua","w") as f: f.write(lua + DUMP % frames)
    for name in ("theirs.bin","theirs.png","ours.bin","ours.ppm"):
        if os.path.exists(d + "/" + name): os.remove(d + "/" + name)
    m = subprocess.run([ "mame","mc10","-rompath",d + "/roms","-ramsize","20K","-ext","","-video","none","-sound","none","-nothrottle","-skip_gameinfo",
                         "-seconds_to_run",str(frames // 60 + 10),"-autoboot_delay","0","-autoboot_script",d + "/dump.lua","-snapshot_directory",d,
                         "-snapname","theirs","-snapview","native","-cfg_directory",d,"-nvram_directory",d ] + theirs,
                       env = QUIET,cwd = d,capture_output = True,text = True,timeout = 300)
    o = subprocess.run([ EMULATOR,"-storage",d,"-headless","-speed","0","-frames",str(frames),"-dump",d + "/ours.bin","-screenshot",d + "/ours.ppm" ] + ours,
                       env = QUIET,cwd = d,capture_output = True,text = True,timeout = 300)
    if not os.path.exists(d + "/theirs.bin"): sys.exit("MAME : " + m.stdout + m.stderr)
    if not os.path.exists(d + "/ours.bin"): sys.exit("ours : " + o.stdout + o.stderr)
    with open(d + "/theirs.bin","rb") as f,open(d + "/ours.bin","rb") as g: return f.read(),g.read()[0x4000:0x9000]

def CPU(d):
    theirs,ours = Run(d,testrom.Make(),9000)
    wrong = 0
    for name,ram in (("MAME",theirs),("ours",ours)):
        if ram[testrom.DONE - 0x4000] != 0xA5: print(name,"didn't finish");wrong += 1
    for i,(code,_) in enumerate(testrom.TESTS):
        at = testrom.SUMS - 0x4000 + i * 2
        if theirs[at:at + 2] == ours[at:at + 2]: continue
        if code[0] == TAP: print("06 (tap) differs, as it should : CC's top two bits are always 1, and MAME's are A's");continue
        print("{0:02X} differs".format(code[0]));wrong += 1
    print("{0} instructions, {1} differ and shouldn't".format(len(testrom.TESTS),wrong))
    at = testrom.TIMES - 0x4000
    for name,ram in (("MAME",theirs),("ours",ours)): print("timer,",name,":"," ".join(ram[at + i:at + i + 2].hex() for i in range(0,26,2)))
    return wrong

def Picture(d):
    from PIL import Image
    a = Image.open(d + "/theirs.png").convert("RGB");b = Image.open(d + "/ours.ppm").convert("RGB").crop((160,0,1120,720)).resize((320,240),Image.NEAREST)
    left,top = (a.width - 256) // 2,(a.height - 192) // 2
    return a,b,left,top

def Screen(d,latch):
    """Returns how many dots differ, and which colours were which."""
    d += "/{0:02X}".format(latch);os.makedirs(d)
    Run(d,testrom.Make(0x1800,latch),200,ours = [ "-colours","0" ],lua = 'manager.machine.ioport.ports[":mc6847:artifacting"]:field(3).user_value=0\n')
    from PIL import ImageChops
    a,b,left,top = Picture(d)
    b = b.crop((32,24,288,216))
    if (latch & 0x24) == 4:                                                     # An external character : MAME doesn't invert it, and
        with open(d + "/ours.bin","rb") as f: ram = f.read()[0x4000:0x4200]     # the 6847's data sheet does. The rest are compared.
        for i,c in enumerate(ram):
            if c < 0x40: b.paste((0,0,0),(i % 32 * 8,i // 32 * 12,i % 32 * 8 + 8,i // 32 * 12 + 12))
    best = None
    for x in range(max(0,left - 12),min(a.width - 256,left + 12) + 1):          # MAME's borders aren't the same on both sides
        for y in range(max(0,top - 4),min(a.height - 192,top + 4) + 1):
            c = a.crop((x,y,x + 256,y + 192))
            if (latch & 0x24) == 4:
                for i,ch in enumerate(ram):
                    if ch < 0x40: c.paste((0,0,0),(i % 32 * 8,i // 32 * 12,i % 32 * 8 + 8,i // 32 * 12 + 12))
            r,g,l = ImageChops.difference(c,b).split()
            n = 256 * 192 - ImageChops.lighter(ImageChops.lighter(r,g),l).histogram()[0]
            if best is None or n < best[0]: best = (n,c)
    pairs = {}
    if best[0]:
        for p,q in zip(zip(*[ iter(best[1].tobytes()) ] * 3),zip(*[ iter(b.tobytes()) ] * 3)):
            if p != q: pairs[bytes(p).hex() + "/" + bytes(q).hex()] = pairs.get(bytes(p).hex() + "/" + bytes(q).hex(),0) + 1
        best[1].save(d + "/theirs_cut.png");b.save(d + "/ours_cut.png")
    return latch,best[0],pairs

def Screens(d):
    with ThreadPoolExecutor(max(1,(os.cpu_count() or 2) // 2)) as pool: results = list(pool.map(lambda latch: Screen(d,latch),range(0,128,4)))
    for latch,n,pairs in results:
        if n: print("latch {0:02X} : {1} dots differ. MAME's/ours : {2}".format(latch,n,pairs))
    wrong = sum(n != 0 for _,n,_ in results)
    print("32 pictures, {0} differ".format(wrong))
    return wrong

LINES = [ 'FORI=1TO5:PRINTI*I,SQR(I);:NEXT','PRINTSIN(1);COS(2);TAN(3);LOG(4)','PRINTEXP(1);RND(-1);RND(100)','A$="HELLO":PRINTLEFT$(A$,2);LEN(A$);MEM',
          'PRINTPEEK(57344);1/3;1E20;-5/7','PRINT@400,"X";CHR$(143);CHR$(255)','SET(20,20,4):PRINTPOINT(20,20)' ]
def Basic(d):
    with open(ROM,"rb") as f: rom = f.read()
    text = "\\n".join(LINES) + "\\n"
    each = ",".join("'" + line + "\\n'" for line in LINES)                       # MAME's are given time : BASIC misses keys while it is busy.
    theirs,ours = Run(d,rom,300 + 420 * len(LINES),ours = [ "-type",text ],
                      lua = "local lines,k={" + each + "},0\nemu.register_frame_done(function() k=k+1\n" +
                            "if k>=300 and (k-300)%420==0 and lines[(k-300)//420+1] then emu.keypost(lines[(k-300)//420+1]) end end)\n")
    same = theirs[:512] == ours[:512]
    print("BASIC's screen is",("the same" if same else "different"))
    if not same:
        for ram in (theirs,ours): print("\n".join("".join("#" if c & 0x80 else chr(((c & 0x3F) ^ 0x20) + 0x20) for c in ram[y * 32:y * 32 + 32]) for y in range(16)),"\n")
    return 0 if same else 1

def Pitch(samples,rate):
    """How long it sounds for, in seconds, and its frequency"""
    size = rate // 100
    loud = [ i for i in range(0,len(samples) - size,size) if max(samples[i:i + size]) - min(samples[i:i + size]) > 1000 ]
    if not loud: return 0,0
    part = samples[loud[0] + size * 20:loud[0] + size * 120]                    # A second from the middle
    ups = [ i for i in range(1,len(part)) if part[i - 1] < (max(part[max(0,i - 500):i + 500]) + min(part[max(0,i - 500):i + 500])) / 2 <= part[i] ]
    return (loud[-1] - loud[0]) / rate,(len(ups) - 1) * rate / (ups[-1] - ups[0])

def OneSound(d,n):
    d += "/sound{0}".format(n);os.makedirs(d)
    line = "SOUND {0},20".format(n)
    with open(ROM,"rb") as f: rom = f.read()
    Run(d,rom,700,theirs = [ "-wavwrite",d + "/theirs.wav" ],lua = "local k=0\nemu.register_frame_done(function() k=k+1\nif k==240 then emu.keypost('" + line + "\\n') end end)\n")
    with wave.open(d + "/theirs.wav") as w: rate = w.getframerate();theirs = array.array("h",w.readframes(w.getnframes()))[::w.getnchannels()]
    env = dict(os.environ,SDL_VIDEO_DRIVER = "dummy",SDL_AUDIO_DRIVER = "disk",SDL_AUDIO_DISK_OUTPUT_FILE = d + "/ours.raw")
    subprocess.run([ EMULATOR,"-storage",d,"-type",line + "\\n","-frames","700" ],env = env,capture_output = True,timeout = 60)
    with open(d + "/ours.raw","rb") as f: data = f.read()
    return n,Pitch(theirs[rate * 4:],rate),Pitch(array.array("h",data[:len(data) // 4 * 4])[::2],48000)

def Sound(d):
    """At its real speed, so it takes 15 seconds."""
    wrong = 0
    with ThreadPoolExecutor(5) as pool:
        for n,theirs,ours in pool.map(lambda n: OneSound(d,n),(1,50,128,200,240)):
            isSame = theirs[1] > 0 and abs(ours[1] / theirs[1] - 1) < 0.01 and abs(ours[0] - theirs[0]) < 0.1
            print("SOUND {0},20 : MAME {1:.2f}s {2:.1f}Hz, ours {3:.2f}s {4:.1f}Hz{5}".format(n,*theirs,*ours,"" if isSame else " : different"))
            wrong += not isSame
    return wrong

def Text(ram): return "\n".join("".join("#" if c & 0x80 else chr(((c & 0x3F) ^ 0x20) + 0x20) for c in ram[y * 32:y * 32 + 32]) for y in range(16))

def Tape(d,n,tape):
    """What moves, or is random, will differ. Both screens are printed then."""
    d += "/{0}".format(n);os.makedirs(d);shutil.copy(tape,d + "/t.c10")
    with open(ROM,"rb") as f: rom = f.read()
    with open(tape,"rb") as f: data = f.read()
    isCode = data[data.index(0x3C) + 11] == 2                                   # The name block's type
    loaded = 2400 + int(len(data) / 1.3)                                       # (With the time that MAME puts before each block)
    lua = ("local k=0\nemu.register_frame_done(function() k=k+1\nif k==240 then emu.keypost('{0}\\n') end\nif k==400 then manager.machine.cassettes[':cassette']:play() end\n" +
           "if k=={1} then emu.keypost('{2}\\n') end end)\n").format("CLOADM" if isCode else "CLOAD",loaded,"EXEC" if isCode else "RUN")
    theirs,ours = Run(d,rom,loaded + 900,theirs = [ "-cass",d + "/t.c10" ],ours = [ "-load",d + "/t.c10" ],lua = lua)
    return os.path.basename(tape),theirs[:512] == ours[:512],Text(theirs),Text(ours)

def Tapes(d,tapes):
    with ThreadPoolExecutor(max(1,(os.cpu_count() or 2) // 2)) as pool: results = list(pool.map(lambda t: Tape(d,*t),enumerate(tapes)))
    for name,same,theirs,ours in results:
        print(name,": the same" if same else ": different, MAME's on the left")
        if not same: print("\n".join(a + " | " + b for a,b in zip(theirs.split("\n"),ours.split("\n")) if a.strip() or b.strip()))
    return sum(not r[1] for r in results)

if __name__ == "__main__":
    asked = sys.argv[1:] or [ "cpu","screens","basic","sound" ]
    d = tempfile.mkdtemp()
    wrong = Tapes(d,asked[1:]) if asked[0] == "tapes" else sum({ "cpu":CPU,"screens":Screens,"basic":Basic,"sound":Sound }[a](d) for a in asked)
    if wrong: print("The last files are in",d)
    else: shutil.rmtree(d)
    sys.exit(wrong != 0)
