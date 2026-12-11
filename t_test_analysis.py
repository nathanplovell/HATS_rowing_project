import pandas as pd
import numpy as np
import matplotlib.pyplot as plt
import seaborn as sns
from pathlib import Path
from scipy import stats



log_dir = Path.cwd()
log_files = [p for p in log_dir.glob('log_2026*')]

num_strokes = 20
mean, haptic_mode, exp_block = [], [], []

for i, log_file in enumerate(log_files):

    # Convert to DataFrames 
    df = pd.read_csv(log_file)  
    df.columns = df.columns.str.strip() 

    if df['Subject'].max() == 5:
        continue

    # Skip training modes, label pre and post test
    if df['ExpBlock'].max() == 1:
        continue
    exp_block.extend([df['ExpBlock'].max()] * num_strokes)


    # Extract haptic mode from subject number 
    if df['Subject'][0] % 3  == 1:
        mode = 0
    elif df['Subject'][0] % 3  == 2:
        mode = 1
    else:
        mode = 2
    haptic_mode.extend([mode] * num_strokes)


    # Mean error calc for each stroke
    for i in range(1, num_strokes + 1):
        mean.append((df.loc[(df['Stroke1'] == i), 'RollErr2'].mean()))


main_df = pd.DataFrame({
    'HapticMode': haptic_mode,
    'MeanErr': mean,
    'ExpBlock': exp_block
})


# Check for normal distribution before performing t-test
for i in range(3):
    _, p_value = stats.shapiro(main_df.loc[main_df['HapticMode'] == i, 'MeanErr'])

    if p_value > 0.05:
        print(f"Haptic mode {i}: data looks normal (p-value: {p_value:.4f})")
    else:
        print(f"Haptic mode {i}: data does not look normal (p-value: {p_value:.4f})")

    # Paired t-test
    t_stat, p_value = stats.ttest_rel(main_df.loc[(main_df['HapticMode'] == i) & (main_df['ExpBlock'] == 2), 'MeanErr'], 
                                      main_df.loc[(main_df['HapticMode'] == i) & (main_df['ExpBlock'] == 0), 'MeanErr'])
    print(f"F-statistic: {t_stat:.4f}, p-value: {p_value:.4f}")


custom_labels = {
    0: 'Pre-test',
    2: 'Post-test'
}

# ax = (
#     main_df.groupby(['HapticMode', 'ExpBlock'])['MeanErr']
#     .mean()
#     .unstack()
#     .rename(columns=custom_labels)
#     .plot.bar(rot=0)
# )

# ax.set_ylabel('Mean Error')
# ax.set_xlabel('Haptic Mode')
# ax.legend(title='Exp Block')
# plt.tight_layout()
# plt.show()



# fig, ax = plt.subplots()

# # Plot the group mean bars
# sns.barplot(
#     data=main_df, x='HapticMode', y='MeanErr', hue='ExpBlock',
#     errorbar=None, alpha=0.6, ax=ax
# )

# # Overlay each individual row as a point aligned with its subgrouped bar
# sns.stripplot(
#     data=main_df, x='HapticMode', y='MeanErr', hue='ExpBlock',
#     dodge=True, jitter=False, color='black', size=6, legend=False, ax=ax
# )

# # Apply custom legend labels
# handles, labels = ax.get_legend_handles_labels()
# ax.legend(handles, [custom_labels.get(int(l), l) for l in labels], title='Experiment Phase')

# ax.set_ylabel('Mean Error')
# ax.set_xlabel('Haptic Mode')
# plt.tight_layout()
# plt.show()

fig, ax = plt.subplots(figsize=(8, 5))

# Violin plot
sns.violinplot(
    data=main_df,
    x='HapticMode',
    y='MeanErr',
    hue='ExpBlock',
    split=False,
    inner='quart',
    dodge=True,
    cut=0,
    alpha=0.6,
    ax=ax
)

# Overlay individual observations
sns.stripplot(
    data=main_df,
    x='HapticMode',
    y='MeanErr',
    hue='ExpBlock',
    dodge=True,
    jitter=0.08,
    color='black',
    size=4,
    alpha=0.7,
    legend=False,
    ax=ax
)

# Custom legend labels
handles, labels = ax.get_legend_handles_labels()
ax.legend(
    handles[:2],
    [custom_labels.get(int(l), l) for l in labels[:2]],
    title='Experiment Phase'
)

ax.set_ylabel('Mean Error')
ax.set_xlabel('Haptic Mode')
ax.set_xticks([0, 1, 2])
ax.set_xticklabels(['Mode 0', 'Mode 1', 'Mode 2'])

plt.tight_layout()
plt.show()
