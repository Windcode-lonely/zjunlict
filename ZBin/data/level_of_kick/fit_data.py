import numpy as np
from ini_outout import add_iniMsg
import matplotlib.pyplot as plt


FLAT_X_MAX = 7500
FLAT_Y_MAX = 125
FLAT_Y_MIN = 35
CHIP_X_MAX = 6000
CHIP_Y_MAX = 125
CHIP_Y_MIN = 55
# this file is used to fit the data 
# (expected ball speed/pos -> kick level command; expected speed -> speed command) 
# and output the ini file

# save data in openspeed.cpp and zautoshootfit.cpp
# fitted param used in actionmodule.cpp(in athena)

# read data from file
def read_data_flat(filename):
    """Read data from file: y, x, id: send_power, ball_speed, id"""
    data = np.loadtxt(filename)
    # if data[3] == 1, is new car, add 16 to data[0] to distinguish
    data[data[:,3] == 1, 2] += 16
    return data[:,0], data[:,1], data[:,2]

def read_data_chip(filename):
    """Read data from file: y, x, id: send_power, dist, id"""
    data = np.loadtxt(filename)
    # discard data with nearly zero ball speed
    data = data[data[:,1] > 1000]
    # if data[3] == 1, is new car, add 16 to data[0] to distinguish
    data[data[:,3] == 1, 2] += 16
    return data[:,0], data[:,1], data[:,2]

def read_data_speed(filename):
    """Read data from file: id, send_speed, car_speed"""
    data = np.loadtxt(filename)
    # if data[3] == 1, is new car, add 16 to data[0] to distinguish
    # data[data[:,3] == 1, 2] += 16
    return data[:,1], data[:,2], data[:,0]

# fit a Quadratic function to the data
def fit(y, x):
    """Fit a quadratic function to the data"""
    A = np.vstack([x**2, x, np.ones(len(x))]).T
    raw_result = np.linalg.lstsq(A, y, rcond=None)[0]
    # discard outliers and fit again
    residuals = y - np.dot(A, raw_result)
    weights = np.exp(-residuals**2 / (2 * 10**2))
    coeffs = np.linalg.lstsq(A * weights[:, np.newaxis], y * weights)[0]
    return coeffs

def fit_chip(y, x):
    """Fit a crossing origin function to the data"""
    A = np.vstack([x, np.ones(len(x))]).T
    residuals = y - np.dot(A, [1, 0])
    weights = np.exp(-residuals**2 / (2 * 3000**2))
    coeffs = np.linalg.lstsq(A * weights[:, np.newaxis], y * weights)[0]
    return coeffs

def fit_speed(y, x):
    """Fit a crossing origin function to the data"""
    # A = np.vstack([x]).T
    A = np.vstack([x**2, x]).T
    return np.linalg.lstsq(A, y, rcond=None)[0]

if __name__ == "__main__":
    ## init
    CAR_NUM = 32
    MIN_DATA_NUM = 5
    PATH = 'ZBin/data/level_of_kick/' # ZBin/data/level_of_kick/
    flat_rst = np.zeros((CAR_NUM, 3))
    chip_rst = np.zeros((CAR_NUM, 2))
    speed_rst = np.zeros((CAR_NUM, 2))
    flat_limits = np.zeros((CAR_NUM, 2))
    chip_limits = np.zeros((CAR_NUM, 2))
    ini = open(PATH + "test.ini",mode="w",encoding = "utf-8")

    ## flat
    ys, xs, ids = read_data_flat(PATH + "data_online.txt") # not online in fact
    flat_data = [[] for i in range(CAR_NUM)] # all data
    for x, y, id in zip(xs, ys, ids):
        if x >= 750:
            flat_data[int(id)].append([x, y])
    
    # record lowwer limits
    for i in range(CAR_NUM):
        if len(flat_data[i])<MIN_DATA_NUM:
            continue
        flat_data[i] = sorted(flat_data[i], key=lambda x: x[0])
        x, y = zip(*flat_data[i])
        flat_limits[i][0] = y[0]
         
    # fit
    for i in range(CAR_NUM):
        if len(flat_data[i])<MIN_DATA_NUM:
            continue
        x, y = zip(*flat_data[i])
        a, b, c = fit(np.array(y), np.array(x))
        print(f'[flat] id: {i}, a: {a}, b: {b}, c: {c}')
        flat_rst[i] = [a, b, c]
        # calculate upper limits
        maxspeed = a * 6500**2 + b * 6500 + c
        if maxspeed > 127:
            flat_limits[i][1] = 127
        else:
            flat_limits[i][1] = maxspeed
    
    # plot
    plt.figure()
    for i in range(CAR_NUM):
        plt.subplot(4, 8, i+1)
        if len(flat_data[i])>=MIN_DATA_NUM:
            flat_data[i] = sorted(flat_data[i], key=lambda x: x[0])
            x, y = zip(*flat_data[i])
            plt.plot(x, y, 'o', label=f'id: {i}')
            
            # 获取实际数据的x范围
            x_min, x_max = min(x), max(x)
            
            # 创建两段x值点：实际数据范围内和延伸部分
            x_actual = np.linspace(x_min, x_max, 100)
            x_extend_right = np.linspace(x_max, FLAT_X_MAX, 100)
            
            # 计算对应的y值
            y_actual = flat_rst[i][0]*x_actual**2 + flat_rst[i][1]*x_actual + flat_rst[i][2]
            y_extend = flat_rst[i][0]*x_extend_right**2 + flat_rst[i][1]*x_extend_right + flat_rst[i][2]
            
            # 绘制实际范围内的曲线（蓝色）和延伸部分（红色）
            plt.plot(x_actual, y_actual, '-b')
            plt.plot(x_extend_right, y_extend, '-r')
            
            plt.xlim((0, FLAT_X_MAX))
            plt.ylim((FLAT_Y_MIN, FLAT_Y_MAX))
    plt.suptitle('flat')

    ## chip
    ys, xs, ids = read_data_chip(PATH + "data_chip.txt")
    data = [[] for i in range(CAR_NUM)]
    for x, y, id in zip(xs, ys, ids):
        if x > 10000:
            continue
        data[int(id)].append([x, y])
    
    #fit  
    for i in range(CAR_NUM):
        if len(data[i])<3:
            continue
        x, y = zip(*data[i])
        k, b = fit_chip(np.array(y), np.array(x))
        print(f'[chip] id: {i}, k: {k}, b: {b}')
        chip_rst[i] = [k, b]
        # calculate limits
        chip_limits[i][0] = k * 1000 + b
        chip_limits[i][1] = k * 4500 + b
        if chip_limits[i][0] < 0:
            chip_limits[i][0] = 0
        if chip_limits[i][1] > 127:
            chip_limits[i][1] = 127

    # sort and plot
    plt.figure()
    for i in range(CAR_NUM):
        plt.subplot(4, 8, i+1)
        if len(data[i])<3:
            continue
        data[i] = sorted(data[i], key=lambda x: x[0])
        x, y = zip(*data[i])
        x_min, x_max = min(x), max(x)
        x_actual = np.linspace(x_min, x_max, 100)
        x_extend_right = np.linspace(x_max, CHIP_X_MAX, 100)
        plt.plot(x, y, 'o', label=f'id: {i}')
        y_actual = chip_rst[i][0]*x_actual + chip_rst[i][1]
        y_extend = chip_rst[i][0]*x_extend_right + chip_rst[i][1]
        plt.plot(x_actual, y_actual, '-b')
        plt.plot(x_extend_right, y_extend, '-r')
        plt.xlim((0, CHIP_X_MAX))
        plt.ylim((CHIP_Y_MIN, CHIP_Y_MAX))
    plt.suptitle('chip')

    ## speed
    ys, xs, ids = read_data_speed(PATH + "Speedconstant.txt") # not online in fact
    data = [[] for i in range(CAR_NUM)]
    for x, y, id in zip(xs, ys, ids):
        if x < 0.9 * y or x > 1.1 * y:
            continue
        data[int(id)].append([x, y])

    # fit
    for i in range(CAR_NUM):
        if len(data[i])<3:
            continue
        x, y = zip(*data[i])

        # k = fit_speed(np.array(y), np.array(x))
        # print(f'[speed] id: {i}, k: {k}')
        # speed_rst[i] = k

        # special case
        if i == 2:
            #get last 1/4 data
            a, b = fit_speed(np.array(y[-len(y)//4:]), np.array(x[-len(x)//4:]))
        else:
            a, b = fit_speed(np.array(y), np.array(x))
        print(f'[speed] id: {i}, a: {a}, b: {b}')
        speed_rst[i] = [a, b]
    
    # sort and plot
    plt.figure()
    for i in range(CAR_NUM):
        plt.subplot(4, 8, i+1)
        if len(data[i])<3:
            continue
        data[i] = sorted(data[i], key=lambda x: x[0])
        x, y = zip(*data[i])
        plt.plot(x, y, 'o', label=f'id: {i}')
        plt.plot(x, speed_rst[i][0]*np.array(x)*np.array(x) + speed_rst[i][1]*np.array(x), label=f'id: {i}')
    plt.suptitle('speed')

    # save
    for i in range(CAR_NUM):
        add_iniMsg(ini,i,chip_rst[i],chip_limits[i],flat_rst[i],flat_limits[i],speed_rst[i])

    ini.close()

    plt.show()
