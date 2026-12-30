# *******************************************************************************************
# *******************************************************************************************
#
#       Name :      debugger.py
#       Purpose :   The debugger's keys, tried on the PC version. It takes 12 seconds.
#       Date :      30th December 2026
#       Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
#
# *******************************************************************************************
# *******************************************************************************************
#
#       python3 source/tests/debugger/debugger.py       from the top directory, with build/mc10 made
#
import subprocess,time
P="46803"
E=subprocess.Popen(["build/mc10","-storage","build","-headless","-control",P],stdin=subprocess.DEVNULL,stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL)
time.sleep(5)
def c(*a):
    r=subprocess.run(["python3","source/scripts/control.py","--port","tcp:localhost:"+P,*a],capture_output=True,text=True,timeout=30);return (r.stdout+r.stderr).strip()
def regs(): return dict(x.split("=") for x in c("regs").split() if "=" in x)
bad=0
def check(n,ok,what=""):
    global bad;bad+=not ok;print("ok   " if ok else "WRONG",n,what)
# loop: 5000 LDA #0 ; INCA ; JSR $5010 ; BRA $5002    5010 INCB ; RTS
c("poke","5000","86","0","4C","BD","50","10","20","FA");c("poke","5010","5C","39")
c("pause");c("regs","pc=5000","b=0");c("resume");time.sleep(.3)
c("key","scroll");time.sleep(.4)
a=c("status");time.sleep(.4);check("scroll stops it",a==c("status"),a)
pc=int(regs()["PC"],16);check("in the program",0x5000<=pc<=0x5011,hex(pc))
for i in range(12):
    if regs()["PC"]=="5003": break
    c("key","f7");time.sleep(.15)
r=regs();check("steps to the JSR",r["PC"]=="5003",r["PC"])
c("key","f7");time.sleep(.2);check("f7 goes into it",regs()["PC"]=="5010",regs()["PC"])
c("key","f7");c("key","f7");time.sleep(.2);check("and out",regs()["PC"]=="5006",regs()["PC"])
c("key","f7");c("key","f7");time.sleep(.2);b=int(regs()["B"],16)
c("key","f8");time.sleep(.3);r=regs();check("f8 goes over it",r["PC"]=="5006" and int(r["B"],16)==(b+1)&255,r["PC"])
c("key","5","0","1","0");c("key","f9");c("key","f5");time.sleep(.4);r=regs();check("breakpoint",r["PC"]=="5010",r["PC"])
b=int(r["B"],16);c("key","f5");time.sleep(.4);r=regs();check("and again, once round",r["PC"]=="5010" and int(r["B"],16)==(b+1)&255,r["B"])
check("memory is as it was",c("peek","5010","2").split()[1:3]==["5C","39"],c("peek","5010","2"))
c("key","f9");c("key","scroll");time.sleep(.3);a=c("status");time.sleep(.3);check("scroll runs it",a!=c("status"))
c("key","f1");time.sleep(4);check("after reset, BASIC",("OK" in c("screen")),c("screen")[-20:])
E.terminate()
print(bad,"wrong")
