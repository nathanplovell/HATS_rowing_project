import pandas as pd
import numpy as np
import matplotlib.pyplot as plt
from pathlib import Path

log_dir = Path.cwd()
cam_file = log_dir / "log_2026-12-08_10-37-29.csv"
no_cam_file = log_dir / "no_camera_test.csv"
# no_cam_file = log_dir / "log_2026-12-08_13-33-18.csv"
log_files = [cam_file, no_cam_file]

fig, ax = plt.subplots(2, 1, figsize=(11, 7))
labels = ["Live Camera", "No Camera"]

for i, log_file in enumerate(log_files):

    # Convert to DataFrames 
    df = pd.read_csv(log_file)  
    df.columns = df.columns.str.strip() 

    # Extract haptic mode
    haptic_mode = df['HapticMode'].max()

    # Calculate average error of every stroke
    num_strokes = 20
    stroke_err = np.zeros(num_strokes)

    for j in range(1, num_strokes + 1):
        stroke_err[j-1] = df.loc[(df['Stroke1'] == j), 'RollErr2'].mean()

    # Plotting 
    time_min = df.loc[df['Stroke1'] == 1, 'RelativeTime2'].min()
    time_max = df.loc[df['Stroke1'] == num_strokes, 'RelativeTime2'].max()


    # Total error over time
    ax[0].plot(df.loc[(df['RelativeTime2'] > time_min) & (df['RelativeTime2'] < time_max), 'RelativeTime2'], 
               df.loc[(df['RelativeTime2'] > time_min) & (df['RelativeTime2'] < time_max), 'RollErr2'], label=labels[i])
    ax[0].set_xlabel('Time (seconds)')
    ax[0].set_ylabel('Position (rad)')
    ax[0].set_title(f'Roll Error')
    ax[0].grid(True)
    ax[0].legend()
    
    # Averaged error per stroke
    ax[1].scatter(np.arange(num_strokes), stroke_err, label=labels[i])
    ax[1].set_xlabel('Stroke')
    ax[1].set_ylabel('Error (rad)')
    ax[1].set_title(f'Mean Error Per Stroke')
    ax[1].grid(True)
    ax[1].legend()

plt.tight_layout()
plt.show()