import matplotlib.pyplot as plt
import mplcursors  # 导入 mplcursors

# FileName = 'ZBin/data/SIMballVelLog'  # 仿真
FileName = 'ZBin/data/ballVelLog'  # 实车

# 读取数据文件
def read_data(filename):
    with open(filename, 'r') as file:
        data = file.readlines()
    # 将每行数据转换为浮动数值列表
    return [float(line.strip()) for line in data]

# 绘制速度变化图
def plot_speed(data):
    # 时间轴使用索引
    time = range(1, len(data) + 1)  # 假设每个数据点的时间间隔相等
    plt.scatter(time, data, marker='o', color='b', label='Speed')

    plt.title("Speed vs Time")
    plt.xlabel("Time (s)")
    plt.ylabel("Speed (m/s)")
    plt.grid(True)
    plt.legend()

    # 添加 mplcursors 交互功能
    cursor = mplcursors.cursor(hover=True)

    # 自定义显示信息
    @cursor.connect("add")
    def on_add(sel):
        sel.annotation.set_text(f"Time: {int(sel.target[0])}, Speed: {sel.target[1]:.2f}")

    plt.show()


if __name__ == "__main__":
    # 输入文件名
    filename = FileName

    # 读取文件中的速度数据
    speed_data = read_data(filename)

    # 绘制速度变化图
    plot_speed(speed_data)
