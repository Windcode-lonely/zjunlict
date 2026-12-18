import numpy as np
import matplotlib.pyplot as plt

# 该文件用于绘制下位机返回的车轮速度与时间曲线
# Apr 13 2024 by lhc

k = -582.0536  # 目标值

def read_wheeldata(filename):
    data = np.loadtxt(filename)
    return data[:,3], data[:,4], data[:,5], data[:,6]

if __name__ == "__main__":
    wheel_vel1, wheel_vel2, wheel_vel3, wheel_vel4 = read_wheeldata("../__temp__Receivedata.txt")
    x = np.arange(0, (len(wheel_vel1))*0.01, 0.01)
    y = np.ones(len(wheel_vel1))
    y *= k
    fig = plt.figure(num = 1)
    ax1 = fig.add_subplot(221)
    ax1.plot(x, wheel_vel1)
    ax1.plot(x, y, "r")

    ax2 = fig.add_subplot(222)
    ax2.plot(x, wheel_vel2)
    ax2.plot(x, y, "r")

    ax3 = fig.add_subplot(223)
    ax3.plot(x, wheel_vel3)
    ax3.plot(x, y, "r")

    ax4 = fig.add_subplot(224)
    ax4.plot(x, wheel_vel4)
    ax4.plot(x, y, "r")

    plt.show()