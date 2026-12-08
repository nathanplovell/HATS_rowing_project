import pandas as pd
import numpy as np
import matplotlib.pyplot as plt
from pathlib import Path
from scipy import stats


log_dir = Path.cwd()
log_files = [p for p in log_dir.glob('log_2026*')]

num_strokes = 20
mean, haptic_mode = [], []

for log_file in log_files:

    # --- Convert to DataFrames ---
    df = pd.read_csv(log_file)  
    df.columns = df.columns.str.strip() 

    # Skipping all files except for last trial 
    if df['ExpBlock'].max() != 2:
        continue
    
    # Extract haptic mode from subject number 
    if df['Subject'][0] % 3  == 1:
        mode = 1
    elif df['Subject'][0] % 3  == 2:
        mode = 2
    else:
        mode = 3

    haptic_mode.extend([mode] * num_strokes)
    
    # Mean error calc (between strokes 1 and 60) ---
    for i in range(1, num_strokes + 1):
        mean.append(df.loc[(df['Stroke1'] == i), 'RollErr2'].mean())


main_df = pd.DataFrame({
    'HapticMode': haptic_mode,
    'MeanErr': mean
})


# Check for normal distribution before performing ANOVA
for j in range(1, 4):
    _, p_value = stats.shapiro(main_df.loc[main_df['HapticMode'] == j, 'MeanErr'])

    if p_value > 0.05:
        print(f"Haptic mode {j}: data looks normal (p-value: {p_value:.4f})")
    else:
        print(f"Haptic mode {j}: data does not look normal (p-value: {p_value:.4f})")


# ANOVA test
f_stat, p_value = stats.f_oneway(main_df.loc[main_df['HapticMode'] == 1, 'MeanErr'], 
                                 main_df.loc[main_df['HapticMode'] == 2, 'MeanErr'], 
                                 main_df.loc[main_df['HapticMode'] == 3, 'MeanErr'])

print(f"F-statistic: {f_stat:.4f}, p-value: {p_value:.4f}")

if p_value < 0.05:
    print(f"ANOVA test returns significant difference (p_value: {p_value:.4f})")

    # Run Tukey test if ANOVA test is cleared
    res = stats.tukey_hsd(main_df.loc[main_df['HapticMode'] == 1, 'MeanErr'], 
                          main_df.loc[main_df['HapticMode'] == 2, 'MeanErr'], 
                          main_df.loc[main_df['HapticMode'] == 3, 'MeanErr'])
    print(res)
    print(res.confidence_interval(confidence_level=0.95))


# --- Plotting ---

g = main_df.groupby('HapticMode').cumcount()
ax = (
    main_df.set_index(['HapticMode', g])['MeanErr']
    .unstack()
    .plot.bar(rot=0)
)

ax.set_ylabel('Mean Error')
ax.set_xlabel('Haptic Mode')
ax.legend(title='Stroke')  # Or ax.get_legend().remove() to hide it
plt.tight_layout()
plt.show()

