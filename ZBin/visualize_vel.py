import os
import numpy as np
import matplotlib.pyplot as plt

# 自动选择数据文件
sim_file = "/home/tyy/cleanKun2/Kun2/ZBin/trackLine_vel_sim"
real_file = "/home/tyy/cleanKun2/Kun2/ZBin/trackLine_vel_real"

# sim_file = "/home/tyy/cleanKun2/Kun2/ZBin/go2pos_vel_sim"
# real_file = "/home/tyy/cleanKun2/Kun2/ZBin/go2Pos_vel_real"

data_file = sim_file if os.path.exists(sim_file) else real_file
data_file = real_file

# 读取数据
def read_data(filename):
    timestamps = []
    x_data = []
    y_data = []
    w_data = []
    dist_data = []

    try:
        with open(filename, "r") as file:
            lines = file.readlines()
            i = 0
            while i < len(lines) - 4:
                # 解析时间戳
                timestamp = int(lines[i].strip())
                timestamps.append(timestamp)

                # 解析 X 方向速度
                x_values = list(map(float, lines[i+1].strip().split()))
                x_data.append(x_values)

                # 解析 Y 方向速度
                y_values = list(map(float, lines[i+2].strip().split()))
                y_data.append(y_values)

                # 解析角速度
                w_values = list(map(float, lines[i+3].strip().split()))
                w_data.append(w_values)

                # 解析距离误差（包含 distX、distY、distW）
                dist_values = list(map(float, lines[i+4].strip().split()))
                dist_data.append(dist_values)

                i += 5  # 每次读取 5 行

        return (
            np.array(timestamps),
            np.array(x_data),
            np.array(y_data),
            np.array(w_data),
            np.array(dist_data),
        )

    except FileNotFoundError:
        print(f"❌ 文件 {filename} 不存在！")
        return None, None, None, None, None

# 加载数据
timestamps, x_data, y_data, w_data, dist_data = read_data(data_file)

# 确保数据正确
if timestamps is not None and x_data is not None and y_data is not None and w_data is not None and dist_data is not None:
    # 归一化时间轴（转换为相对时间，单位：秒）
    timestamps = (timestamps - timestamps[0]) / 1000.0  # 毫秒转换为秒

    # 创建图表
    plt.figure(figsize=(10, 8))

    # X & Y 速度曲线
    plt.subplot(3, 1, 1)
    plt.plot(timestamps, x_data[:, 0], label="Command X", linestyle="--", marker="o", alpha=0.7)
    plt.plot(timestamps, x_data[:, 1], label="Real X", linestyle="-", marker="s", alpha=0.7)
    plt.plot(timestamps, y_data[:, 0], label="Command Y", linestyle="--", marker="^", alpha=0.7)
    plt.plot(timestamps, y_data[:, 1], label="Real Y", linestyle="-", marker="D", alpha=0.7)
    plt.xlabel("Time (seconds)")
    plt.ylabel("Velocity (m/s)")
    plt.title("X & Y Direction Velocity Tracking")
    plt.legend()
    plt.grid(True)

    # # 角速度和角度误差曲线（共享 X 轴，两个 Y 轴）
    # ax1 = plt.subplot(3, 1, 2)
    # ax2 = ax1.twinx()  # 创建第二个 Y 轴

    # ax1.plot(timestamps, w_data[:, 0], label="Command W", linestyle="--", marker="o", alpha=0.7, color='tab:blue')
    # ax1.plot(timestamps, w_data[:, 1], label="Real W", linestyle="-", marker="s", alpha=0.7, color='tab:cyan')
    # ax1.set_ylabel("Angular Velocity (rad/s)", color='tab:blue')

    # ax2.plot(timestamps, dist_data[:, 2], label="Angle Error (distW)", linestyle="-.", marker="*", alpha=0.7, color='tab:red')
    # ax2.set_ylabel("Angle Error (rad)", color='tab:red')

    # ax1.set_xlabel("Time (seconds)")
    # ax1.set_title("Angular Velocity & Angle Error")
    # ax1.legend(loc="upper left")
    # ax2.legend(loc="upper right")
    # ax1.grid(True)

    # X & Y 位置误差曲线
    plt.subplot(3, 1, 3)
    plt.plot(timestamps, dist_data[:, 0], label="Dist X", linestyle="--", marker="o", alpha=0.7)
    plt.plot(timestamps, dist_data[:, 1], label="Dist Y", linestyle="-", marker="s", alpha=0.7)
    plt.xlabel("Time (seconds)")
    plt.ylabel("Distance to Target (m)")
    plt.title("X & Y Distance Error")
    plt.legend()
    plt.grid(True)

    # 显示图表
    plt.tight_layout()
    plt.show()