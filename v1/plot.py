import matplotlib.pyplot as plt

# Data points for line 1
y1 = [0.616, 0.395, 0.704]

y2 = [5.32, 9.9, 11.09]

y3 = [0.38, 0.72, 0.67]

y4 = [10.02, 9.73, 9.88]

# Combine the data for boxplot
data = [y1, y2, y3, y4]

# Plotting the boxplot
plt.boxplot(data, labels=['512:5', '2048:5', '512:9', '2048:9'])

# Adding labels and title
plt.xlabel('N')
plt.ylabel('Time (in s)')
plt.title('Boxplot of Data (Time vs N,Stencil)')

# save the plot
plt.grid(True)
plt.savefig('Plot.png')
plt.close()
