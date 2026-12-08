import json
import time
import threading
import websocket
import customtkinter as ctk
from matplotlib.backends.backend_tkagg import FigureCanvasTkAgg
from matplotlib.figure import Figure

ctk.set_appearance_mode("dark")
ctk.set_default_color_theme("blue")


class PIDTuningApp(ctk.CTk):
    def __init__(self):
        super().__init__()
        self.title("PID Tuning - Dual Wheel Encoders (WebSocket)")
        self.geometry("1120x650")

        self.running = False
        self.ws = None
        self.ws_connected = False
        self.start_time = time.time()

        self.times = []
        self.targets = []
        self.left_speeds = []
        self.right_speeds = []

        self.sim_left = 0.0
        self.sim_right = 0.0
        self.latest_esp_left = 0.0
        self.latest_esp_right = 0.0

        self.build_ui()
        self.after(100, self.update_loop)
        self.protocol("WM_DELETE_WINDOW", self.on_close)

    def build_ui(self):
        self.grid_columnconfigure(1, weight=1)
        self.grid_rowconfigure(0, weight=1)

        # --- left frame ---
        ctrl_frame = ctk.CTkFrame(self, width=320, corner_radius=12)
        ctrl_frame.grid(row=0, column=0, padx=15, pady=15, sticky="nsew")

        ctk.CTkLabel(ctrl_frame, text="WebSocket Connection", font=("Arial", 16, "bold")).pack(pady=(15, 5))

        self.ws_entry = ctk.CTkEntry(ctrl_frame, placeholder_text="ws://192.168.4.1:81")
        self.ws_entry.insert(0, "ws://192.168.4.1:81")
        self.ws_entry.pack(padx=20, pady=5, fill="x")

        self.sim_switch = ctk.CTkSwitch(ctrl_frame, text="Simulation Mode (بدون ESP32)")
        self.sim_switch.select()
        self.sim_switch.pack(padx=20, pady=6)

        ws_btn_row = ctk.CTkFrame(ctrl_frame, fg_color="transparent")
        ws_btn_row.pack(padx=20, pady=4, fill="x")

        ctk.CTkButton(ws_btn_row, text="Connect WS", command=self.connect_ws).pack(
            side="left", expand=True, padx=(0, 4)
        )
        ctk.CTkButton(ws_btn_row, text="Disconnect", fg_color="#664400", command=self.disconnect_ws).pack(
            side="right", expand=True, padx=(4, 0)
        )

        ctk.CTkLabel(ctrl_frame, text="PID Parameters", font=("Arial", 16, "bold")).pack(pady=(12, 5))

        self.kp_entry = self.make_input(ctrl_frame, "Kp:", "1.2")
        self.ki_entry = self.make_input(ctrl_frame, "Ki:", "0.1")
        self.kd_entry = self.make_input(ctrl_frame, "Kd:", "0.05")
        self.setpoint_entry = self.make_input(ctrl_frame, "Target Speed:", "150")

        ctk.CTkButton(ctrl_frame, text="Send PID via WebSocket", command=self.send_pid).pack(
            padx=20, pady=(14, 6), fill="x"
        )

        graph_btn_row = ctk.CTkFrame(ctrl_frame, fg_color="transparent")
        graph_btn_row.pack(padx=20, pady=6, fill="x")

        self.toggle_btn = ctk.CTkButton(graph_btn_row, text="Start Graph", fg_color="green", command=self.toggle_stream)
        self.toggle_btn.pack(side="left", expand=True, padx=(0, 4))

        ctk.CTkButton(graph_btn_row, text="Clear", fg_color="#555555", command=self.clear_graph).pack(
            side="right", expand=True, padx=(4, 0)
        )

        self.status_label = ctk.CTkLabel(ctrl_frame, text="Status: Ready (Sim Mode)", text_color="#4da6ff", wraplength=270)
        self.status_label.pack(pady=(10, 15))

        # --- right frame: at instant ---
        plot_frame = ctk.CTkFrame(self, corner_radius=12)
        plot_frame.grid(row=0, column=1, padx=(0, 15), pady=15, sticky="nsew")

        self.fig = Figure(figsize=(6.5, 4.5), dpi=100, facecolor="#1e1e1e")
        self.ax = self.fig.add_subplot(111)
        self.ax.set_facecolor("#262626")
        self.ax.set_title("Front-Left & Front-Right Wheel Speeds", color="white")
        self.ax.set_xlabel("Time (s)", color="white")
        self.ax.set_ylabel("Speed", color="white")
        self.ax.tick_params(colors="white")
        self.ax.grid(True, linestyle="--", alpha=0.3)

        (self.target_line,) = self.ax.plot([], [], label="Target Speed", linestyle="--", color="#ffcc00")
        (self.left_line,) = self.ax.plot([], [], label="Front-Left Speed", linewidth=2, color="#00e676")
        (self.right_line,) = self.ax.plot([], [], label="Front-Right Speed", linewidth=2, color="#00b0ff")
        self.ax.legend(facecolor="#1e1e1e", labelcolor="white")

        self.canvas = FigureCanvasTkAgg(self.fig, master=plot_frame)
        self.canvas.get_tk_widget().pack(fill="both", expand=True, padx=10, pady=10)

    def make_input(self, parent, label_text, default_val):
        row = ctk.CTkFrame(parent, fg_color="transparent")
        row.pack(padx=20, pady=4, fill="x")
        ctk.CTkLabel(row, text=label_text, width=100, anchor="w").pack(side="left")
        entry = ctk.CTkEntry(row)
        entry.insert(0, default_val)
        entry.pack(side="right", expand=True, fill="x")
        return entry

    def get_pid_values(self):
        kp = float(self.kp_entry.get())
        ki = float(self.ki_entry.get())
        kd = float(self.kd_entry.get())
        setpoint = float(self.setpoint_entry.get())
        return kp, ki, kd, setpoint

    def connect_ws(self):
        if self.sim_switch.get() == 1:
            self.sim_switch.deselect()

        url = self.ws_entry.get().strip()
        self.disconnect_ws()
        self.status_label.configure(text=f"Connecting to {url}...", text_color="#ffaa00")

        def on_open(ws):
            self.ws_connected = True
            self.after(0, lambda: self.status_label.configure(text="WebSocket Connected!", text_color="#00e676"))

        def on_message(ws, message):
            try:
                data = json.loads(message)
                # speed_l=left speed, speed_r=right speed
                l_val = data.get("left", data.get("speed_l", data.get("front_left", self.latest_esp_left)))
                r_val = data.get("right", data.get("speed_r", data.get("front_right", self.latest_esp_right)))
                self.latest_esp_left = float(l_val)
                self.latest_esp_right = float(r_val)
            except Exception:
                pass

        def on_error(ws, error):
            self.ws_connected = False
            self.after(0, lambda: self.status_label.configure(text=f"WS Error: {error}", text_color="#ff5555"))

        def on_close(ws, close_status_code, close_msg):
            self.ws_connected = False
            self.after(0, lambda: self.status_label.configure(text="WebSocket Disconnected", text_color="#ffaa00"))

        self.ws = websocket.WebSocketApp(
            url,
            on_open=on_open,
            on_message=on_message,
            on_error=on_error,
            on_close=on_close,
        )
        threading.Thread(target=self.ws.run_forever, daemon=True).start()

    def disconnect_ws(self):
        self.ws_connected = False
        if self.ws is not None:
            try:
                self.ws.close()
            except Exception:
                pass
            self.ws = None

    def send_pid(self):
        try:
            kp, ki, kd, setpoint = self.get_pid_values()
        except ValueError:
            self.status_label.configure(text="Error: Enter valid numbers!", text_color="#ff5555")
            return

        payload = {
            "type": "pid",
            "kp": kp,
            "ki": ki,
            "kd": kd,
            "setpoint": setpoint,
        }

        if self.sim_switch.get() == 1:
            self.status_label.configure(
                text=f"Sim Sent: Kp={kp}, Ki={ki}, Kd={kd}, SP={setpoint}", text_color="#00e676"
            )
            return

        if not self.ws_connected or self.ws is None:
            self.status_label.configure(text="Error: WebSocket is not connected!", text_color="#ff5555")
            return

        try:
            self.ws.send(json.dumps(payload))
            self.status_label.configure(
                text=f"Sent: Kp={kp}, Ki={ki}, Kd={kd}, SP={setpoint}", text_color="#00e676"
            )
        except Exception as e:
            self.status_label.configure(text=f"Send failed: {e}", text_color="#ff5555")

    def toggle_stream(self):
        self.running = not self.running
        if self.running:
            if not self.times:
                self.start_time = time.time()
            self.toggle_btn.configure(text="Stop Graph", fg_color="#cc3333")
        else:
            self.toggle_btn.configure(text="Start Graph", fg_color="green")

    def clear_graph(self):
        self.times.clear()
        self.targets.clear()
        self.left_speeds.clear()
        self.right_speeds.clear()
        self.sim_left = 0.0
        self.sim_right = 0.0
        self.start_time = time.time()
        self.target_line.set_data([], [])
        self.left_line.set_data([], [])
        self.right_line.set_data([], [])
        self.canvas.draw()

    def update_loop(self):
        if self.running:
            try:
                kp, ki, kd, setpoint = self.get_pid_values()
            except ValueError:
                kp, ki, kd, setpoint = 1.0, 0.0, 0.0, 0.0

            elapsed = round(time.time() - self.start_time, 2)

            if self.sim_switch.get() == 1:
                gain = min(0.25, max(0.02, kp * 0.12))
                self.sim_left += (setpoint - self.sim_left) * gain
                # difference in simulation
                self.sim_right += (setpoint - self.sim_right) * (gain * 0.92)
                l_speed = self.sim_left
                r_speed = self.sim_right
            else:
                l_speed = self.latest_esp_left
                r_speed = self.latest_esp_right

            self.times.append(elapsed)
            self.targets.append(setpoint)
            self.left_speeds.append(l_speed)
            self.right_speeds.append(r_speed)

            self.times = self.times[-100:]
            self.targets = self.targets[-100:]
            self.left_speeds = self.left_speeds[-100:]
            self.right_speeds = self.right_speeds[-100:]

            self.target_line.set_data(self.times, self.targets)
            self.left_line.set_data(self.times, self.left_speeds)
            self.right_line.set_data(self.times, self.right_speeds)
            self.ax.relim()
            self.ax.autoscale_view()
            self.canvas.draw_idle()

        self.after(100, self.update_loop)

    def on_close(self):
        self.disconnect_ws()
        self.destroy()


if __name__ == "__main__":
    app = PIDTuningApp()
    app.mainloop()
