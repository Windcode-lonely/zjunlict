#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
球模型评估脚本 - TEST模式版本（修复版）
用于对比实际球速衰减曲线与C++球模型的预测曲线
读取TEST模式生成的数据文件进行实时评估

修复点：
1. 保持文件读取逻辑不变
2. 修复预测曲线绘制逻辑，避免与真实曲线错位
3. 修复时间步长问题：优先读取参数中的 dt/frame_rate，否则默认 dt=0.033
4. 转折点改为线性插值求交点，而不是仅取最近采样点
5. 用连续时间分段模型生成预测曲线，再在真实采样时刻取值
"""

import os
import sys
import numpy as np
import matplotlib.pyplot as plt
from matplotlib import rcParams

# 设置中文字体支持
rcParams['font.sans-serif'] = ['DejaVu Sans']
rcParams['axes.unicode_minus'] = False


def read_test_result():
    """读取TEST模式生成的数据文件（保持原读取逻辑不变）"""
    filename = "ball_test_result_SIM.txt" if os.path.exists("ball_test_result_SIM.txt") else "ball_test_result.txt"

    if not os.path.exists(filename):
        print(f"Error: {filename} not found")
        return None, None

    with open(filename, 'r') as f:
        lines = f.readlines()

    if len(lines) < 2:
        print("Error: Invalid file format. Expected at least 2 lines.")
        return None, None

    try:
        # 第一行：参数
        param_line = lines[0].strip()
        params = {}
        for param in param_line.split(';'):
            if '=' in param:
                key, val = param.split('=')
                params[key.strip()] = float(val.strip())

        # 第二行：测试数据
        data_line = lines[1].strip()
        parts = data_line.split(',', 1)
        initial_vel = int(parts[0])

        if len(parts) < 2:
            print("Error: No velocity sequence data found")
            return None, None

        vel_str = parts[1]
        vel_sequence = [float(v.strip()) for v in vel_str.split(',') if v.strip()]

        if len(vel_sequence) == 0 or initial_vel == 0:
            print("Error: Invalid velocity data")
            return None, None

        curve_data = {
            'initial_vel': initial_vel,
            'vel_sequence': vel_sequence,
            'params': params
        }

        return curve_data, params

    except Exception as e:
        print(f"Error parsing file: {e}")
        return None, None


def get_time_config(params):
    """
    获取时间配置。
    优先级：
    1. frame_rate
    2. dt
    3. timestep
    4. 默认 dt=0.033（与前面球速分析脚本一致）
    """
    if 'frame_rate' in params and params['frame_rate'] > 0:
        frame_rate = float(params['frame_rate'])
        dt = 1.0 / frame_rate
        return dt, frame_rate

    for key in ['dt', 'time_step', 'timestep', 'frame_dt']:
        if key in params and params[key] > 0:
            dt = float(params[key])
            frame_rate = 1.0 / dt
            return dt, frame_rate

    # 默认使用约 30Hz
    dt = 0.033
    frame_rate = 1.0 / dt
    return dt, frame_rate


def get_transition_velocity(initial_vel, params):
    """计算模型给定的转折速度"""
    trans_slope = params.get('trans_slope', 0.72)
    trans_bias = params.get('trans_bias', -236.2)

    v_transition = trans_slope * initial_vel + trans_bias
    v_transition = max(v_transition, 100.0)
    return float(v_transition)


def find_transition_point(actual_vel, initial_vel, params, dt=0.033):
    """
    找到真实曲线中的转折点（修复版）
    1. 计算转折速度 v_transition = trans_slope * initial_vel + trans_bias
    2. 在真实曲线上寻找首次穿过该速度的位置
    3. 使用线性插值估计更准确的转折时刻

    返回:
        transition_idx: 对应采样索引（靠后的那个点）
        transition_time: 插值得到的连续时间
        transition_vel: 理论转折速度
        actual_vel_at_transition: 插值得到的真实曲线转折点速度（应接近 transition_vel）
    """
    v_transition = get_transition_velocity(initial_vel, params)

    actual_vel_array = np.asarray(actual_vel, dtype=float)
    t_array = np.arange(len(actual_vel_array)) * dt
    diff = actual_vel_array - v_transition

    cross_idx = None
    for i in range(1, len(actual_vel_array)):
        if diff[i - 1] >= 0 and diff[i] <= 0:
            cross_idx = i
            break

    # 如果没有明确穿过，就退化到最接近点
    if cross_idx is None:
        cross_idx = int(np.argmin(np.abs(diff)))
        transition_time = t_array[cross_idx]
        actual_vel_at_transition = actual_vel_array[cross_idx]
        return cross_idx, float(transition_time), float(v_transition), float(actual_vel_at_transition)

    i0 = cross_idx - 1
    i1 = cross_idx
    d0 = diff[i0]
    d1 = diff[i1]

    if abs(d1 - d0) < 1e-12:
        alpha = 1.0
    else:
        alpha = -d0 / (d1 - d0)
        alpha = np.clip(alpha, 0.0, 1.0)

    transition_time = t_array[i0] + alpha * (t_array[i1] - t_array[i0])
    actual_vel_at_transition = actual_vel_array[i0] + alpha * (actual_vel_array[i1] - actual_vel_array[i0])

    return cross_idx, float(transition_time), float(v_transition), float(actual_vel_at_transition)


def generate_model_segments(actual_vel, initial_vel, params, dt=0.033):
    """
    基于转折点生成模型分段线性预测曲线（修复版）

    模型定义：
        当 t <= t_transition:
            v(t) = v_transition + acc1 * (t_transition - t)
        当 t >= t_transition:
            v(t) = v_transition - acc2 * (t - t_transition)

    再在真实采样时刻上取值。
    """
    acc1 = params.get('acc1', 1200.0)   # 第一段减速度（更大）
    acc2 = params.get('acc2', 160.0)    # 第二段减速度（更小）

    actual_vel_array = np.asarray(actual_vel, dtype=float)
    t_array = np.arange(len(actual_vel_array)) * dt

    transition_idx, transition_time, v_transition, _ = find_transition_point(
        actual_vel_array, initial_vel, params, dt=dt
    )

    model_vel = np.zeros_like(actual_vel_array, dtype=float)

    for i, t in enumerate(t_array):
        if t <= transition_time:
            vel = v_transition + acc1 * (transition_time - t)
        else:
            vel = v_transition - acc2 * (t - transition_time)

        model_vel[i] = max(0.0, vel)

    return model_vel, transition_idx, transition_time, v_transition


def evaluate_and_plot(curve_data, params):
    """评估模型并绘制对比图"""
    if not curve_data:
        print("No curve data found")
        return

    initial_vel = curve_data['initial_vel']
    actual_vel = np.asarray(curve_data['vel_sequence'], dtype=float)

    dt, frame_rate = get_time_config(params)

    print(f"\n{'='*60}")
    print("Ball Model Evaluation - TEST Mode")
    print(f"{'='*60}")
    print(f"Initial Velocity: {initial_vel} mm/s")
    print(f"Actual curve points: {len(actual_vel)}")
    print(f"Time step dt: {dt:.6f} s")
    print(f"Frame rate: {frame_rate:.3f} Hz")

    print("\nModel Parameters:")
    for key, val in sorted(params.items()):
        print(f"  {key}: {val}")

    acc1 = params.get('acc1', 1200.0)
    acc2 = params.get('acc2', 160.0)

    # 生成模型曲线（修复版）
    model_vel, transition_idx, transition_time, v_transition = generate_model_segments(
        actual_vel, initial_vel, params, dt=dt
    )

    # 重新取真实曲线上的插值转折信息
    _, transition_time_exact, _, actual_transition_vel = find_transition_point(
        actual_vel, initial_vel, params, dt=dt
    )

    print("\nTransition Point Analysis:")
    print(f"  Transition Velocity (model): {v_transition:.2f} mm/s")
    print(f"  Transition Index:            {transition_idx} frames")
    print(f"  Transition Time:             {transition_time_exact:.4f} s")
    print(f"  Actual velocity at crossing: {actual_transition_vel:.2f} mm/s")

    # 创建时间轴
    time_array = np.arange(len(actual_vel)) * dt

    # 创建对比图
    fig, axes = plt.subplots(2, 1, figsize=(12, 8))

    # ===== 第一幅图：速度衰减对比 =====
    ax1 = axes[0]
    ax1.plot(
        time_array, actual_vel,
        'b-', linewidth=2.5, label='Actual Curve',
        marker='o', markersize=3, alpha=0.8
    )
    ax1.plot(
        time_array, model_vel,
        'r-', linewidth=2.5, label='Predicted Curve (Piecewise Linear)',
        marker='s', markersize=2, alpha=0.8
    )

    # 标注转折点
    ax1.axvline(
        x=transition_time_exact, color='orange',
        linestyle=':', linewidth=2, alpha=0.8,
        label='Transition Time'
    )
    ax1.plot(
        transition_time_exact, v_transition,
        'go', markersize=10, markeredgewidth=2,
        markerfacecolor='none',
        label=f'Transition Vel: {v_transition:.0f} mm/s'
    )

    ax1.set_xlabel('Time (s)', fontsize=12, fontweight='bold')
    ax1.set_ylabel('Ball Velocity (mm/s)', fontsize=12, fontweight='bold')
    ax1.set_title(
        f'Ball Speed Decay: Actual Curve vs Predicted Curve (Initial Velocity: {initial_vel} mm/s)',
        fontsize=14, fontweight='bold'
    )
    ax1.legend(fontsize=10, loc='upper right', framealpha=0.9)
    ax1.grid(True, alpha=0.3, linestyle='--')
    ax1.set_xlim(0, time_array[-1] if len(time_array) > 1 else 1.0)
    ax1.set_ylim(0, max(np.max(actual_vel), np.max(model_vel), initial_vel) * 1.1)

    # ===== 第二幅图：误差分析 =====
    ax2 = axes[1]
    error = actual_vel - model_vel
    ax2.plot(
        time_array, error,
        'g-', linewidth=2.2, label='Error (Actual - Predicted)',
        marker='d', markersize=2
    )
    ax2.axhline(y=0, color='k', linestyle='--', linewidth=1, alpha=0.5)
    ax2.axvline(x=transition_time_exact, color='orange', linestyle=':', linewidth=2, alpha=0.8)
    ax2.fill_between(time_array, error, alpha=0.25, color='green')

    ax2.set_xlabel('Time (s)', fontsize=12, fontweight='bold')
    ax2.set_ylabel('Error (mm/s)', fontsize=12, fontweight='bold')
    ax2.set_title('Prediction Error Analysis', fontsize=14, fontweight='bold')
    ax2.legend(fontsize=11, loc='upper right', framealpha=0.9)
    ax2.grid(True, alpha=0.3, linestyle='--')
    ax2.set_xlim(0, time_array[-1] if len(time_array) > 1 else 1.0)

    # ===== 统计指标 =====
    rmse = np.sqrt(np.mean(error ** 2))
    mae = np.mean(np.abs(error))
    max_error = np.max(np.abs(error))

    mean_actual = np.mean(np.abs(actual_vel))
    accuracy = max(0.0, 100.0 * (1.0 - mae / mean_actual)) if mean_actual > 0 else 0.0

    stats_text = (
        f'RMSE: {rmse:.2f} mm/s\n'
        f'MAE: {mae:.2f} mm/s\n'
        f'Max Error: {max_error:.2f} mm/s\n'
        f'Accuracy: {accuracy:.1f}%\n'
        f'dt: {dt:.4f} s\n'
        f'acc1: {acc1:.0f} mm/s²\n'
        f'acc2: {acc2:.0f} mm/s²'
    )
    ax2.text(
        0.98, 0.97, stats_text,
        transform=ax2.transAxes,
        fontsize=9, verticalalignment='top', horizontalalignment='right',
        bbox=dict(boxstyle='round', facecolor='wheat', alpha=0.9, edgecolor='orange', linewidth=2)
    )

    plt.tight_layout()

    # 打印统计信息
    print(f"\n{'='*60}")
    print("Error Statistics:")
    print(f"{'='*60}")
    print(f"  RMSE (Root Mean Square Error): {rmse:.2f} mm/s")
    print(f"  MAE  (Mean Absolute Error):    {mae:.2f} mm/s")
    print(f"  Max Error:                     {max_error:.2f} mm/s")
    print(f"\nModel Accuracy: {accuracy:.1f}%")
    print(f"Total Time: {time_array[-1]:.2f} s")
    print(f"{'='*60}\n")

    try:
        plt.show()
    except Exception:
        pass


def main():
    print("\n" + "=" * 60)
    print("Ball Model Evaluation Tool - TEST Mode")
    print("=" * 60)

    curve_data, params = read_test_result()

    if curve_data and params:
        print("Successfully loaded test data")
        evaluate_and_plot(curve_data, params)
    else:
        print("Failed to load test data. Please run TEST mode first.")
        sys.exit(1)


if __name__ == "__main__":
    main()