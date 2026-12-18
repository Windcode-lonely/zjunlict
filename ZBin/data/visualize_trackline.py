#!/usr/bin/env python3
"""
trackLine_vel_real 数据可视化脚本 (仿 drawgo2pos 风格)
数据格式（每5行为一组）：
  Line 0: 时间戳 (ms UTC)
  Line 1: comX realX     (沿目标线方向的指令速度 vs 实际速度)
  Line 2: comY realY     (垂直于目标线方向的指令速度 vs 实际速度)
  Line 3: comw realw     (指令角速度 vs 实际角速度)
  Line 4: distX distY distW  (沿目标线距离, 垂直偏差, 角度偏差)
"""

import matplotlib.pyplot as plt
import numpy as np
import os
import scipy.signal as savgol_filter
import math


def add_legend_toggle(ax):
    """为图例添加点击切换曲线显隐的功能"""
    leg = ax.get_legend()
    if leg is None:
        return
    lines_map = {}
    for leg_line, orig_line in zip(leg.get_lines(), ax.get_lines()):
        leg_line.set_picker(True)
        leg_line.set_pickradius(5)
        lines_map[leg_line] = orig_line

    def on_pick(event):
        leg_line = event.artist
        if leg_line not in lines_map:
            return
        orig_line = lines_map[leg_line]
        visible = not orig_line.get_visible()
        orig_line.set_visible(visible)
        leg_line.set_alpha(1.0 if visible else 0.2)
        ax.figure.canvas.draw()

    ax.figure.canvas.mpl_connect('pick_event', on_pick)


def smooth_signal(values, window_length=11, polyorder=3):
    if len(values) <= polyorder:
        return values
    window_length = min(window_length, len(values))
    if window_length % 2 == 0:
        window_length -= 1
    if window_length <= polyorder:
        return values
    return savgol_filter.savgol_filter(values, window_length, polyorder)


def calculate_acceleration_delay(t, cmd_acc, real_acc, threshold=100):
    """
    计算加速延迟：从命令加速度变化到实际加速度达到变化的时间差。
    """
    delays = []
    for i in range(1, len(cmd_acc)):
        if abs(cmd_acc[i] - cmd_acc[i - 1]) > threshold and abs(cmd_acc[i-1]) < 100:
            cmd_time = t[i]
            for j in range(i, len(real_acc)):
                if abs(real_acc[j] - real_acc[j - 1]) > threshold and abs(real_acc[j-1]) < 100:
                    real_time = t[j]
                    delays.append(float(real_time - cmd_time))
                    break
    return delays


def analyze_motion(file_path):
    if not os.path.exists(file_path):
        print(f"Error: File {file_path} not found.")
        return

    timestamps = []
    com_vx, real_vx = [], []
    com_vy, real_vy = [], []
    com_w, real_w = [], []
    dist_x, dist_y, dist_w = [], [], []

    with open(file_path, 'r') as f:
        lines = f.readlines()
        for i in range(0, len(lines) - 4, 5):
            try:
                t = float(lines[i].strip())
                cx, rx = map(float, lines[i+1].split())
                cy, ry = map(float, lines[i+2].split())
                cw, rw = map(float, lines[i+3].split())
                parts = lines[i+4].split()
                dx, dy, dw = map(float, parts[:3])

                timestamps.append(t)
                com_vx.append(cx)
                real_vx.append(rx)
                com_vy.append(cy)
                real_vy.append(ry)
                com_w.append(cw)
                real_w.append(rw)
                dist_x.append(dx)
                dist_y.append(dy)
                dist_w.append(dw)
            except (ValueError, IndexError):
                continue

    t = np.array(timestamps) / 1000.0
    if len(timestamps) == 0:
        print("Error: No valid data found in the file.")
        return
    t -= t[0]

    rvx, rvy = np.array(real_vx), np.array(real_vy)
    cvx, cvy = np.array(com_vx), np.array(com_vy)
    rvw = np.array(real_w)
    cvw = np.array(com_w)
    # 合成速度模长
    cv = np.sqrt(cvx**2 + cvy**2)
    rv = np.sqrt(rvx**2 + rvy**2)

    # 计算实时加速度 (dv/dt)
    dt = np.diff(t)
    dt[dt == 0] = 0.02

    acc_x = np.diff(rvx) / dt
    acc_y = np.diff(rvy) / dt
    acc_cx = np.diff(cvx) / dt
    acc_cy = np.diff(cvy) / dt
    acc_cx_smooth = smooth_signal(acc_cx)
    acc_cy_smooth = smooth_signal(acc_cy)
    acc_x_smooth = smooth_signal(acc_x)
    acc_y_smooth = smooth_signal(acc_y)

    # 计算加速度滞后时间
    lag_x = calculate_acceleration_delay(t[1:], acc_cx_smooth, acc_x_smooth)
    lag_y = calculate_acceleration_delay(t[1:], acc_cy_smooth, acc_y_smooth)
    print("Acceleration Lag X (s):", lag_x)
    print("Acceleration Lag Y (s):", lag_y)
    if lag_x:
        print(f"  Mean lag X: {np.mean(lag_x)*1000:.1f} ms")
    if lag_y:
        print(f"  Mean lag Y: {np.mean(lag_y)*1000:.1f} ms")

    # ===== 4 子图布局 =====
    fig, axs = plt.subplots(4, 1, figsize=(12, 14), sharex=True)

    # 图 1: 速度对比 (Vx, Vy, V 模长)
    axs[0].plot(t, cvx, 'r--', label='Cmd Vx (along line)', alpha=0.5)
    axs[0].plot(t, rvx, 'r-', label='Real Vx')
    axs[0].plot(t, cvy, 'b--', label='Cmd Vy (perpendicular)', alpha=0.5)
    axs[0].plot(t, rvy, 'b-', label='Real Vy')
    axs[0].plot(t, cv, 'm--', label='Cmd |V|', alpha=0.5)
    axs[0].plot(t, rv, 'm-', label='Real |V|')
    axs[0].set_ylabel('Velocity (mm/s)')
    axs[0].set_title('Velocity Response')
    axs[0].legend(loc='upper right', fontsize='small', ncol=3)
    axs[0].grid(True)
    add_legend_toggle(axs[0])

    # 图 2: 实时加速度（平滑后）
    axs[1].plot(t[1:], acc_x_smooth, 'r-', label='Acc X (real)')
    axs[1].plot(t[1:], acc_y_smooth, 'b-', label='Acc Y (real)')
    axs[1].plot(t[1:], acc_cx_smooth, 'm--', label='Cmd Acc X', alpha=0.5)
    axs[1].plot(t[1:], acc_cy_smooth, 'c--', label='Cmd Acc Y', alpha=0.5)
    axs[1].set_ylabel('Acceleration (mm/s^2)')
    axs[1].set_title('Real-time Acceleration (Smoothed)')
    axs[1].legend(loc='upper right', fontsize='small')
    axs[1].grid(True)
    add_legend_toggle(axs[1])

    # 图 3: 距离与角度偏差
    dist_abs = np.sqrt(np.array(dist_x)**2 + np.array(dist_y)**2)
    axs[2].plot(t, dist_abs, 'g-', label='|Dist| to Target')
    axs[2].plot(t, dist_x, 'b--', label='distX (along line)', alpha=0.5)
    axs[2].plot(t, np.abs(dist_y), 'orange', linestyle='--', label='|distY| (cross)', alpha=0.5)
    axs[2].set_ylabel('Distance (mm)')
    axs[2].set_title('Distance to Target')
    axs[2].legend(loc='upper right', fontsize='small')
    axs[2].grid(True)
    add_legend_toggle(axs[2])

    # 图 4: 角速度对比 + 角度偏差（双Y轴）
    axs[3].plot(t, cvw, 'm--', label='Cmd w', alpha=0.5)
    axs[3].plot(t, rvw, 'm-', label='Real w')
    ax_twin = axs[3].twinx()
    ax_twin.plot(t, np.degrees(dist_w), 'orange', linestyle=':', alpha=0.6, label='Angular Err (deg)')
    ax_twin.set_ylabel('Angular Error (deg)')
    ax_twin.legend(loc='lower right', fontsize='small')
    add_legend_toggle(ax_twin)
    axs[3].set_ylabel('Angular Velocity (rad/s)')
    axs[3].set_xlabel('Time (s)')
    axs[3].set_title('Rotational Velocity & Angular Error')
    axs[3].legend(loc='upper right', fontsize='small')
    axs[3].grid(True)
    add_legend_toggle(axs[3])

    plt.tight_layout()
    out_path = os.path.join(os.path.dirname(file_path), 'trackline_analysis.png')
    plt.savefig(out_path, dpi=150)
    print(f"Saved: {out_path}")
    plt.show()  # uncomment to show interactively


if __name__ == "__main__":
    analyze_motion("/home/zjunlict/桌面/2026kun2/Kun2/ZBin/trackLine_vel_real")
