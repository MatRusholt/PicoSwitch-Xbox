"""PicoSwitch USB gamepad test. Requires Python 3 and hidapi."""
import time, tkinter as tk
import hid

bg, panel, muted, green = "#101921", "#1a2934", "#aec3d0", "#62e5ae"
root=tk.Tk()
root.title("PicoSwitch · USB-test")
root.configure(bg=bg, padx=22, pady=18)
def label(text, size=11, color="white", parent=root, bold=False):
    return tk.Label(parent,text=text,fg=color,bg=parent["bg"],anchor="w",
                    font=("Segoe UI",size,"bold" if bold else "normal"))
label("PicoSwitch   /   To spillere",18,bold=True).pack(fill="x")
sub=label("Søger efter PicoSwitch …",10,muted)
sub.pack(fill="x",pady=(0,12))
label("Par én ad gangen. Hold A på den første og B på den anden samtidig.",11).pack(fill="x",pady=(0,10))
rows=[]
for i in range(4):
    row=tk.Frame(root,bg=panel,padx=12,pady=9)
    row.pack(fill="x",pady=3)
    label("USB "+str(i+1),12,parent=row,bold=True).pack(side="left")
    key=label("–",12,muted,row,True)
    key.pack(side="left",padx=20)
    count=label("",10,muted,row)
    count.pack(side="right")
    rows.append((key,count))
status=label("",12,green,bold=True)
status.pack(fill="x",pady=(12,3))
label("Kun knaptryk fra Picoens USB-indgange tæller. Bogstaverne følger Xbox-layoutet\ni PicoSwitch med standardknapplacering. USB-data alene beviser ikke parring.",10,muted).pack(fill="x")
dev={}
seen=set()
passed=False
states={}
last={}
counts=[0]*4
scan=0
def reset():
    global passed
    passed=False
    seen.clear()
    counts[:]=[0]*4
tk.Button(root,text="Nulstil test",command=reset,bg=panel,fg="white",relief="flat",padx=12,pady=5).pack(anchor="w",pady=(10,0))
keys="X A B Y LB RB LT RT View Menu LS RS Xbox Del".split()
def poll():
    global scan,passed
    now=time.monotonic()
    if now>=scan:
        scan=now+1
        found={d["interface_number"]:d for d in hid.enumerate(0xf0d,0x92)
               if d["product_string"]=="PICOSWITCH CONTROLLER" and 0<=d["interface_number"]<4}
        for i in list(dev):
            if i not in found or found[i]["path"]!=dev[i][0]:
                dev.pop(i)[1].close()
                states.pop(i,None)
                last.pop(i,None)
                reset()
        for i,d in found.items():
            if i in dev: continue
            h=hid.device()
            try:
                h.open_path(d["path"])
                h.set_nonblocking(1)
            except OSError: continue
            dev[i]=(d["path"],h)
        sub.config(text=f"{len(dev)} af 4 USB-indgange åbne   ·   Ingen direkte Windows-Bluetooth-input")
    active={}
    for i,(key,count) in enumerate(rows):
        if i in dev:
            try:
                for _ in range(64):
                    b=dev[i][1].read(16)
                    if not b: break
                    if len(b)!=8: continue
                    mask=b[0]|(b[1]<<8)
                    if mask & ~states.get(i,0):
                        counts[i]+=1
                        seen.add(i)
                    states[i]=mask
                    last[i]=now
            except OSError:
                dev.pop(i)[1].close()
                states.pop(i,None)
                last.pop(i,None)
                reset()
        fresh=i in dev and now-last.get(i,-1)<0.18
        m=states.get(i,0) if fresh else 0
        if m: active[i]=m
        desc=" + ".join(k for n,k in enumerate(keys) if m&(1<<n))
        key.config(text=desc or ("Ingen knap nede" if fresh else "Afventer data"),fg=green if m else muted)
        count.config(text=f"{counts[i]} tryk")
    if any(a==2 and b==4 and i!=j for i,a in active.items() for j,b in active.items()): passed=True
    status.config(text="A og B registreret samtidig på to USB-indgange" if passed else
                  f"Knaptryk registreret på {len(seen)} USB-indgange")
    root.after(16,poll)
poll()
root.mainloop()
