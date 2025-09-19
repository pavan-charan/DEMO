import matplotlib.pyplot as plt
import numpy as np

# Number of threads used
threads = np.array([1, 2, 4, 8, 16, 32])

# Execution times (in seconds) from your runs
# Parasort
parasort_times = np.array([302.5395, 18.164034, 9.451358, 5.232737, 2.761653, 2.302848])
# Varsort
varsort_times = np.array([13.329877, 13.131451, 6.843272, 3.944845, 3.460484, 5.625086])
# CAMEO
cameo_times = np.array([120.7747, 120.7747, 65.0623, 43.8658, 27.4305, 25.4595, 41.3672])

# For speedup calculation: speedup = T1 / Tp
parasort_speedup = parasort_times[0] / parasort_times
varsort_speedup = varsort_times[0] / varsort_times
cameo_speedup = cameo_times[0] / cameo_times[:6]  # Use first 6 threads for consistency

# Plotting
plt.figure(figsize=(10,6))
plt.plot(threads, parasort_speedup, marker='o', label='Parasort')
plt.plot(threads, varsort_speedup, marker='s', label='Varsort')
plt.plot(threads, cameo_speedup, marker='^', label='CAMEO')
plt.xlabel("Number of Threads")
plt.ylabel("Speedup")
plt.title("Speedup vs Threads for Parasort, Varsort, and CAMEO")
plt.xticks(threads)
plt.grid(True, linestyle='--', alpha=0.5)
plt.legend()
plt.show()
