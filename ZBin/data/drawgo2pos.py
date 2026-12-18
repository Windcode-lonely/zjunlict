import matplotlib.pyplot as plt
import numpy as np
import os
import scipy.signal as savgol_filter
import math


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
    :param t: 时间序列
    :param cmd_acc: 命令加速度序列
    :param real_acc: 实际加速度序列
    :param threshold: 加速度变化的阈值
    :return: 延迟时间列表
    """
    delays = []
    for i in range(1, len(cmd_acc)):
        # 检测命令加速度的变化
        if abs(cmd_acc[i] - cmd_acc[i - 1]) > threshold and abs(cmd_acc[i-1])<100:
            cmd_time = t[i]
            # 找到实际加速度达到变化的时间点
            for j in range(i, len(real_acc)):
                if abs(real_acc[j] - real_acc[j - 1]) > threshold and abs(real_acc[j-1])<100:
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
    dist_x, dist_y = [] , []
    com_v,real_v=[],[]
    com_dir,real_dir = [],[]
    # 解析 5 行一个区块的数据
    with open(file_path, 'r') as f:
        lines = f.readlines()
        for i in range(0, len(lines) - 4, 5):
            try:
                t = float(lines[i].strip())
                cx, rx = map(float, lines[i+1].split())
                cy, ry = map(float, lines[i+2].split())
                # lines[i+3] 是重复的 Y 信息，跳过
                dx, dy = map(float, lines[i+3].split())
                com_direction = float(lines[i+4].split()[0])
                real_direction = float(lines[i+4].split()[1])
                cv=math.sqrt(cx**2 + cy**2)
                rv=math.sqrt(rx**2 + ry**2)


                timestamps.append(t)
                com_vx.append(cx)
                real_vx.append(rx)
                com_vy.append(cy)
                real_vy.append(ry)
                com_v.append(cv)
                real_v.append(rv)
                dist_x.append(dx)
                dist_y.append(dy)
                com_dir.append(com_direction)
                real_dir.append(real_direction)
            except (ValueError, IndexError):
                continue

    # 转换为 numpy 数组方便计算
    t = np.array(timestamps) / 1000.0  # 毫秒转秒
    if len(timestamps) == 0:
        print("Error: No valid data found in the file.")
        return
    t -= t[0] # 零点对齐
    
    rvx, rvy = np.array(real_vx), np.array(real_vy)
    cvx, cvy = np.array(com_vx), np.array(com_vy)
    cv, rv = np.array(com_v), np.array(real_v)
    # 计算实时加速度 (dv/dt)
    dt = np.diff(t)
    # 避免除以 0
    dt[dt == 0] = 0.02 
    
    acc_x = np.diff(rvx) / dt
    acc_y = np.diff(rvy) / dt
    acc_cx = np.diff(cvx) / dt
    acc_cy = np.diff(cvy) / dt
    acc_cx_smooth = smooth_signal(acc_cx)  # 平滑加速度曲线
    acc_cy_smooth = smooth_signal(acc_cy)  # 平滑加速度曲线
    acc_x_smooth = smooth_signal(acc_x)  # 平滑加速度曲线
    acc_y_smooth = smooth_signal(acc_y)  # 平滑加速度曲线
    # 计算加速度滞后时间
    lag_x = calculate_acceleration_delay(t[1:], acc_cx_smooth, acc_x_smooth)
    lag_y = calculate_acceleration_delay(t[1:], acc_cy_smooth, acc_y_smooth)
    # 输出加速度滞后时间
    print("Acceleration Lag (X):", lag_x)
    print("Acceleration Lag (Y):", lag_y)
    # 绘图
    fig, axs = plt.subplots(4, 1, figsize=(10, 12), sharex=True)

    # 图 1: X/Y 速度对比
    axs[0].plot(t, cvx, 'r--', label='Cmd Vx', alpha=0.6)
    axs[0].plot(t, rvx, 'r-', label='Real Vx')
    axs[0].plot(t, cvy, 'b--', label='Cmd Vy', alpha=0.6)
    axs[0].plot(t, rvy, 'b-', label='Real Vy')
    axs[0].plot(t,cv, 'm--', label='Cmd V', alpha=0.6)
    axs[0].plot(t,rv, 'm-', label='Real V')
    axs[0].set_ylabel('Velocity (mm/s)')
    axs[0].set_title('Velocity Response')
    axs[0].legend()
    axs[0].grid(True)

    # 图 2: 计算得到的实时加速度
    axs[1].plot(t[1:], acc_x_smooth, 'r-', label='Acc X')
    axs[1].plot(t[1:], acc_y_smooth, 'b-', label='Acc Y')
    axs[1].plot(t[1:], acc_cx_smooth, 'm--', label='Cmd Acc X', alpha=0.6)
    axs[1].plot(t[1:], acc_cy_smooth, 'c--', label='Cmd Acc Y', alpha=0.6)
    axs[1].set_ylabel('Acceleration (mm/s^2)')
    axs[1].set_title('Real-time Acceleration (Calculated)')
    axs[1].legend()
    axs[1].grid(True)

    # 图 3: 到点距离
    axs[2].plot(t, np.sqrt(np.array(dist_x)**2 + np.array(dist_y)**2), 'g-', label='Dist to Target')
    axs[2].set_ylabel('Distance (mm)')
    axs[2].set_xlabel('Time (s)')
    axs[2].set_title('Distance to Target')
    axs[2].legend()
    axs[2].grid(True)

    #图 4: 方向对比
    axs[3].plot(t, com_dir, 'm--', label='Cmd Dir', alpha=0.6)
    axs[3].plot(t, real_dir, 'm-', label='Real Dir')
    axs[3].set_ylabel('Direction (rad)')
    axs[3].set_xlabel('Time (s)')
    axs[3].set_title('Direction Response')
    axs[3].legend()
    axs[3].grid(True)

    plt.tight_layout()
    plt.show()

if __name__ == "__main__":
    # 指向你的日志文件路径
    analyze_motion("/home/zjunlict/桌面/2026kun2/Kun2/ZBin/go2Pos_vel_real")
