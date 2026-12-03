import pandas as pd
import matplotlib.pyplot as plt
from pathlib import Path

log_dir = Path.cwd()
log_file = max(
    (p for p in log_dir.glob('log_2026*')),
    key=lambda p: p.stat().st_mtime,
)
print(f"Using file: {log_file}")

# --- Convert to DataFrames ---
df = pd.read_csv(log_file, skiprows=1)
df.columns = df.columns.str.strip() 

# --- Extract haptic mode
haptic_mode = df['HapticMode'].max()


# --- Plotting ---
fig, ax = plt.subplots(2, 1, figsize=(11, 7))

ax[0].plot(df['RelativeTime1'], df['RollErr1'], label="Lambda 1 Error")
ax[0].plot(df['RelativeTime2'], df['RollErr2'], label="Lambda 2 Error")

ax[0].set_xlabel('Time (seconds)')
ax[0].set_ylabel('Position (rad)')
ax[0].set_title(f'Roll Error w/ Haptic Mode {haptic_mode}')
ax[0].grid(True)
ax[0].legend()

plt.tight_layout()
plt.show()