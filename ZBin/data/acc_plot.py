import matplotlib.pyplot as plt

# Open the file in read mode
with open('acc.txt', 'r') as file:
    # Initialize variables
    numbers = []
    init = False
    acc = 0

    # Read the file line by line
    for line in file:
        # Check if the line contains "ACC"
        if not init and "Acc" in line:
            init = True
            acc = float(line.split()[1])
            continue
        if "Acc" in line:
            # If "ACC" is found, start storing the second number in the list
            plt.plot(numbers,label=f'Acc: {acc}')
            # Reset variables for the next "ACC"
            numbers = []
            acc = float(line.split()[1])
            continue

        # If "ACC" has been found and the line is not empty, store the second number in the list
        if line.strip():
            numbers.append(float(line.split()[1]))
    
    # Plot the last "ACC"
    plt.plot(numbers,label=f'Acc: {acc}')

# Add legend and show the plot
plt.legend()
plt.show()
            