"""DrumMachine live control. Python 3 + pyserial. Start: python drum_panel.py"""
import tkinter as tk
from tkinter import ttk, messagebox
from collections import deque
import time
try:
    import serial
    from serial.tools import list_ports
except ImportError:
    raise SystemExit("Install pyserial first: python -m pip install pyserial")

PARAMS = {
    "FM Drum": ["fm_volume", "fm_mod_pitch", "fm_pb_level", "fm_pb_decay", "fm_pitch", "fm_decay", "fm_shape"],
    "Snare": ["snare_volume", "snare_attack", "snare_snappy", "snare_drum_vca", "snare_decay", "snare_pitch"],
    "Hi-Hat": ["hihat_volume", "hihat_tone", "hihat_decay", "hihat_open", "hihat_pitch"],
    "Weitere": ["dac1", "dac2", "dac3", "dac4", "dac5", "free_vca"],
}

class Panel(tk.Tk):
    def __init__(self):
        super().__init__()
        self.title("Digital Analog Drums — Live Test")
        self.geometry("760x720")
        self.minsize(630, 640)
        self.port = None
        self.queue = deque()
        self.pending = False
        self.deadline = 0
        self.rx = bytearray()
        self.values = {}
        self.reported = {}
        self.busy_status = tk.StringVar(value="Nicht verbunden")
        self.port_name = tk.StringVar()
        self.drum = tk.StringVar(value="fm")
        self.interval = tk.StringVar(value="5000")
        self.pulse_ms = tk.StringVar(value="5")
        self.fm = tk.IntVar(value=1)
        self.mode = tk.IntVar(value=0)
        self.tempo_status = tk.StringVar(value="—")
        self.controls = []
        self.build()
        self.refresh_ports()
        self.protocol("WM_DELETE_WINDOW", self.close)
        self.after(30, self.poll)

    def action(self, parent, label, command, **kwargs):
        button = ttk.Button(parent, text=label, command=command, **kwargs)
        self.controls.append(button)
        return button

    def build(self):
        top = ttk.Frame(self, padding=12); top.pack(fill="x")
        ttk.Label(top, text="DRUM MACHINE", font=("TkDefaultFont", 20, "bold")).pack(anchor="w")
        conn = ttk.Frame(top); conn.pack(fill="x", pady=(8, 0))
        self.ports = ttk.Combobox(conn, textvariable=self.port_name, width=22)
        self.ports.pack(side="left")
        ttk.Button(conn,text="Ports aktualisieren",command=self.refresh_ports).pack(side="left",padx=5)
        self.connect_button=ttk.Button(conn,text="Verbinden",command=self.toggle)
        self.connect_button.pack(side="left")
        ttk.Label(top,textvariable=self.busy_status).pack(anchor="w",pady=(5,0))
        play=ttk.LabelFrame(self,text="Trigger",padding=10);play.pack(fill="x",padx=12)
        for label,d in [("FM Drum","fm"),("Snare","snare"),("Hi-Hat","hihat")]:
            ttk.Radiobutton(play,text=label,variable=self.drum,value=d).pack(side="left")
        self.action(play,"Einzelschlag",lambda:self.send("hit "+self.drum.get())).pack(side="left",padx=(8,2))
        self.action(play,"Auto",lambda:self.send("auto "+self.drum.get())).pack(side="left",padx=2)
        self.action(play,"Alle",lambda:self.send("auto all")).pack(side="left",padx=2)
        self.action(play,"Stop",lambda:self.send("stop")).pack(side="left",padx=2)
        timing=ttk.Frame(self,padding=(12,8));timing.pack(fill="x")
        ttk.Label(timing,text="Intervall (ms)").pack(side="left")
        ttk.Entry(timing,textvariable=self.interval,width=7).pack(side="left",padx=4)
        self.action(timing,"Set",lambda:self.send("interval "+self.interval.get())).pack(side="left")
        ttk.Label(timing,text="Impuls (ms)").pack(side="left",padx=(12,0))
        ttk.Entry(timing,textvariable=self.pulse_ms,width=5).pack(side="left",padx=4)
        self.action(timing,"Set",lambda:self.send("pulse "+self.pulse_ms.get())).pack(side="left")
        ttk.Label(timing,textvariable=self.tempo_status).pack(side="right")
        sw=ttk.Frame(self,padding=(12,0,12,8));sw.pack(fill="x")
        ttk.Checkbutton(sw,text="FM-Switch GP2 HIGH (FM aus)",variable=self.fm,command=lambda:self.send("fm "+str(self.fm.get()))).pack(side="left")
        ttk.Checkbutton(sw,text="Mode-Switch GP3 HIGH",variable=self.mode,command=lambda:self.send("mode "+str(self.mode.get()))).pack(side="left",padx=12)
        self.action(sw,"Werte lesen",lambda:self.send("list")).pack(side="right")
        self.action(sw,"Startwerte",lambda:self.send("defaults",follow="list")).pack(side="right",padx=6)
        notebook=ttk.Notebook(self);notebook.pack(fill="both",expand=True,padx=12)
        for group, params in PARAMS.items():
            f=ttk.Frame(notebook,padding=12);notebook.add(f,text=group)
            f.columnconfigure(1,weight=1)
            for i,name in enumerate(params):
                maxv=3.3 if name.endswith("_volume") or name=="free_vca" else 5
                val=tk.StringVar(value="0.0000");slider=tk.DoubleVar(value=0)
                actual=tk.StringVar(value="—")
                self.values[name]=(val,slider,actual,maxv)
                ttk.Label(f,text=name).grid(row=i,column=0,sticky="w",pady=8,padx=(0,8))
                scale=ttk.Scale(f,from_=0,to=maxv,variable=slider,command=lambda v,n=name:self.slider_change(n,v))
                scale.grid(row=i,column=1,sticky="ew",padx=5)
                ent=ttk.Entry(f,textvariable=val,width=9);ent.grid(row=i,column=2,padx=5)
                ent.bind("<Return>",lambda e,n=name:self.apply(n))
                self.action(f,"Set V",lambda n=name:self.apply(n)).grid(row=i,column=3,padx=3)
                ttk.Label(f,textvariable=actual,width=12).grid(row=i,column=4,padx=4)
                scale.bind("<ButtonRelease-1>",lambda e,n=name:self.apply(n))
            ttk.Label(f,text="Werte in Volt; rechts zuletzt gemeldeter DAC-Sollwert.\nVolume: 0 V laut, 3.3 V stark gedämpft.").grid(row=len(params),column=0,columnspan=5,sticky="w",pady=10)
        bottom=ttk.Frame(self,padding=12);bottom.pack(fill="x")
        self.manual=tk.StringVar()
        e=ttk.Entry(bottom,textvariable=self.manual);e.pack(side="left",fill="x",expand=True)
        e.bind("<Return>",lambda e:self.manual_send())
        self.action(bottom,"Senden",self.manual_send).pack(side="left",padx=5)
        self.log=tk.Text(self,height=6,wrap="word",state="disabled")
        self.log.pack(fill="x",padx=12,pady=(0,12))
        self.set_enabled(False)

    def set_enabled(self,enabled):
        for c in self.controls:c.configure(state="normal" if enabled else "disabled")

    def refresh_ports(self):
        ports=[p.device for p in list_ports.comports()]
        self.ports["values"]=ports
        if not self.port_name.get() and ports:self.port_name.set(ports[0])

    def toggle(self):
        if self.port:self.disconnect();return
        try:
            self.port=serial.Serial(self.port_name.get(),115200,timeout=0,write_timeout=0.3)
            self.port.reset_input_buffer()
            self.connect_button.configure(text="Trennen")
            self.busy_status.set("Verbunden — lese Firmware")
            self.set_enabled(True)
            self.send("list")
        except (serial.SerialException,ValueError,OSError) as exc:
            self.disconnect()
            messagebox.showerror("Verbindung",str(exc))

    def disconnect(self):
        if self.port:
            try:self.port.close()
            except OSError:pass
        self.port=None;self.queue.clear();self.rx.clear();self.pending=False
        self.set_enabled(False);self.connect_button.configure(text="Verbinden")
        self.busy_status.set("Nicht verbunden")

    def slider_change(self,name,v):
        self.values[name][0].set(f"{float(v):.3f}")

    def apply(self,name):
        val,_,_,maxv=self.values[name]
        try:
            v=float(val.get().replace(",","."))
            if not 0<=v<=maxv:raise ValueError()
        except ValueError:
            messagebox.showerror("Spannung",f"Für {name}: 0 bis {maxv} V eingeben.")
            return
        self.send(f"set {name} {v:.4f}")

    def manual_send(self):
        text=self.manual.get().strip()
        if text:self.send(text);self.manual.set("")

    def send(self,cmd,follow=None):
        if not self.port:return
        if len(cmd)>120 or "\n" in cmd or "\r" in cmd:return
        if len(self.queue)>=32:
            self.busy_status.set("Warteschlange voll — bitte warten");return
        self.queue.append(cmd)
        if follow:self.queue.append(follow)

    def append(self,line):
        self.log.configure(state="normal");self.log.insert("end",line+"\n")
        if int(self.log.index("end-1c").split(".")[0])>250:self.log.delete("1.0","100.0")
        self.log.see("end");self.log.configure(state="disabled")

    def receive(self,line):
        parts=line.split()
        if not parts:return
        if parts[0]=="VALUE" and len(parts)==5 and parts[1] in self.values:
            name=parts[1];val,slider,actual,_=self.values[name]
            try:
                requested=float(parts[2]);applied=float(parts[3])
                slider.set(requested);val.set(f"{requested:.4f}")
                actual.set(f"{applied:.4f} V (Soll)")
                self.reported[name]=requested
            except ValueError:pass
        elif parts[0]=="STATUS" and len(parts)==7:
            # Do not silently overwrite the user's current radio-button selection.
            self.tempo_status.set(parts[1]+" / "+parts[2])
            self.interval.set(parts[3]);self.pulse_ms.set(parts[4])
            try:self.fm.set(int(parts[5]));self.mode.set(int(parts[6]))
            except ValueError:pass
            # Selection can affect effective values; mark old output reports as stale.
            for name in ("fm_volume","snare_volume","hihat_volume"):
                self.values[name][2].set("— lesen")
        elif line=="END":
            self.pending=False
            self.busy_status.set("Verbunden")
        self.append(line)

    def poll(self):
        if self.port:
            try:
                data=self.port.read(min(self.port.in_waiting,4096))
                self.rx.extend(data)
                while b"\n" in self.rx:
                    raw,_,rest=self.rx.partition(b"\n");self.rx=bytearray(rest)
                    self.receive(raw.decode("ascii",errors="replace").strip())
                if len(self.rx)>8192:self.rx.clear()
                if self.pending and time.monotonic()>self.deadline:
                    self.queue.clear();self.pending=False
                    self.busy_status.set("Keine Antwort — Firmware/Port prüfen")
                    self.append("Timeout: keine vollständige END-Antwort; Warteschlange verworfen.")
                if not self.pending and self.queue:
                    cmd=self.queue.popleft();self.port.write((cmd+"\n").encode("ascii"))
                    self.pending=True;self.deadline=time.monotonic()+3
                    self.append("> "+cmd)
            except (serial.SerialException,OSError,UnicodeError) as exc:
                self.append(str(exc));self.disconnect()
        self.after(30,self.poll)

    def close(self):
        self.disconnect();self.destroy()

if __name__=="__main__":
    Panel().mainloop()
