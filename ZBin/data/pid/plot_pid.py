import numpy as np
import matplotlib.pyplot as plt
import argparse

def main(args):
    path = args.path

    pid_data = np.loadtxt(path)

    timestamps = pid_data[:,0]
    target = pid_data[:,1]
    actual = pid_data[:,2]
    error = target - actual

    if args.track:
        plt.plot(timestamps, target, label='Target')
        plt.plot(timestamps, actual, label='Actual')
        plt.legend()
        plt.show()

    if args.error:
        plt.plot(timestamps, error, label='Error')
        plt.legend()
        plt.show()

    # analysis
    print('Mean error:', np.mean(error))
    print('Max error:', np.max(error))
    print('Min error:', np.min(error))
    print('Std error:', np.std(error))


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description='Plot PID')
    parser.add_argument('--path', type=str, default='./pid.txt', help='Path to PID file')
    parser.add_argument('--track', action='store_true', help='Show tracking')
    parser.add_argument('--error', action='store_true', help='Show error')

    args = parser.parse_args()
    main(args)