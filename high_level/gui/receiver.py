import socket, time, tkinter as tk
from tkinter import ttk
from collections import deque

PORT = 4210
COLS = ["ms", "right", "left", "front", "err", "cmdL", "cmdR",
        "blocked", "vis_valid", "wall_ahead", "front_diff"]

# key sent to ESP, label, min, max, default
PARAMS = [
    ("Kp",     "Kp",             0, 10,  2.0),
    ("Ki",     "Ki",             0, 2,   0.0),
    ("Kd",     "Kd",             0, 3,   0.3),
    ("base",   "Base speed",     0, 255, 150),
    ("maxc",   "Max correction", 0, 255, 80),
    ("side",   "Side target cm", 5, 40,  15),
    ("nowall", "No-wall cm",     20, 100, 45),
    ("front",  "Front stop cm",  5, 40,  12),
]

class App:
    def __init__(self, root):
        self.root = root
        root.title("Maze car PID tuner")
        self.sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
        self.sock.setblocking(False)
        self.esp = None
        self.last_rx = 0
        self.last_ping = 0
        self.running = False
        self.errs = deque(maxlen=200)
        self.vars, self.scales = {}, {}

        # --- connection row ---
        top = ttk.Frame(root, padding=8); top.pack(fill="x")
        ttk.Label(top, text="ESP32 IP:").pack(side="left")
        self.ip = tk.StringVar(value="192.168.87.14")
        ttk.Entry(top, textvariable=self.ip, width=16).pack(side="left", padx=4)
        ttk.Button(top, text="Connect", command=self.connect).pack(side="left")
        self.status = ttk.Label(top, text="not connected", foreground="gray")
        self.status.pack(side="left", padx=10)

        # --- parameter rows ---
        pf = ttk.LabelFrame(root, text="Parameters (release slider or press Enter to send)", padding=8)
        pf.pack(fill="x", padx=8, pady=4)
        for r, (key, label, lo, hi, dflt) in enumerate(PARAMS):
            ttk.Label(pf, text=label, width=15).grid(row=r, column=0, sticky="w")
            sv = tk.StringVar(value=f"{dflt:.2f}")
            self.vars[key] = sv  # Assign before sc.set(dflt) triggers the callback

            sc = ttk.Scale(pf, from_=lo, to=hi, length=260,
                           command=lambda v, k=key: self.vars[k].set(f"{float(v):.2f}"))
            sc.set(dflt)
            sc.grid(row=r, column=1, padx=6)
            sc.bind("<ButtonRelease-1>", lambda e, k=key: self.send_param(k))
            self.scales[key] = sc

            en = ttk.Entry(pf, textvariable=sv, width=8)
            en.grid(row=r, column=2)
            en.bind("<Return>", lambda e, k=key: self.entry_send(k))


        # --- buttons ---
        bf = ttk.Frame(root, padding=8); bf.pack(fill="x")
        ttk.Button(bf, text="Send all", command=self.send_all).pack(side="left")
        self.runbtn = ttk.Button(bf, text="RUN car", command=self.toggle_run)
        self.runbtn.pack(side="left", padx=8)
        ttk.Button(bf, text="Copy as C++", command=self.copy_cpp).pack(side="left")

        # --- live readout ---
        lf = ttk.LabelFrame(root, text="Live data", padding=8)
        lf.pack(fill="x", padx=8, pady=4)
        self.live = ttk.Label(lf, text="-", font=("monospace", 11), justify="left")
        self.live.pack(anchor="w")
        self.canvas = tk.Canvas(lf, width=420, height=120, bg="white")
        self.canvas.pack(pady=4)
        ttk.Label(lf, text="plot: steering error (center line = 0)").pack(anchor="w")

        self.poll()

    # ---------- network ----------
    def connect(self):
        self.esp = (self.ip.get().strip(), PORT)
        self.send("hi")
        self.status.config(text="connecting...", foreground="orange")

    def send(self, msg):
        if self.esp:
            try: self.sock.sendto(msg.encode(), self.esp)
            except OSError: pass

    def send_param(self, key):
        try: self.send(f"{key}={float(self.vars[key].get()):.3f}")
        except ValueError: pass

    def entry_send(self, key):
        try:
            self.scales[key].set(float(self.vars[key].get()))
            self.send_param(key)
        except ValueError: pass

    def send_all(self):
        for key, *_ in PARAMS: self.send_param(key)

    def toggle_run(self):
        self.running = not self.running
        self.send(f"run={int(self.running)}")
        self.runbtn.config(text="STOP car" if self.running else "RUN car")

    def copy_cpp(self):
        g = lambda k: self.vars[k].get()
        s = (f"float Kp = {g('Kp')}f, Ki = {g('Ki')}f, Kd = {g('Kd')}f;\n"
             f"int baseSpeed = {int(float(g('base')))};\n"
             f"float maxCorrection = {g('maxc')}f;\n"
             f"float sideTargetCm = {g('side')}f;\n"
             f"float noWallCm = {g('nowall')}f;\n"
             f"float frontStopCm = {g('front')}f;")
        self.root.clipboard_clear(); self.root.clipboard_append(s)
        self.status.config(text="copied to clipboard", foreground="blue")

    # ---------- main poll loop (every 50 ms) ----------
    def poll(self):
        now = time.time()
        if self.esp and now - self.last_ping > 2:     # keepalive / re-subscribe
            self.send("hi"); self.last_ping = now
        try:
            while True:
                data, _ = self.sock.recvfrom(256)
                p = data.decode(errors="ignore").strip().split(",")
                if len(p) == len(COLS):
                    self.last_rx = now
                    self.update_live(dict(zip(COLS, p)))
        except BlockingIOError:
            pass
        if self.esp:
            ok = now - self.last_rx < 1.5
            self.status.config(text="receiving" if ok else "no data (check IP / hotspot)",
                               foreground="green" if ok else "red")
        self.root.after(50, self.poll)

    def update_live(self, d):
        self.live.config(text=(
            f"right {d['right']:>6} cm   left {d['left']:>6} cm   front {d['front']:>6} cm\n"
            f"error {d['err']:>6}      cmd L/R {d['cmdL']}/{d['cmdR']}\n"
            f"blocked {d['blocked']}   wall_ahead {d['wall_ahead']}   front_diff {d['front_diff']}"))
        try: self.errs.append(float(d["err"]))
        except ValueError: pass
        self.draw()

    def draw(self):
        c, W, H = self.canvas, 420, 120
        c.delete("all")
        c.create_line(0, H/2, W, H/2, fill="#ccc")
        if len(self.errs) < 2: return
        m = max(10.0, max(abs(e) for e in self.errs))
        pts = []
        for i, e in enumerate(self.errs):
            pts += [i * W / self.errs.maxlen, H/2 - (e / m) * (H/2 - 4)]
        c.create_line(*pts, fill="#d33", width=2)
        c.create_text(W-4, 8, text=f"±{m:.0f}", anchor="ne", fill="gray")

root = tk.Tk()
App(root)
root.mainloop()
