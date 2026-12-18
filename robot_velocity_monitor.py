#!/usr/bin/env python3
"""External monitor for one robot's command and vision velocity curves.

Default command capture uses a raw AF_PACKET socket, so run with sudo or give
Python CAP_NET_RAW. Vision data is read from Athena's existing Python port.
"""

from __future__ import annotations

import argparse
import math
import os
import socket
import struct
import subprocess
import sys
import tempfile
import threading
import time
from collections import deque
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
PROTO_DIR = ROOT / "Kun2" / "Medusa" / "share" / "proto"
VISION_PORT = 41001
COMMAND_PORTS = {"blue": 50011, "yellow": 50012}
MC_ADDR = "225.225.225.225"
MC_PORT = 13134
OFFLINE_AFTER = 2.0
DATA_STALE_AFTER = 0.3


def normalize_angle(angle: float) -> float:
    while angle > math.pi:
        angle -= 2.0 * math.pi
    while angle <= -math.pi:
        angle += 2.0 * math.pi
    return angle


def rotate(x: float, y: float, angle: float) -> tuple[float, float]:
    c = math.cos(angle)
    s = math.sin(angle)
    return x * c - y * s, x * s + y * c


def compile_protos():
    # The system protoc on this machine may generate legacy descriptors while
    # the zcrazy conda env ships a newer protobuf runtime. The pure-Python
    # backend keeps this standalone monitor compatible without changing envs.
    os.environ.setdefault("PROTOCOL_BUFFERS_PYTHON_IMPLEMENTATION", "python")
    out_dir = Path(tempfile.gettempdir()) / "robocup_monitor_pb2"
    out_dir.mkdir(parents=True, exist_ok=True)
    needed = [out_dir / "vision_detection_pb2.py", out_dir / "zss_cmd_pb2.py"]
    sources = [
        PROTO_DIR / "vision_detection.proto",
        PROTO_DIR / "zss_cmd_type.proto",
        PROTO_DIR / "zss_cmd.proto",
    ]
    if not all(p.exists() for p in needed):
        cmd = [
            "protoc",
            "--experimental_allow_proto3_optional",
            f"-I{PROTO_DIR}",
            f"--python_out={out_dir}",
            *[str(s) for s in sources],
        ]
        subprocess.check_call(cmd)
    sys.path.insert(0, str(out_dir))
    import vision_detection_pb2  # type: ignore
    import zss_cmd_pb2  # type: ignore

    return vision_detection_pb2, zss_cmd_pb2


def find_ipv4_udp_payload(packet: bytes, wanted_ports: set[int]) -> tuple[int, bytes] | None:
    """Return (dst_port, payload) for an IPv4 UDP packet inside a link frame."""
    # Loopback AF_PACKET frames are usually Ethernet-like, but scanning makes the
    # parser robust to cooked headers and VLAN-ish offsets.
    for off in range(0, min(64, max(0, len(packet) - 28))):
        first = packet[off]
        if first >> 4 != 4:
            continue
        ihl = (first & 0x0F) * 4
        if ihl < 20 or len(packet) < off + ihl + 8:
            continue
        proto = packet[off + 9]
        if proto != 17:
            continue
        total_len = struct.unpack_from("!H", packet, off + 2)[0]
        if total_len < ihl + 8 or len(packet) < off + total_len:
            continue
        udp_off = off + ihl
        _src_port, dst_port, udp_len, _checksum = struct.unpack_from("!HHHH", packet, udp_off)
        if dst_port not in wanted_ports or udp_len < 8:
            continue
        payload = packet[udp_off + 8 : udp_off + min(udp_len, total_len - ihl)]
        return dst_port, payload
    return None


class MonitorState:
    def __init__(self) -> None:
        self.lock = threading.Lock()
        self.selected: tuple[str, int] | None = None
        self.selection_version = 0
        self.robots: dict[tuple[str, int], dict] = {}
        self.command: dict | None = None
        self.vision: dict | None = None
        self.error: str | None = None

    def select(self, team: str, robot_id: int) -> None:
        with self.lock:
            key = (team, robot_id)
            if self.selected == key:
                return
            self.selected = key
            self.selection_version += 1
            self.command = None
            self.vision = None

    def set_command(self, key: tuple[str, int], data: dict) -> None:
        with self.lock:
            if self.selected == key:
                self.command = data

    def set_vision(self, key: tuple[str, int], data: dict) -> None:
        with self.lock:
            if self.selected == key:
                self.vision = data

    def set_robot(self, key: tuple[str, int], data: dict) -> None:
        with self.lock:
            self.robots[key] = data

    def set_error(self, message: str) -> None:
        with self.lock:
            self.error = message

    def snapshot(self) -> dict:
        with self.lock:
            selected_robot = self.robots.get(self.selected) if self.selected else None
            return {
                "selected": self.selected,
                "selection_version": self.selection_version,
                "robots": dict(self.robots),
                "selected_robot": dict(selected_robot) if selected_robot else None,
                "command": dict(self.command) if self.command else None,
                "vision": dict(self.vision) if self.vision else None,
                "error": self.error,
            }


def team_int_to_name(team: int) -> str | None:
    if team == 1:
        return "blue"
    if team == 2:
        return "yellow"
    return None


def discover_robots(pb, multicast_ip: str, multicast_port: int, seconds: float) -> dict:
    """Discover robots that are publishing multicast status packets."""
    sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM, socket.IPPROTO_UDP)
    sock.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
    try:
        sock.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEPORT, 1)
    except OSError:
        pass
    sock.bind(("", multicast_port))
    mreq = struct.pack("=4s4s", socket.inet_aton(multicast_ip), socket.inet_aton("0.0.0.0"))
    sock.setsockopt(socket.IPPROTO_IP, socket.IP_ADD_MEMBERSHIP, mreq)
    sock.settimeout(0.2)

    robots: dict[tuple[str, int], dict] = {}
    end = time.monotonic() + seconds
    while time.monotonic() < end:
        try:
            data, addr = sock.recvfrom(4096)
        except socket.timeout:
            continue
        info = pb.Multicast_Status()
        try:
            info.ParseFromString(data)
        except Exception:
            continue
        team = team_int_to_name(int(info.team))
        if team is None or info.robot_id < 0:
            continue
        key = (team, int(info.robot_id))
        robots[key] = {
            "team": team,
            "id": int(info.robot_id),
            "ip": addr[0],
            "battery": int(info.battery),
            "capacitance": int(info.capacitance),
            "infrared": int(info.infrared),
            "have_imu": bool(info.have_imu),
            "vision_valid": bool(info.vision_valid),
            "last_seen": time.monotonic(),
        }
    sock.close()
    return robots


def choose_robot(pb, multicast_ip: str, multicast_port: int, seconds: float) -> tuple[str, int]:
    while True:
        print(f"Discovering robots from {multicast_ip}:{multicast_port} for {seconds:.1f}s ...")
        robots = discover_robots(pb, multicast_ip, multicast_port, seconds)
        ordered = sorted(robots.values(), key=lambda r: (r["team"], r["id"]))
        if not ordered:
            ans = input("No robot status packets found. Press Enter to rescan, or q to quit: ").strip()
            if ans.lower() == "q":
                raise SystemExit(1)
            continue

        print("\nOnline robots:")
        for idx, r in enumerate(ordered, start=1):
            print(
                f"  {idx:2d}. {r['team']:6s} id={r['id']:2d} "
                f"ip={r['ip']:15s} battery={r['battery']:3d} "
                f"infrared={r['infrared']:4d} imu={str(r['have_imu']):5s} "
                f"vision={str(r['vision_valid']):5s}"
            )
        ans = input("Select number, or press Enter to rescan: ").strip()
        if not ans:
            continue
        try:
            selected = ordered[int(ans) - 1]
        except (ValueError, IndexError):
            print("Invalid selection.\n")
            continue
        if not selected["vision_valid"]:
            print(
                "WARNING: selected robot has vision=False; command curves can still appear, "
                "but vision velocity/angle curves will stay empty until vision sees this robot.",
                flush=True,
            )
        return selected["team"], selected["id"]


def status_thread(state: MonitorState, pb, multicast_ip: str, multicast_port: int) -> None:
    sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM, socket.IPPROTO_UDP)
    sock.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
    try:
        sock.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEPORT, 1)
    except OSError:
        pass
    sock.bind(("", multicast_port))
    mreq = struct.pack("=4s4s", socket.inet_aton(multicast_ip), socket.inet_aton("0.0.0.0"))
    sock.setsockopt(socket.IPPROTO_IP, socket.IP_ADD_MEMBERSHIP, mreq)
    while True:
        data, addr = sock.recvfrom(4096)
        info = pb.Multicast_Status()
        try:
            info.ParseFromString(data)
        except Exception:
            continue
        team = team_int_to_name(int(info.team))
        if team is None or info.robot_id < 0:
            continue
        key = (team, int(info.robot_id))
        state.set_robot(
            key,
            {
                "team": team,
                "id": int(info.robot_id),
                "ip": addr[0],
                "battery": int(info.battery),
                "capacitance": int(info.capacitance),
                "infrared": int(info.infrared),
                "have_imu": bool(info.have_imu),
                "vision_valid": bool(info.vision_valid),
                "last_seen": time.monotonic(),
            },
        )


def command_data_from_cmd(cmd) -> dict | None:
    if not cmd.HasField("cmd_vel"):
        return None
    vel = cmd.cmd_vel
    use_imu = bool(vel.use_imu)
    third = vel.imu_theta if use_imu else vel.velocity_r
    return {
        "t": time.monotonic(),
        "vx": vel.velocity_x,
        "vy": vel.velocity_y,
        "speed": math.hypot(vel.velocity_x, vel.velocity_y),
        "use_imu": use_imu,
        "w": None if use_imu else third / 1000.0,
        "target_angle": normalize_angle(third / 1000.0) if use_imu else None,
    }


def vision_thread(state: MonitorState, pb, port: int) -> None:
    sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    sock.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
    sock.bind(("127.0.0.1", port))
    while True:
        data, _addr = sock.recvfrom(65535)
        frame = pb.Vision_DetectionFrame()
        try:
            frame.ParseFromString(data)
        except Exception:
            continue
        for team, robots in (("blue", frame.robots_blue), ("yellow", frame.robots_yellow)):
            for robot in robots:
                if not robot.valid:
                    continue
                raw_vx = robot.raw_vel_x if robot.HasField("raw_vel_x") else robot.vel_x
                raw_vy = robot.raw_vel_y if robot.HasField("raw_vel_y") else robot.vel_y
                local_vx, local_vy = rotate(raw_vx, raw_vy, -robot.orientation)
                state.set_vision(
                    (team, int(robot.robot_id)),
                    {
                        "t": time.monotonic(),
                        "vx": local_vx,
                        "vy": local_vy,
                        "speed": math.hypot(local_vx, local_vy),
                        "w": robot.raw_rotate_vel
                        if robot.HasField("raw_rotate_vel")
                        else robot.rotate_vel,
                        "filtered_w": robot.rotate_vel,
                        "angle": robot.orientation,
                        "raw_angle": robot.raw_orientation
                        if robot.HasField("raw_orientation")
                        else robot.orientation,
                        "imu_angle": robot.imu_dir if robot.HasField("imu_dir") else robot.orientation,
                        "imu_w": robot.imu_rotate_vel
                        if robot.HasField("imu_rotate_vel")
                        else robot.rotate_vel,
                    },
                )


def command_raw_thread(state: MonitorState, pb) -> None:
    try:
        sock = socket.socket(socket.AF_PACKET, socket.SOCK_RAW, socket.ntohs(0x0003))
    except PermissionError:
        message = (
            "raw command capture needs root/CAP_NET_RAW; run with sudo, "
            "or use --command-mode bind only if you accept the fallback risk"
        )
        state.set_error(message)
        print(f"ERROR: {message}.", file=sys.stderr, flush=True)
        return
    wanted = set(COMMAND_PORTS.values())
    port_to_team = {port: team for team, port in COMMAND_PORTS.items()}
    while True:
        packet, _addr = sock.recvfrom(65535)
        found = find_ipv4_udp_payload(packet, wanted)
        if not found:
            continue
        dst_port, payload = found
        team = port_to_team[dst_port]
        msg = pb.Robots_Command()
        try:
            msg.ParseFromString(payload)
        except Exception:
            continue
        for cmd in msg.command:
            data = command_data_from_cmd(cmd)
            if data is None:
                continue
            state.set_command((team, int(cmd.robot_id)), data)


def command_bind_port_thread(state: MonitorState, pb, team: str) -> None:
    """Fallback. It binds the command port, so raw mode is preferred."""
    port = COMMAND_PORTS[team]
    sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    sock.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
    try:
        sock.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEPORT, 1)
    except OSError:
        pass
    sock.bind(("127.0.0.1", port))
    while True:
        payload, _addr = sock.recvfrom(65535)
        msg = pb.Robots_Command()
        try:
            msg.ParseFromString(payload)
        except Exception:
            continue
        for cmd in msg.command:
            data = command_data_from_cmd(cmd)
            if data is None:
                continue
            state.set_command((team, int(cmd.robot_id)), data)


def command_bind_thread(state: MonitorState, pb) -> None:
    for team in COMMAND_PORTS:
        threading.Thread(target=command_bind_port_thread, args=(state, pb, team), daemon=True).start()
    while True:
        time.sleep(3600)


def run_plot(state: MonitorState, seconds: float, vel_limit: float, acc_limit: float) -> None:
    os.environ.setdefault("MPLCONFIGDIR", "/tmp/matplotlib-robocup-monitor")
    import matplotlib.animation as animation
    import matplotlib.pyplot as plt
    from matplotlib.widgets import Button

    time_origin = {"value": time.monotonic()}
    pause_state = {"paused": False}
    history: dict[str, deque] = {}
    last_speed_sample: dict[str, tuple[float, float] | None] = {"cmd": None, "act": None}

    def clear_history() -> None:
        history.clear()
        last_speed_sample["cmd"] = None
        last_speed_sample["act"] = None
        for key in (
            "t",
            "cmd_speed",
            "act_speed",
            "cmd_accel",
            "act_accel",
            "cmd_vx",
            "act_vx",
            "cmd_vy",
            "act_vy",
            "cmd_angle",
            "act_angle",
            "imu_angle",
            "angle_err",
        ):
            history[key] = deque(maxlen=2500)

    def reset_plot_time() -> None:
        clear_history()
        time_origin["value"] = time.monotonic()

    clear_history()

    fig = plt.figure(figsize=(12, 9))
    list_ax = fig.add_axes([0.02, 0.13, 0.24, 0.78])
    list_ax.set_axis_off()
    fig.suptitle("Robot command vs vision monitor")

    def make_stacked_axes(count: int) -> list:
        left, right = 0.30, 0.98
        bottom, top = 0.08, 0.88
        gap = 0.035
        height = (top - bottom - gap * (count - 1)) / count
        axes_list = []
        shared = None
        for idx in range(count):
            y = top - (idx + 1) * height - idx * gap
            ax = fig.add_axes([left, y, right - left, height], sharex=shared)
            if shared is None:
                shared = ax
            axes_list.append(ax)
        return axes_list

    overview_axes = make_stacked_axes(5)
    velocity_axes = make_stacked_axes(4)
    axes = overview_axes
    all_plot_axes = overview_axes + velocity_axes

    overview_axes[0].set_ylabel("speed\nmm/s")
    overview_axes[1].set_ylabel("accel\nmm/s^2")
    overview_axes[2].set_ylabel("vx local\nmm/s")
    overview_axes[3].set_ylabel("vy local\nmm/s")
    overview_axes[4].set_ylabel("angle\nrad")
    overview_axes[4].set_xlabel("time s")

    velocity_axes[0].set_ylabel("speed\nmm/s")
    velocity_axes[1].set_ylabel("vx local\nmm/s")
    velocity_axes[2].set_ylabel("vy local\nmm/s")
    velocity_axes[3].set_ylabel("imu angle\nrad")
    velocity_axes[3].set_xlabel("time s")

    for ax in all_plot_axes:
        ax.grid(True, alpha=0.25)
    overview_axes[0].set_ylim(0.0, vel_limit)
    overview_axes[1].set_ylim(-acc_limit, acc_limit)
    overview_axes[2].set_ylim(-vel_limit, vel_limit)
    overview_axes[3].set_ylim(-vel_limit, vel_limit)
    overview_axes[4].set_ylim(-math.pi, math.pi)
    velocity_axes[0].set_ylim(0.0, vel_limit)
    velocity_axes[1].set_ylim(-vel_limit, vel_limit)
    velocity_axes[2].set_ylim(-vel_limit, vel_limit)
    velocity_axes[3].set_ylim(-math.pi, math.pi)

    lines = {
        "cmd_speed": overview_axes[0].plot([], [], label="cmd speed sqrt(rx vx, rx vy)")[0],
        "act_speed": overview_axes[0].plot([], [], label="vision speed sqrt(rx vx, rx vy)")[0],
        "cmd_accel": overview_axes[1].plot([], [], label="cmd accel d(speed)/dt")[0],
        "act_accel": overview_axes[1].plot([], [], label="vision accel d(speed)/dt")[0],
        "cmd_vx": overview_axes[2].plot([], [], label="cmd vx")[0],
        "act_vx": overview_axes[2].plot([], [], label="vision vx")[0],
        "cmd_vy": overview_axes[3].plot([], [], label="cmd vy")[0],
        "act_vy": overview_axes[3].plot([], [], label="vision vy")[0],
        "cmd_angle": overview_axes[4].plot([], [], label="target angle if IMU")[0],
        "act_angle": overview_axes[4].plot([], [], label="vision angle")[0],
        "imu_angle": overview_axes[4].plot([], [], label="imu angle if IMU_RX=1", alpha=0.7)[0],
        "angle_err": overview_axes[4].plot([], [], label="angle error if IMU_RX=1", alpha=0.7)[0],
        "tab_cmd_speed": velocity_axes[0].plot([], [], label="cmd speed")[0],
        "tab_act_speed": velocity_axes[0].plot([], [], label="vision speed")[0],
        "tab_cmd_vx": velocity_axes[1].plot([], [], label="cmd vx")[0],
        "tab_act_vx": velocity_axes[1].plot([], [], label="vision vx")[0],
        "tab_cmd_vy": velocity_axes[2].plot([], [], label="cmd vy")[0],
        "tab_act_vy": velocity_axes[2].plot([], [], label="vision vy")[0],
        "tab_cmd_imu_angle": velocity_axes[3].plot([], [], label="cmd imu angle")[0],
        "tab_act_imu_angle": velocity_axes[3].plot([], [], label="vision imu angle")[0],
    }
    for ax in all_plot_axes:
        ax.legend(loc="upper left")

    active_tab = {"name": "overview"}
    tab_buttons = {
        "overview": Button(fig.add_axes([0.30, 0.905, 0.115, 0.035]), "Overview"),
        "velocity": Button(fig.add_axes([0.425, 0.905, 0.145, 0.035]), "Velocity / IMU"),
    }

    def set_tab(name: str) -> None:
        active_tab["name"] = name
        for ax in overview_axes:
            ax.set_visible(name == "overview")
        for ax in velocity_axes:
            ax.set_visible(name == "velocity")
        for tab_name, button in tab_buttons.items():
            is_active = name == tab_name
            button.color = "0.85" if is_active else "0.95"
            button.hovercolor = "0.80" if is_active else "0.90"
            button.ax.set_facecolor(button.color)
        fig.canvas.draw_idle()

    tab_buttons["overview"].on_clicked(lambda _event: set_tab("overview"))
    tab_buttons["velocity"].on_clicked(lambda _event: set_tab("velocity"))
    set_tab("overview")

    status_text = fig.text(0.01, 0.01, "waiting for data", fontsize=9)
    displayed_rows: list[tuple[float, float, tuple[str, int]]] = []
    last_version = {"value": -1}

    def online_rows(snapshot: dict) -> list[dict]:
        now = time.monotonic()
        selected = snapshot["selected"]
        rows = []
        for key, robot in snapshot["robots"].items():
            age = now - robot["last_seen"]
            if age <= OFFLINE_AFTER or key == selected:
                row = dict(robot)
                row["key"] = key
                row["age"] = age
                row["online"] = age <= OFFLINE_AFTER
                rows.append(row)
        return sorted(rows, key=lambda r: (0 if r["online"] else 1, r["team"], r["id"]))

    def draw_robot_list(snapshot: dict) -> None:
        displayed_rows.clear()
        list_ax.clear()
        list_ax.set_axis_off()
        list_ax.set_xlim(0.0, 1.0)
        list_ax.set_ylim(0.0, 1.0)
        selected = snapshot["selected"]
        list_ax.text(0.0, 0.98, "Online robots", va="top", fontsize=11, fontweight="bold")
        list_ax.text(0.0, 0.935, "click a row to monitor", va="top", fontsize=8, color="0.35")
        list_ax.text(0.0, 0.905, "Space: pause / clear+resume", va="top", fontsize=8, color="0.35")
        rows = online_rows(snapshot)
        if not rows:
            list_ax.text(0.0, 0.84, "No status packets", va="top", fontsize=9, color="0.45")
            return
        for idx, robot in enumerate(rows[:12]):
            y_top = 0.845 - idx * 0.067
            y_bottom = y_top - 0.055
            key = robot["key"]
            selected_mark = "*" if key == selected else " "
            state_text = "ON" if robot["online"] else "OFFLINE"
            vision_text = "V" if robot["vision_valid"] else "noV"
            imu_text = "IMU_RX=1" if robot["have_imu"] else "IMU_RX=0"
            color = "tab:green" if robot["online"] else "tab:red"
            if key == selected:
                list_ax.add_patch(
                    plt.Rectangle((0.0, y_bottom), 1.0, y_top - y_bottom, color="0.90", zorder=-1)
                )
            label = (
                f"{selected_mark} {robot['team'][:1].upper()}{robot['id']:02d} "
                f"{state_text} {vision_text} {imu_text}"
            )
            detail = f"ip={robot['ip']} batt={robot['battery']} age={robot['age']:.1f}s"
            list_ax.text(0.02, y_top - 0.006, label, va="top", fontsize=9, color=color)
            list_ax.text(0.02, y_top - 0.032, detail, va="top", fontsize=7, color="0.35")
            displayed_rows.append((y_bottom, y_top, key))

    def on_click(event) -> None:
        if event.inaxes != list_ax or event.ydata is None:
            return
        for y_bottom, y_top, key in displayed_rows:
            if y_bottom <= event.ydata <= y_top:
                state.select(*key)
                reset_plot_time()
                pause_state["paused"] = False
                print(f"Monitoring {key[0]} robot {key[1]}", flush=True)
                break

    def on_key(event) -> None:
        if event.key not in (" ", "space"):
            return
        if not pause_state["paused"]:
            pause_state["paused"] = True
            status_text.set_text("PAUSED - press Space again to clear and resume from now")
            print("Monitor paused. Press Space again to clear and resume.", flush=True)
            return
        pause_state["paused"] = False
        reset_plot_time()
        status_text.set_text("Cleared - resumed from current time")
        print("Monitor cleared and resumed from current time.", flush=True)

    def append_accel(kind: str, t_sample: float, speed: float | None) -> None:
        key = f"{kind}_accel"
        if speed is None or not math.isfinite(speed):
            history[key].append(float("nan"))
            last_speed_sample[kind] = None
            return
        previous = last_speed_sample[kind]
        if previous is None:
            history[key].append(float("nan"))
        else:
            prev_t, prev_speed = previous
            dt = t_sample - prev_t
            if dt <= 1e-6:
                history[key].append(float("nan"))
            else:
                history[key].append((speed - prev_speed) / dt)
        last_speed_sample[kind] = (t_sample, speed)

    fig.canvas.mpl_connect("button_press_event", on_click)
    fig.canvas.mpl_connect("key_press_event", on_key)

    def append_sample() -> None:
        snapshot = state.snapshot()
        if snapshot["selection_version"] != last_version["value"]:
            reset_plot_time()
            last_version["value"] = snapshot["selection_version"]
        selected = snapshot["selected"]
        command = snapshot["command"]
        vision = snapshot["vision"]
        error = snapshot["error"]
        selected_robot = snapshot["selected_robot"]
        now_abs = time.monotonic()
        imu_available = (
            selected_robot is not None
            and bool(selected_robot["have_imu"])
            and now_abs - selected_robot["last_seen"] <= OFFLINE_AFTER
        )

        draw_robot_list(snapshot)
        if selected is None:
            status_text.set_text("Select an online robot from the left list")
            return
        now = time.monotonic() - time_origin["value"]
        history["t"].append(now)
        command_fresh = command is not None and now_abs - command["t"] <= DATA_STALE_AFTER
        vision_fresh = vision is not None and now_abs - vision["t"] <= DATA_STALE_AFTER

        if not vision_fresh:
            history["act_speed"].append(float("nan"))
            append_accel("act", now, None)
            history["act_vx"].append(float("nan"))
            history["act_vy"].append(float("nan"))
            history["act_angle"].append(float("nan"))
            history["imu_angle"].append(float("nan"))
        else:
            history["act_speed"].append(vision["speed"])
            append_accel("act", now, vision["speed"])
            history["act_vx"].append(vision["vx"])
            history["act_vy"].append(vision["vy"])
            history["act_angle"].append(vision["angle"])
            history["imu_angle"].append(vision["imu_angle"] if imu_available else float("nan"))

        if not command_fresh:
            history["cmd_speed"].append(float("nan"))
            append_accel("cmd", now, None)
            history["cmd_vx"].append(float("nan"))
            history["cmd_vy"].append(float("nan"))
            history["cmd_angle"].append(float("nan"))
            history["angle_err"].append(float("nan"))
        else:
            history["cmd_speed"].append(command["speed"])
            append_accel("cmd", now, command["speed"])
            history["cmd_vx"].append(command["vx"])
            history["cmd_vy"].append(command["vy"])
            history["cmd_angle"].append(
                command["target_angle"] if command["target_angle"] is not None else float("nan")
            )
            history["angle_err"].append(
                normalize_angle(command["target_angle"] - vision["imu_angle"])
                if command["target_angle"] is not None and vision_fresh and imu_available
                else float("nan")
            )

        ages = []
        if selected_robot is None:
            ages.append(f"selected: {selected[0]} {selected[1]} has no status packet yet")
        else:
            status_age = now_abs - selected_robot["last_seen"]
            if status_age > OFFLINE_AFTER:
                ages.append(f"OFFLINE: no status packet for {status_age:.1f}s")
            else:
                ages.append(
                    f"selected: {selected[0]} {selected[1]} "
                    f"vision={selected_robot['vision_valid']} "
                    f"imu_available={selected_robot['have_imu']} "
                    f"status={status_age:.2f}s ago"
                )
        if command is None:
            ages.append("cmd: waiting")
        else:
            ages.append(f"cmd: {now_abs - command['t']:.2f}s ago")
        if vision is None:
            ages.append("vision: waiting")
        else:
            ages.append(f"vision: {now_abs - vision['t']:.2f}s ago")
        if error:
            ages.append(f"ERROR: {error}")
        status_text.set_text(" | ".join(ages))

    def update(_frame):
        if pause_state["paused"]:
            draw_robot_list(state.snapshot())
            status_text.set_text("PAUSED - press Space again to clear and resume from now")
        else:
            append_sample()
        t = list(history["t"])
        line_sources = {
            "cmd_speed": "cmd_speed",
            "act_speed": "act_speed",
            "cmd_accel": "cmd_accel",
            "act_accel": "act_accel",
            "cmd_vx": "cmd_vx",
            "act_vx": "act_vx",
            "cmd_vy": "cmd_vy",
            "act_vy": "act_vy",
            "cmd_angle": "cmd_angle",
            "act_angle": "act_angle",
            "imu_angle": "imu_angle",
            "angle_err": "angle_err",
            "tab_cmd_speed": "cmd_speed",
            "tab_act_speed": "act_speed",
            "tab_cmd_vx": "cmd_vx",
            "tab_act_vx": "act_vx",
            "tab_cmd_vy": "cmd_vy",
            "tab_act_vy": "act_vy",
            "tab_cmd_imu_angle": "cmd_angle",
            "tab_act_imu_angle": "imu_angle",
        }
        for key, line in lines.items():
            line.set_data(t, list(history[line_sources[key]]))
        xmin = max(0.0, (t[-1] if t else 0.0) - seconds)
        xmax = max(seconds, t[-1] if t else seconds)
        for ax in all_plot_axes:
            ax.set_xlim(xmin, xmax)
        return list(lines.values())

    anim = animation.FuncAnimation(fig, update, interval=50, blit=False, cache_frame_data=False)
    fig._robot_monitor_animation = anim
    plt.show()


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--team", choices=("blue", "yellow"), help="Initial team to monitor")
    parser.add_argument("--id", type=int, help="Initial robot id to monitor")
    parser.add_argument("--vision-port", type=int, default=VISION_PORT)
    parser.add_argument("--window", type=float, default=10.0, help="Visible plot window in seconds")
    parser.add_argument("--vel-limit", type=float, default=7000.0, help="Fixed speed/vx/vy y-axis limit in mm/s")
    parser.add_argument(
        "--acc-limit",
        type=float,
        default=20000.0,
        help="Fixed acceleration y-axis limit in mm/s^2",
    )
    parser.add_argument("--w-limit", type=float, default=15.0, help=argparse.SUPPRESS)
    parser.add_argument("--mc-addr", default=MC_ADDR, help="Robot status multicast address")
    parser.add_argument("--mc-port", type=int, default=MC_PORT, help="Robot status multicast port")
    parser.add_argument(
        "--command-mode",
        choices=("raw", "bind"),
        default="raw",
        help="raw is passive and preferred; bind is a fallback that binds 50011/50012",
    )
    args = parser.parse_args()

    vision_pb, cmd_pb = compile_protos()
    if (args.team is None) != (args.id is None):
        parser.error("--team and --id must be provided together")

    state = MonitorState()
    if args.team is not None and args.id is not None:
        state.select(args.team, args.id)
    threading.Thread(target=status_thread, args=(state, cmd_pb, args.mc_addr, args.mc_port), daemon=True).start()
    threading.Thread(target=vision_thread, args=(state, vision_pb, args.vision_port), daemon=True).start()
    cmd_target = command_raw_thread if args.command_mode == "raw" else command_bind_thread
    threading.Thread(target=cmd_target, args=(state, cmd_pb), daemon=True).start()
    print(
        f"Robot monitor started: vision UDP {args.vision_port}, status {args.mc_addr}:{args.mc_port}, "
        f"command {args.command_mode}. Click a robot row in the plot window to monitor it."
    )
    run_plot(state, args.window, args.vel_limit, args.acc_limit)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
