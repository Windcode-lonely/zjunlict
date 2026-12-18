#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
4.16, mly
球速衰减曲线分析工具
用于读取多条球速衰减曲线数据，绘制对比分析图表
便于直观观察和拟合球运动模型参数
"""

import matplotlib.pyplot as plt
import matplotlib as mpl
from matplotlib.widgets import Slider
import numpy as np
from pathlib import Path

# 设置中文字体
mpl.rcParams['font.sans-serif'] = ['DejaVu Sans', 'SimHei', 'Arial Unicode MS']
mpl.rcParams['axes.unicode_minus'] = False

# 数据文件路径
SIM_LOG_FILE = './ballDecayLog_SIM.txt'
REAL_LOG_FILE = './ballDecayLog.txt'
SIM_CURVES_FILE = './ballCurves_SIM.lua'
REAL_CURVES_FILE = './ballCurves.lua'


class BallSpeedAnalyzer:
    def __init__(self, log_file):
        self.log_file = log_file
        self.curves = []
        self.default_dt = 1.0 / 70.0
        self.read_data()

    @staticmethod
    def _split_series(series_str):
        if not series_str:
            return []
        return [float(v) for v in series_str.split('|') if v]

    @staticmethod
    def _trim_curve(vel_sequence, x_sequence=None, y_sequence=None, start_threshold=80.0, stop_threshold=100.0):
        vel = list(vel_sequence)
        xs = list(x_sequence) if x_sequence is not None else None
        ys = list(y_sequence) if y_sequence is not None else None

        if not vel:
            return [], xs, ys

        start_idx = 0
        while start_idx < len(vel) and vel[start_idx] <= start_threshold:
            start_idx += 1

        end_idx = len(vel) - 1
        while end_idx >= start_idx and vel[end_idx] <= stop_threshold:
            end_idx -= 1

        if end_idx < start_idx:
            return [], [], []

        vel = vel[start_idx:end_idx + 1]
        if xs is not None:
            xs = xs[start_idx:end_idx + 1]
        if ys is not None:
            ys = ys[start_idx:end_idx + 1]
        return vel, xs, ys

    def read_data(self):
        """从日志文件读取数据"""
        if not Path(self.log_file).exists():
            print(f"⚠ 文件不存在: {self.log_file}")
            return False

        try:
            with open(self.log_file, 'r') as f:
                for line in f:
                    line = line.strip()
                    if not line or line.startswith('#'):
                        continue

                    parts = line.split('\t')
                    if len(parts) < 5:
                        continue

                    try:
                        initial_vel = int(parts[0])
                        frame_count = int(parts[1])
                        sliding = float(parts[2])
                        rolling = float(parts[3])
                        frame_rate = 70.0
                        vel_str = parts[4]
                        x_sequence = None
                        y_sequence = None

                        if len(parts) >= 8:
                            frame_rate = float(parts[4])
                            vel_str = parts[5]
                            x_sequence = self._split_series(parts[6])
                            y_sequence = self._split_series(parts[7])

                        vel_sequence = self._split_series(vel_str)
                        vel_sequence, x_sequence, y_sequence = self._trim_curve(
                            vel_sequence, x_sequence, y_sequence
                        )

                        if len(vel_sequence) >= 6:
                            dt = 1.0 / frame_rate if frame_rate > 0 else self.default_dt
                            stage1_info, stage2_info, fit_info = self._analyze_stages(vel_sequence, dt)

                            self.curves.append({
                                'initial_vel': initial_vel,
                                'vel_sequence': vel_sequence,
                                'x_sequence': x_sequence,
                                'y_sequence': y_sequence,
                                'sliding': sliding,
                                'rolling': rolling,
                                'frames': frame_count,
                                'frame_rate': frame_rate,
                                'dt': dt,
                                'stage1': stage1_info,
                                'stage2': stage2_info,
                                'fit_info': fit_info,
                                'manual_split_idx': fit_info['split_idx']
                            })

                    except ValueError as e:
                        print(f"⚠ 解析行失败: {line[:50]}... ({e})")
                        continue

            self.curves.sort(key=lambda x: x['initial_vel'])
            print(f"✓ 成功读取 {len(self.curves)} 条曲线")
            return True

        except Exception as e:
            print(f"✗ 读取文件失败: {e}")
            return False

    def _moving_average(self, x, window=5):
        """简单移动平均，边缘长度与原数组一致"""
        x = np.asarray(x, dtype=float)
        if len(x) < window or window <= 1:
            return x.copy()
        pad = window // 2
        x_pad = np.pad(x, (pad, pad), mode='edge')
        kernel = np.ones(window) / window
        return np.convolve(x_pad, kernel, mode='valid')

    def _fit_line(self, t, v):
        """线性拟合 v = k*t + b，返回 slope, intercept, sse"""
        if len(t) < 2:
            if len(v) == 1:
                return 0.0, float(v[0]), 0.0
            return 0.0, 0.0, np.inf

        k, b = np.polyfit(t, v, 1)
        pred = k * t + b
        sse = np.sum((v - pred) ** 2)
        return float(k), float(b), float(sse)

    def _build_stage_result(self, vel_array, t, split_idx, transition_time=None, transition_vel=None):
        """根据 split_idx 构造 stage1/stage2 与拟合信息"""
        split_idx = max(3, min(split_idx, len(vel_array) - 3))

        stage1_t = t[:split_idx]
        stage1_v = vel_array[:split_idx]

        stage2_t = t[split_idx - 1:]
        stage2_v = vel_array[split_idx - 1:]

        k1, b1, sse1 = self._fit_line(stage1_t, stage1_v)
        k2, b2, sse2 = self._fit_line(stage2_t, stage2_v)

        if transition_time is None:
            transition_time = t[split_idx - 1]
        if transition_vel is None:
            transition_vel = vel_array[split_idx - 1]

        stage1_info = {
            'duration': float(transition_time),   # 注意：stage1 持续到交点时刻
            'frames': len(stage1_t),
            'start_vel': float(stage1_v[0]),
            'end_vel': float(transition_vel),
            'slope': float(k1),
            'intercept': float(b1),
            'transition_time': float(transition_time),
            'transition_vel': float(transition_vel),
        }

        total_time = t[-1]
        stage2_info = {
            'duration': float(max(0.0, total_time - transition_time)),
            'frames': len(stage2_t),
            'start_vel': float(transition_vel),
            'end_vel': float(stage2_v[-1]),
            'slope': float(k2),
            'intercept': float(b2),
            'transition_time': float(transition_time),
            'transition_vel': float(transition_vel),
        }

        fit_info = {
            'split_idx': split_idx,
            'transition_time': float(transition_time),
            'transition_vel': float(transition_vel),
            'stage1_t': stage1_t,
            'stage1_fit_v': k1 * stage1_t + b1,
            'stage2_t': stage2_t,
            'stage2_fit_v': k2 * stage2_t + b2,
            'sse1': float(sse1),
            'sse2': float(sse2)
        }

        return stage1_info, stage2_info, fit_info

    def _recompute_curve_by_split_idx(self, curve, split_idx):
        vel_array = np.asarray(curve['vel_sequence'], dtype=float)
        t = np.arange(len(vel_array)) * curve['dt']
        stage1_info, stage2_info, fit_info = self._build_stage_result(vel_array, t, int(split_idx))
        curve['stage1'] = stage1_info
        curve['stage2'] = stage2_info
        curve['fit_info'] = fit_info
        curve['manual_split_idx'] = fit_info['split_idx']

    def _analyze_stages(self, vel_seq, dt):
        """
        自动分析两个阶段：
        stage1: 前期大减速
        stage2: 后期小减速

        改进方法：
        1. 先对速度曲线平滑
        2. 用局部斜率寻找“由陡变缓”的候选分界
        3. 在候选附近用两段直线拟合做精修
        """
        vel_array = np.array(vel_seq, dtype=float)
        n = len(vel_array)
        t = np.arange(n) * dt

        if n < 8:
            split_idx = max(3, n // 2)
            return self._build_stage_result(vel_array, t, split_idx)

        vel_smooth = self._moving_average(vel_array, window=5)

        local_slope = np.gradient(vel_smooth, dt)
        local_slope_smooth = self._moving_average(local_slope, window=5)

        min_seg = 4
        left = max(min_seg, int(n * 0.08))
        right = min(n - min_seg, int(n * 0.65))
        if left >= right:
            left = min_seg
            right = n - min_seg

        head_len = max(3, int(n * 0.15))
        head_slope = np.median(local_slope_smooth[:head_len])

        relax_ratio = 0.45
        threshold = head_slope * relax_ratio

        candidate_idxs = []
        for i in range(left, right):
            end_i = min(i + 3, len(local_slope_smooth))
            if np.all(local_slope_smooth[i:end_i] > threshold):
                candidate_idxs.append(i)

        if candidate_idxs:
            coarse_idx = candidate_idxs[0]
        else:
            slope_change = np.gradient(local_slope_smooth)
            coarse_idx = np.argmax(slope_change[left:right]) + left

        search_l = max(left, coarse_idx - max(3, int(n * 0.08)))
        search_r = min(right, coarse_idx + max(3, int(n * 0.08)))

        best = None

        for split_idx in range(search_l, search_r + 1):
            t1 = t[:split_idx]
            v1 = vel_array[:split_idx]
            t2 = t[split_idx - 1:]
            v2 = vel_array[split_idx - 1:]

            if len(t1) < min_seg or len(t2) < min_seg:
                continue

            k1, b1, sse1 = self._fit_line(t1, v1)
            k2, b2, sse2 = self._fit_line(t2, v2)

            score = sse1 + sse2

            # stage1 需要明显更陡
            if not (k1 < k2 - 50):
                score += 1e6

            # 避免 stage2 斜率接近 0
            if abs(k2) < 30:
                score += 5e5

            # 高速曲线不应切得太晚
            init_v = vel_array[0]
            late_ratio = split_idx / n
            if init_v > 2500 and late_ratio > 0.45:
                score += (late_ratio - 0.45) * 2e6
            elif init_v > 1800 and late_ratio > 0.50:
                score += (late_ratio - 0.50) * 1e6

            # stage1 时长不能太短
            if split_idx < max(4, int(n * 0.10)):
                score += 3e5

            candidate = {
                'split_idx': split_idx,
                'k1': k1, 'b1': b1, 'sse1': sse1,
                'k2': k2, 'b2': b2, 'sse2': sse2,
                'score': score
            }

            if best is None or candidate['score'] < best['score']:
                best = candidate

        if best is None:
            split_idx = coarse_idx
        else:
            split_idx = best['split_idx']

        return self._build_stage_result(vel_array, t, split_idx)

    def _fit_break_velocity_line(self):
        """
        拟合：
            break_velocity = k * initial_velocity + b
        """
        x = np.array([c['initial_vel'] for c in self.curves], dtype=float)
        y = np.array([c['fit_info']['transition_vel'] for c in self.curves], dtype=float)

        if len(x) < 2:
            return {
                'x': x,
                'y': y,
                'k': 0.0,
                'b': float(y[0]) if len(y) > 0 else 0.0
            }

        k, b = np.polyfit(x, y, 1)
        return {
            'x': x,
            'y': y,
            'k': float(k),
            'b': float(b)
        }

    def print_statistics(self):
        """打印统计信息和阶段分析表格"""
        print("\n" + "=" * 120)
        print("BALL SPEED DECAY ANALYSIS - TWO-STAGE MODEL")
        print("=" * 120)

        headers = [
            "Initial Vel\n(mm/s)",
            "Stage1 Dur\n(s)",
            "Stage1 Slope\n(mm/s²)",
            "Stage2 Slope\n(mm/s²)",
            "Break Time\n(s)",
            "Break Vel\n(mm/s)",
            "Total Frames",
            "Total Time\n(s)"
        ]

        table_data = []
        for curve in self.curves:
            frames = len(curve['vel_sequence'])
            total_time = frames * curve['dt']
            stage1 = curve['stage1']
            stage2 = curve['stage2']
            fit_info = curve['fit_info']

            table_data.append([
                f"{curve['initial_vel']}",
                f"{stage1['duration']:.3f}",
                f"{stage1['slope']:.2f}",
                f"{stage2['slope']:.2f}",
                f"{fit_info['transition_time']:.3f}",
                f"{fit_info['transition_vel']:.2f}",
                f"{frames}",
                f"{total_time:.3f}"
            ])

        print("\n" + "─" * 120)
        print("  " + "  ".join(f"{h:^14}" for h in headers))
        print("─" * 120)
        for row in table_data:
            print("  " + "  ".join(f"{cell:^14}" for cell in row))
        print("─" * 120)

        stage2_slopes = [c['stage2']['slope'] for c in self.curves]
        if stage2_slopes:
            print(f"\nStage2 Slope Average = {np.mean(stage2_slopes):.2f} mm/s²")

        print("\n" + "=" * 120)
        print("DETAILED ANALYSIS")
        print("=" * 120)

        for idx, curve in enumerate(self.curves, 1):
            initial_vel = curve['initial_vel']
            stage1 = curve['stage1']
            stage2 = curve['stage2']
            fit_info = curve['fit_info']
            total_time = len(curve['vel_sequence']) * curve['dt']

            print(f"\n[Curve {idx}] Initial Speed: {initial_vel} mm/s")
            print(f"  Total Frames: {len(curve['vel_sequence'])}, Duration: {total_time:.3f}s")
            print(f"  Break Time : {fit_info['transition_time']:.3f}s")
            print(f"  Break Speed: {fit_info['transition_vel']:.2f} mm/s")

            print(f"\n  Stage 1:")
            print(f"    - Duration: {stage1['duration']:.3f}s ({stage1['frames']} frames)")
            print(f"    - Velocity range: {stage1['start_vel']:.2f} → {stage1['end_vel']:.2f} mm/s")
            print(f"    - Slope: {stage1['slope']:.2f} mm/s²")

            print(f"\n  Stage 2:")
            print(f"    - Duration: {stage2['duration']:.3f}s ({stage2['frames']} frames)")
            print(f"    - Velocity range: {stage2['start_vel']:.2f} → {stage2['end_vel']:.2f} mm/s")
            print(f"    - Slope: {stage2['slope']:.2f} mm/s²")

            if abs(stage2['slope']) > 1e-9:
                ratio = abs(stage1['slope']) / abs(stage2['slope'])
                print(f"\n  Stage Comparison:")
                print(f"    - |Stage1 slope| / |Stage2 slope| = {ratio:.2f}x")

    def plot_curves_comparison(self):
        """绘制曲线对比图 + 表格 + 内嵌转折速度拟合图 + 交互滑块"""
        if not self.curves:
            print("✗ 没有数据可绘制")
            return None

        # 为滑块预留底部空间
        fig, axes = plt.subplots(
            1, 2,
            figsize=(20, 10),
            gridspec_kw={'width_ratios': [1.75, 1.25]}
        )
        fig.subplots_adjust(left=0.06, right=0.96, top=0.92, bottom=0.18, wspace=0.16)
        fig.suptitle('Ball Speed Decay Analysis', fontsize=18, fontweight='bold', y=0.97)

        ax1 = axes[0]
        ax2 = axes[1]

        colors = plt.cm.tab20(np.linspace(0, 1, len(self.curves)))
        ymax = 0.0

        sorted_indices = np.argsort([c['initial_vel'] for c in self.curves])
        highlight_set = set(sorted_indices[-5:]) if len(self.curves) >= 5 else set(sorted_indices)

        # ===== 左图：速度衰减曲线 =====
        for idx, curve in enumerate(self.curves):
            vel_seq = curve['vel_sequence']
            time_axis = np.arange(len(vel_seq)) * curve['dt']
            color = colors[idx]

            ax1.plot(
                time_axis, vel_seq,
                label=f"v0={curve['initial_vel']}",
                linewidth=2.0,
                alpha=0.85,
                color=color
            )

            fit_info = curve['fit_info']

            ax1.plot(
                fit_info['stage1_t'], fit_info['stage1_fit_v'],
                linestyle='--', linewidth=1.6, color=color, alpha=0.95
            )
            ax1.plot(
                fit_info['stage2_t'], fit_info['stage2_fit_v'],
                linestyle='-.', linewidth=1.6, color=color, alpha=0.95
            )

            t_break = fit_info['transition_time']
            v_break = fit_info['transition_vel']

            ax1.scatter(
                [t_break], [v_break],
                s=42, color=color, edgecolors='black', zorder=5
            )

            if idx in highlight_set:
                ax1.axvline(
                    x=t_break,
                    color=color,
                    linestyle=':',
                    alpha=0.25,
                    linewidth=1.1
                )
                ax1.annotate(
                    f"{t_break:.2f}s",
                    xy=(t_break, v_break),
                    xytext=(4, 6),
                    textcoords='offset points',
                    fontsize=8,
                    color=color
                )

            ymax = max(ymax, np.max(vel_seq))

        ax1.set_xlabel('Time (s)', fontsize=12)
        ax1.set_ylabel('Ball Speed (mm/s)', fontsize=12)
        ax1.set_title('Speed Decay Curves with Stage Boundary', fontsize=13, fontweight='bold')
        ax1.grid(True, alpha=0.3)
        ax1.set_ylim(bottom=0, top=ymax * 1.08 if ymax > 0 else 1)

        ax1.legend(
            loc='upper left',
            bbox_to_anchor=(1.01, 1.0),
            fontsize=8,
            frameon=True,
            ncol=1,
            borderaxespad=0.0
        )

        # ===== 内嵌图：初速度-转折速度 拟合 =====
        break_fit = self._fit_break_velocity_line()
        x_data = break_fit['x']
        y_data = break_fit['y']
        k0 = break_fit['k']
        b0 = break_fit['b']

        # inset 放在左图内部右下角
        inset_ax = ax1.inset_axes([0.56, 0.08, 0.38, 0.30])
        inset_ax.set_title('Break Vel Fit', fontsize=10, fontweight='bold')

        inset_ax.scatter(
            x_data, y_data,
            s=36, color='tab:red', alpha=0.85, label='data'
        )

        x_fit = np.linspace(np.min(x_data), np.max(x_data), 200) if len(x_data) > 0 else np.array([0, 1])
        y_fit = k0 * x_fit + b0
        fit_line, = inset_ax.plot(
            x_fit, y_fit,
            linewidth=2.0, color='tab:blue', label='fit'
        )

        eq_text = inset_ax.text(
            0.03, 0.95,
            f"v_break = {k0:.4f}·v0 + {b0:.2f}",
            transform=inset_ax.transAxes,
            fontsize=9,
            va='top',
            bbox=dict(boxstyle='round', facecolor='white', alpha=0.8)
        )

        inset_ax.set_xlabel('Initial Vel', fontsize=9)
        inset_ax.set_ylabel('Break Vel', fontsize=9)
        inset_ax.grid(True, alpha=0.3)
        inset_ax.tick_params(labelsize=8)
        inset_ax.legend(fontsize=8, loc='lower right')

        # ===== 右图：表格 =====
        ax2.axis('off')
        ax2.set_title('Stage Statistics Table', fontsize=13, fontweight='bold', pad=10)

        headers = [
            'Init Vel\n(mm/s)',
            'Stage1 Dur\n(s)',
            'Stage1 Slope\n(mm/s²)',
            'Stage2 Slope\n(mm/s²)',
            'Break Time\n(s)',
            'Break Vel\n(mm/s)'
        ]

        table_data = []
        stage1_durs = []
        stage1_slopes = []
        stage2_slopes = []

        for curve in self.curves:
            stage1 = curve['stage1']
            stage2 = curve['stage2']
            fit_info = curve['fit_info']

            stage1_durs.append(stage1['duration'])
            stage1_slopes.append(stage1['slope'])
            stage2_slopes.append(stage2['slope'])

            table_data.append([
                f"{curve['initial_vel']}",
                f"{stage1['duration']:.3f}",
                f"{stage1['slope']:.1f}",
                f"{stage2['slope']:.1f}",
                f"{fit_info['transition_time']:.3f}",
                f"{fit_info['transition_vel']:.1f}"
            ])

        # 平均值行
        if len(self.curves) > 0:
            table_data.append([
                "AVG",
                f"{np.mean(stage1_durs):.3f}",
                f"{np.mean(stage1_slopes):.1f}",
                f"{np.mean(stage2_slopes):.1f}",
                "-",
                "-"
            ])

        table = ax2.table(
            cellText=table_data,
            colLabels=headers,
            loc='center',
            cellLoc='center',
            colLoc='center',
            bbox=[0.0, -0.02, 1.0, 1.02]
        )

        table.auto_set_font_size(False)
        table.set_fontsize(9)
        table.scale(1.0, 1.35)

        avg_row_index = len(table_data)  # table header 占第0行，数据从1开始，因此最后一行是 len(table_data)

        for (row, col), cell in table.get_celld().items():
            if row == 0:
                cell.set_text_props(weight='bold')
                cell.set_facecolor('#EAEAF2')
            if row == avg_row_index:
                cell.set_text_props(weight='bold')
                cell.set_facecolor('#F7F1D0')
            cell.set_linewidth(0.8)

        curve_lines = []
        stage1_lines = []
        stage2_lines = []
        break_points = []
        annotations = []
        for idx, curve in enumerate(self.curves):
            curve_lines.append(ax1.lines[idx * 3])
            stage1_lines.append(ax1.lines[idx * 3 + 1])
            stage2_lines.append(ax1.lines[idx * 3 + 2])
            break_points.append(ax1.collections[idx])
            annotations.append(None)

        selected_curve_idx = 0
        selected_curve_text = fig.text(
            0.12, 0.115,
            f"Manual Curve: #{selected_curve_idx + 1}  v0={self.curves[selected_curve_idx]['initial_vel']}",
            fontsize=10
        )

        ax_slider_curve = fig.add_axes([0.12, 0.08, 0.34, 0.03])
        ax_slider_split = fig.add_axes([0.12, 0.04, 0.34, 0.03])

        slider_curve = Slider(
            ax=ax_slider_curve,
            label='Curve',
            valmin=1,
            valmax=len(self.curves),
            valinit=1,
            valstep=1
        )

        initial_split = self.curves[selected_curve_idx]['manual_split_idx']
        slider_split = Slider(
            ax=ax_slider_split,
            label='Split Frame',
            valmin=3,
            valmax=max(4, len(self.curves[selected_curve_idx]['vel_sequence']) - 3),
            valinit=initial_split,
            valstep=1
        )

        def refresh_curve_plot(curve_idx):
            curve = self.curves[curve_idx]
            fit_info = curve['fit_info']
            stage1_lines[curve_idx].set_data(fit_info['stage1_t'], fit_info['stage1_fit_v'])
            stage2_lines[curve_idx].set_data(fit_info['stage2_t'], fit_info['stage2_fit_v'])
            break_points[curve_idx].set_offsets([[fit_info['transition_time'], fit_info['transition_vel']]])
            selected_curve_text.set_text(
                f"Manual Curve: #{curve_idx + 1}  v0={curve['initial_vel']}  split={fit_info['split_idx']}"
            )

        def on_curve_change(_):
            curve_idx = int(slider_curve.val) - 1
            curve = self.curves[curve_idx]
            slider_split.valmax = max(4, len(curve['vel_sequence']) - 3)
            slider_split.ax.set_xlim(slider_split.valmin, slider_split.valmax)
            slider_split.set_val(min(curve['manual_split_idx'], slider_split.valmax))
            refresh_curve_plot(curve_idx)
            fig.canvas.draw_idle()

        def on_split_change(_):
            curve_idx = int(slider_curve.val) - 1
            split_idx = int(slider_split.val)
            self._recompute_curve_by_split_idx(self.curves[curve_idx], split_idx)
            refresh_curve_plot(curve_idx)
            fig.canvas.draw_idle()

        slider_curve.on_changed(on_curve_change)
        slider_split.on_changed(on_split_change)

        return fig

    def _find_intersection_split(self, vel_seq, a, b, dt):
        """
        给定一条速度曲线 vel_seq 和全局转折线 v = a*t + b，
        找到第一次交点，并将其作为新的 split_idx。
        """
        vel_array = np.asarray(vel_seq, dtype=float)
        n = len(vel_array)
        t = np.arange(n) * dt

        line_vals = a * t + b
        diff = vel_array - line_vals

        # 找第一次从 >=0 到 <=0 的位置，表示曲线穿过全局线
        cross_idx = None
        for i in range(1, n):
            if diff[i - 1] >= 0 and diff[i] <= 0:
                cross_idx = i
                break

        # 如果没找到交点，做兜底处理
        if cross_idx is None:
            # 可能整条曲线都在线上方：取后 35% 左右
            if np.all(diff > 0):
                cross_idx = max(3, int(n * 0.65))
            # 可能整条曲线都在线下方：取前 20% 左右
            elif np.all(diff < 0):
                cross_idx = max(3, int(n * 0.20))
            else:
                # 极少数噪声情况，取最接近点
                cross_idx = int(np.argmin(np.abs(diff)))

        # 至少保证两段都有足够点数
        cross_idx = max(3, min(cross_idx, n - 3))

        # 进一步做线性插值，估计更精确的交点时间
        t_cross = t[cross_idx]
        v_cross = vel_array[cross_idx]

        i0 = max(0, cross_idx - 1)
        i1 = cross_idx
        d0, d1 = diff[i0], diff[i1]

        if i1 > i0 and abs(d1 - d0) > 1e-9:
            alpha = -d0 / (d1 - d0)
            alpha = np.clip(alpha, 0.0, 1.0)
            t_cross = t[i0] + alpha * (t[i1] - t[i0])
            v_cross = vel_array[i0] + alpha * (vel_array[i1] - vel_array[i0])

        return cross_idx, float(t_cross), float(v_cross)

    def recompute_stages_by_global_line(self, a, b):
        """
        用全局转折线 v = a*t + b 重新为所有曲线计算转折点和分段
        """
        for curve in self.curves:
            vel_array = np.asarray(curve['vel_sequence'], dtype=float)
            t = np.arange(len(vel_array)) * curve['dt']

            split_idx, t_cross, v_cross = self._find_intersection_split(vel_array, a, b, curve['dt'])

            stage1_info, stage2_info, fit_info = self._build_stage_result(
                vel_array, t, split_idx,
                transition_time=t_cross,
                transition_vel=v_cross
            )

            curve['stage1'] = stage1_info
            curve['stage2'] = stage2_info
            curve['fit_info'] = fit_info
        
    def run(self):
        self.print_statistics()
        print("\n📊 生成对比分析图表...")
        fig = self.plot_curves_comparison()

        if fig:
            plt.show()


def main():
    print("选择数据源: (1) 实机  (2) 仿真")
    choice = input("请输入 (1 或 2): ").strip()
    if choice == "2":
        log_file = SIM_LOG_FILE
        mode = "Simulation"
        use_sim = True
    else:
        log_file = REAL_LOG_FILE
        mode = "Real Robot"
    print("\n🔵 Ball Speed Decay Analyzer - Two-Stage Model")
    print("=" * 100)

    # use_sim = False
    # if Path(REAL_LOG_FILE).exists():
    #     log_file = REAL_LOG_FILE
    #     mode = "Real Robot"
    # elif Path(SIM_LOG_FILE).exists():
    #     log_file = SIM_LOG_FILE
    #     mode = "Simulation"
    #     use_sim = True
    # else:
    #     print("✗ 数据文件不存在！")
    #     print(f"  预期位置: {REAL_LOG_FILE} 或 {SIM_LOG_FILE}")
    #     return

    # print(f"📂 模式: {mode}")
    # print(f"📄 数据文件: {log_file}\n")

    analyzer = BallSpeedAnalyzer(log_file)

    if not analyzer.curves:
        print("✗ 无法读取有效数据")
        return

    analyzer.run()

    print("\n" + "=" * 100)
    print("✓ 分析完成！")
    print("=" * 100 + "\n")


if __name__ == "__main__":
    main()
