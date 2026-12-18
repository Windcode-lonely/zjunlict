
# to find kick in the ball speed data and get parameters for two segment friction model

import numpy as np
import matplotlib.pyplot as plt

# data format: a vel(mod) data a line 
def read(path):
    with open(path, 'r') as f:
        data = f.readlines()
    return data[:4000]

def fit(x, y):
    # use numpy linear regression
    # return a,b and error
    a, b = np.polyfit(x, y, 1)
    e = np.sqrt(np.sum((np.array(y) - (a*np.array(x) + b))**2)) / len(x)
    return a, b, e

def find_kick(vel):
    # find the kick point
    # return the start and end point of the kick
    starts = []
    ends = []
    for i in range(3, len(vel)-3):
        if (vel[i] - vel[i-3] > 300)and(vel[i] - vel[i+1] > 30)and(len(starts)==len(ends)): # 3 300 30 for real
            starts.append(i)
            print("find start: ", i)
        if (starts!=[])and(vel[i] - vel[i+3] > 300)and(len(starts)==len(ends)+1)and(i - starts[-1]>50): # 300 50 for real
            ends.append(i)
            print("find end: ", i)
        if (len(starts) > len(ends))and((i - starts[-1] > 160)or(i - starts[-1]>50)and(vel[i] - vel[i-3] > 300)): # 160 50 300 for real
            starts.pop()
    if len(starts) > len(ends):
        starts.pop()
    return starts, ends

if __name__ == "__main__":
    data = read('ZBin/data/ballspeed_real.txt')
    X = [i for i in range(len(data))]
    Y = [float(i) for i in data]
    plt.plot(X, Y)
    # plt.show()
    starts, ends = find_kick(Y)
    for i in range(len(starts)):
        y = Y[starts[i]:ends[i]]
        x = X[starts[i]:ends[i]]
        best_e = 10000
        for mid in range(3, len(y)-3):

            x1 = x[:mid]
            y1 = y[:mid]
            x2 = x[mid:]
            y2 = y[mid:]

            #fit 
            a1, b1, e1 = fit(x1, y1)
            a2, b2, e2 = fit(x2, y2)

            if e1 + e2 < best_e:
                best_e = e1 + e2
                best_mid = mid
                best_a1 = a1
                best_b1 = b1
                best_a2 = a2
                best_b2 = b2

        print(best_mid, best_a1, best_b1, best_a2, best_b2)
        print("mu1: ", -int(best_a1 * 70), ",mu2: ", -int(best_a2 * 70), ",mid_idx: ", best_mid)

        #plot
        plt.figure()
        # title
        plt.title("mu1: "+str(-int(best_a1 * 70))+", mu2: "+str(-int(best_a2 * 70))+", mid_idx: "+str(best_mid))
        # plt.plot(x, y, 'o')
        plt.plot(x,y)
        plt.plot(x[:best_mid], best_a1*np.array(x[:best_mid]) + best_b1)
        plt.plot(x[best_mid:], best_a2*np.array(x[best_mid:]) + best_b2)
    plt.show()