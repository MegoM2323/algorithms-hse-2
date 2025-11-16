import matplotlib.pyplot as plt
import pandas as pd
import numpy as np

data = pd.read_csv('../data/A2_results.csv')

fig, axes = plt.subplots(2, 2, figsize=(16, 12))
fig.suptitle('A2: Анализ MERGE SORT vs MERGE+INSERTION SORT', fontsize=16, fontweight='bold')

categories = ['Random', 'Reverse', 'AlmostSorted']
colors = ['#1f77b4', '#ff7f0e', '#2ca02c', '#d62728', '#9467bd', '#8c564b', '#e377c2']

ax1 = axes[0, 0]
random_data = data[data['Category'] == 'Random']
ax1.plot(random_data['Size'], random_data['StandardMerge'], label='Стандартный MERGE', linewidth=2, color='black')
for i, threshold in enumerate([5, 10, 15, 20, 30, 50]):
    col_name = f'Hybrid_T{threshold}'
    ax1.plot(random_data['Size'], random_data[col_name], label=f'Гибридный T={threshold}',
             linewidth=1.5, alpha=0.7, color=colors[i])
ax1.set_xlabel('Размер массива', fontsize=11)
ax1.set_ylabel('Время (мс)', fontsize=11)
ax1.set_title('Случайные данные: Сравнение времени', fontsize=12, fontweight='bold')
ax1.legend(fontsize=9)
ax1.grid(True, alpha=0.3)

ax2 = axes[0, 1]
for i, threshold in enumerate([5, 10, 15, 20, 30, 50]):
    col_name = f'Hybrid_T{threshold}'
    speedup = random_data['StandardMerge'] / random_data[col_name]
    ax2.plot(random_data['Size'], speedup, label=f'T={threshold}',
             linewidth=1.5, alpha=0.8, color=colors[i])
ax2.axhline(y=1.0, color='black', linestyle='--', linewidth=1, alpha=0.5, label='Без ускорения')
ax2.set_xlabel('Размер массива', fontsize=11)
ax2.set_ylabel('Ускорение (Стандартный/Гибридный)', fontsize=11)
ax2.set_title('Случайные данные: Анализ ускорения', fontsize=12, fontweight='bold')
ax2.legend(fontsize=9)
ax2.grid(True, alpha=0.3)

ax3 = axes[1, 0]
category_names = {'Random': 'Случайные', 'Reverse': 'Обратный порядок', 'AlmostSorted': 'Почти отсортированные'}
for category in categories:
    cat_data = data[data['Category'] == category]
    ax3.plot(cat_data['Size'], cat_data['StandardMerge'],
             label=f'{category_names[category]} - Стандартный', linewidth=2, linestyle='--', alpha=0.7)
    ax3.plot(cat_data['Size'], cat_data['Hybrid_T15'],
             label=f'{category_names[category]} - Гибридный T=15', linewidth=2, alpha=0.9)
ax3.set_xlabel('Размер массива', fontsize=11)
ax3.set_ylabel('Время (мс)', fontsize=11)
ax3.set_title('Сравнение категорий (Порог=15)', fontsize=12, fontweight='bold')
ax3.legend(fontsize=9)
ax3.grid(True, alpha=0.3)

ax4 = axes[1, 1]
thresholds = [5, 10, 15, 20, 30, 50]
avg_speedups = []

for threshold in thresholds:
    col_name = f'Hybrid_T{threshold}'
    speedups = []
    for category in categories:
        cat_data = data[data['Category'] == category]
        speedup = (cat_data['StandardMerge'] / cat_data[col_name]).mean()
        speedups.append(speedup)
    avg_speedups.append(np.mean(speedups))

ax4.bar(range(len(thresholds)), avg_speedups, color=colors[:len(thresholds)], alpha=0.8)
ax4.axhline(y=1.0, color='red', linestyle='--', linewidth=2, label='Без улучшения')
ax4.set_xlabel('Порог', fontsize=11)
ax4.set_ylabel('Среднее ускорение', fontsize=11)
ax4.set_title('Среднее ускорение по порогу', fontsize=12, fontweight='bold')
ax4.set_xticks(range(len(thresholds)))
ax4.set_xticklabels([f'T={t}' for t in thresholds])
ax4.legend(fontsize=9)
ax4.grid(True, alpha=0.3, axis='y')

for i, v in enumerate(avg_speedups):
    ax4.text(i, v + 0.01, f'{v:.3f}', ha='center', va='bottom', fontsize=9)

plt.tight_layout()
plt.savefig('../graphs/A2_analysis.png', dpi=300, bbox_inches='tight')
print("Graph saved to ../graphs/A2_analysis.png")

fig2, axes2 = plt.subplots(1, 3, figsize=(18, 5))
fig2.suptitle('A2: Детальный анализ по категориям', fontsize=16, fontweight='bold')

for idx, category in enumerate(categories):
    ax = axes2[idx]
    cat_data = data[data['Category'] == category]

    ax.plot(cat_data['Size'], cat_data['StandardMerge'],
            label='Стандартный MERGE', linewidth=2, color='black')

    for i, threshold in enumerate([5, 10, 15, 20, 30, 50]):
        col_name = f'Hybrid_T{threshold}'
        ax.plot(cat_data['Size'], cat_data[col_name],
                label=f'Гибридный T={threshold}', linewidth=1.5, alpha=0.7, color=colors[i])

    ax.set_xlabel('Размер массива', fontsize=11)
    ax.set_ylabel('Время (мс)', fontsize=11)
    ax.set_title(f'{category_names[category]}', fontsize=12, fontweight='bold')
    ax.legend(fontsize=8)
    ax.grid(True, alpha=0.3)

plt.tight_layout()
plt.savefig('../graphs/A2_categories.png', dpi=300, bbox_inches='tight')
print("Category graphs saved to ../graphs/A2_categories.png")

print("\n=== A2 STATISTICS ===")
print("\nAverage Speedup by Threshold (across all categories):")
for i, threshold in enumerate(thresholds):
    print(f"  T={threshold:2d}: {avg_speedups[i]:.4f}x")

print("\nBest threshold: T={}".format(thresholds[np.argmax(avg_speedups)]))
print(f"Maximum average speedup: {max(avg_speedups):.4f}x")

print("\nSpeedup by Category (for optimal T=15):")
for category in categories:
    cat_data = data[data['Category'] == category]
    speedup = (cat_data['StandardMerge'] / cat_data['Hybrid_T15']).mean()
    print(f"  {category:12s}: {speedup:.4f}x")
