import matplotlib.pyplot as plt
import numpy as np
from collections import defaultdict

# 读取数据
filename = './ZBin/data/level_of_kick/data_online.txt'

data = []

with open(filename, 'r') as f:
    for line in f:
        parts = line.strip().split()
        if len(parts) >= 3:
            x = float(parts[0])
            y = float(parts[1])
            car_id = int(parts[2])
            data.append((x, y, car_id))

# 按车号分组
car_data = defaultdict(lambda: {'x': [], 'y': []})
for x, y, car_id in data:
    car_data[car_id]['x'].append(x)
    car_data[car_id]['y'].append(y)

# 画图
plt.figure(figsize=(12, 8))
colors = plt.cm.tab10.colors  # 使用内置颜色

for idx, (car_id, points) in enumerate(car_data.items()):
    color = colors[idx % len(colors)]
    
    # 原始散点
    plt.scatter(points['x'], points['y'], label=f'id {car_id}', color=color, marker='o')

    # 拟合二次曲线
    coeffs = np.polyfit(points['x'], points['y'], deg=2)
    poly = np.poly1d(coeffs)

    # 生成拟合曲线的数据
    x_fit = np.linspace(min(points['x']), max(points['x']), 200)
    y_fit = poly(x_fit)

    # 绘制拟合曲线
    plt.plot(x_fit, y_fit, linestyle='-', color=color, alpha=0.8, label=f'id {car_id}')

plt.xlabel('X')
plt.ylabel('Y')
plt.title('flat')
plt.legend()
plt.grid(True)
plt.show()

# filename = './ZBin/data/level_of_kick/data_chip.txt'
# data = []

# with open(filename, 'r') as f:
#     for line in f:
#         parts = line.strip().split()
#         if len(parts) >= 3:
#             x = float(parts[0])
#             y = float(parts[1])
#             car_id = int(parts[2])
#             data.append((x, y, car_id))

# # 按车号分组
# car_data = defaultdict(lambda: {'x': [], 'y': []})
# for x, y, car_id in data:
#     car_data[car_id]['x'].append(x)
#     car_data[car_id]['y'].append(y)

# # 画图
# plt.figure(figsize=(12, 8))
# colors = plt.cm.tab10.colors  # 使用内置颜色

# for idx, (car_id, points) in enumerate(car_data.items()):
#     color = colors[idx % len(colors)]
    
#     # 原始散点
#     plt.scatter(points['x'], points['y'], label=f'id {car_id}', color=color, marker='o')

#     # 拟合一次直线
#     coeffs = np.polyfit(points['x'], points['y'], deg=1)
#     poly = np.poly1d(coeffs)

#     # 生成拟合直线的数据
#     x_fit = np.linspace(min(points['x']), max(points['x']), 200)
#     y_fit = poly(x_fit)

#     # 绘制拟合直线
#     plt.plot(x_fit, y_fit, linestyle='-', color=color, alpha=0.8, label=f'id {car_id}')

# plt.xlabel('X')
# plt.ylabel('Y')
# plt.title('chip')
# plt.legend()
# plt.grid(True)
# plt.show()