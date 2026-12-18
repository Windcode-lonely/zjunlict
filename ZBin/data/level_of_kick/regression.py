from turtle import title
import numpy as np
import matplotlib.pyplot as plt

from math import *
from ini_outout import add_iniMsg

is_test = 0

if(is_test):
    f = open("ZBin/data/level_of_kick/data_test.txt",mode = "r" ,encoding = "utf-8")
else:
    f = open("ZBin/data/level_of_kick/data_real.txt",mode = "r" ,encoding = "utf-8")
    
raw_datas = [line.strip('\n').split() for line in f.readlines()]
for i in range(0,len(raw_datas)):
    for j in range(0,len(raw_datas[0])):
        if j == 2 or j == 3:
            raw_datas[i][j] = int(raw_datas[i][j])
        elif j == 1:
            raw_datas[i][j] = float(raw_datas[i][j])#y 0-127 x 0-7000
        else:
            raw_datas[i][j] = float(raw_datas[i][j])
f.close()
# print(raw_datas)
#data is string.format("%d",(power())())," ",average_ballvel," ",real_kicker, " " , is_FlatChip, "\n"

#need to frequently revise
car_number = 18
is_kick = 1#kick is flatkick
is_chip = 0

# A_kick = np.array(size = (car_number, 3))
# A_flat = np.array(size = (car_number, 3))
A_kick = [[0,0,0]]*car_number#[0,0,0] is just a initial value
A_chip = [[0,0,0]]*car_number
X_kick = [[]]*car_number
Y_kick = [[]]*car_number
X_chip = [[]]*car_number
Y_chip = [[]]*car_number

kick_bool = []
chip_bool = []

#y 0-127 x 0-7000
#data[0]:x,data[1] y , y = a[0]x*x + a[1]x + a[2] 
#do we need ransec?
for data in raw_datas:
    car_index = data[2]
    if data[3] == is_kick:
        if X_kick[car_index] == []:
            X_kick[car_index] = [[data[1]*data[1],data[1],1]]
            Y_kick[car_index] = [data[0]] 
        else:
            X_kick[car_index].append([data[1]*data[1],data[1],1])
            Y_kick[car_index].append(data[0])
        pass
    else:
        if X_chip[car_index] == []:
            X_chip[car_index] = [[data[1]*data[1],data[1],1]]
            Y_chip[car_index] = [data[0]]
        else:
            X_chip[car_index].append([data[1]*data[1],data[1],1])
            Y_chip[car_index].append(data[0])
        pass   
    pass
if(is_test):
    f = open("ZBin/data/level_of_kick/result_test.txt",mode="a",encoding = "utf-8")
else:
    f = open("ZBin/data/level_of_kick/result_real.txt",mode="a",encoding = "utf-8")
    
for i in range(0,car_number):
    if len(X_kick[i]) < 3 and len(X_chip[i]) < 3:
        print(i, "car has not enough kick and chip data")
        kick_bool.append(0)
        chip_bool.append(0)
        continue
    elif len(X_kick[i]) < 3:
        print(i,"car has not enough kick data")
        kick_bool.append(0)
        chip_bool.append(1)
        A_chip[i] = (np.linalg.pinv(np.array(X_chip[i])).dot(np.array(Y_chip[i]))).T
        f.write(str(i))
        f.write(" car chip ax2+bx+c = y,a,b,c is")
        f.write(str(A_chip[i]))
        f.write("\n")
        continue
    elif len(X_chip[i]) < 3:
        print(i, "car has not enough chip data")
        kick_bool.append(1)
        chip_bool.append(0)
        A_kick[i] = (np.linalg.pinv(np.array(X_kick[i])).dot(np.array(Y_kick[i]))).T
        f.write(str(i))
        f.write(" car kick ax2+bx+c = y,a,b,c is")
        f.write(str(A_kick[i]))
        f.write("\n")
        continue
    else:
        kick_bool.append(1)
        chip_bool.append(1)
        A_chip[i] = (np.linalg.pinv(np.array(X_chip[i])).dot(np.array(Y_chip[i]))).T
        A_kick[i] = (np.linalg.pinv(np.array(X_kick[i])).dot(np.array(Y_kick[i]))).T
        f.write(str(i))
        f.write(" car chip ax2+bx+c = y,a,b,c is")
        f.write(str(A_chip[i]))
        f.write("\n")
        f.write(str(i))
        f.write(" car kick ax2+bx+c = y,a,b,c is")
        f.write(str(A_kick[i]))
        f.write("\n")

f.close()

#draw scattors to validate the answer
# car_index = 13

#kick
for car_index in range(0,car_number):
    plt.clf()
    fig, axes = plt.subplots(nrows=2)
    axes[0].set(title='kick')
    axes[1].set(title='chip')
    if(not len(X_kick[car_index]) < 3):
        x = np.array(X_kick[car_index])
        x = x[:,1]
        y = np.array(Y_kick[car_index])
        axes[0].scatter(x, y, marker="o", color="red", alpha=0.5)
        a0 = A_kick[car_index][0]
        a1 = A_kick[car_index][1]
        a2 = A_kick[car_index][2]
        temp = 0
        x_cal = []
        step_size = 0.2
        while(temp<=max(x)+1):
            x_cal.append(temp)
            temp = temp+step_size
        y_cal = []
        for xi in x_cal:
            y_cal.append(a0*xi*xi+a1*xi+a2)
        axes[0].plot(x_cal, y_cal,color = "red")

    #chip
    if(not len(X_chip[car_index]) < 3):
        x = np.array(X_chip[car_index])
        x = x[:,1]
        y = np.array(Y_chip[car_index])
        axes[1].scatter(x, y, marker="o", color="red", alpha=0.5)
        a0 = A_chip[car_index][0]
        a1 = A_chip[car_index][1]
        a2 = A_chip[car_index][2]
        temp = 0
        x_cal = []
        step_size = 0.2
        while(temp<=max(x)+1):
            x_cal.append(temp)
            temp = temp+step_size
        y_cal = []
        for xi in x_cal:
            y_cal.append(a0*xi*xi+a1*xi+a2)
        axes[1].plot(x_cal, y_cal,color = "red")
    plt.savefig(str(car_index))
    

if(is_test):
    ini = open("ZBin/data/level_of_kick/result_test.ini",mode="w",encoding = "utf-8")
else:
    ini = open("ZBin/data/level_of_kick/result_real.ini",mode="w",encoding = "utf-8")
    
for i in range(0,car_number):
    if(kick_bool[i] == 1 and chip_bool[i] == 1):
        A_c = A_chip[i]
        A_k = A_kick[i]
        add_iniMsg(ini,i,A_c,A_k)
    elif(kick_bool[i] == 1 and chip_bool[i] == 0):
        A_c = [0,0,0]
        A_k = A_kick[i]
        add_iniMsg(ini,i,A_c,A_k)
    elif(kick_bool[i] == 0 and chip_bool[i] == 1):
        A_c = A_chip[i]
        A_k = [0,0,0]
        add_iniMsg(ini,i,A_c,A_k)
    elif(kick_bool[i] == 0 and chip_bool[i] == 0):    
        A_c = [0,0,0]
        A_k = [0,0,0]
        add_iniMsg(ini,i,A_c,A_k)
ini.close()