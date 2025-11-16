import matplotlib.pyplot as plt
import pandas as pd
import numpy as np

data = pd.read_csv('../data/A3_results.csv')

fig, axes = plt.subplots(2, 2, figsize=(16, 12))
fig.suptitle('A3: Анализ QUICKSORT vs INTROSORT', fontsize=16, fontweight='bold')

categories = ['Random', 'Reverse', 'AlmostSorted']
category_names = {'Random': 'Случайные', 'Reverse': 'Обратный порядок', 'AlmostSorted': 'Почти отсортированные'}
colors = ['#1f77b4', '#ff7f0e', '#2ca02c']

ax1 = axes[0, 0]
for idx, category in enumerate(categories):
    cat_data = data[data['Category'] == category]
    ax1.plot(cat_data['Size'], cat_data['StandardQuickSort'],
             label=f'{category_names[category]} - QuickSort', linewidth=2, linestyle='--',
             alpha=0.7, color=colors[idx])
    ax1.plot(cat_data['Size'], cat_data['IntroSort'],
             label=f'{category_names[category]} - IntroSort', linewidth=2,
             alpha=0.9, color=colors[idx])

ax1.set_xlabel('Размер массива', fontsize=11)
ax1.set_ylabel('Время (мс)', fontsize=11)
ax1.set_title('Сравнение времени: QuickSort vs IntroSort', fontsize=12, fontweight='bold')
ax1.legend(fontsize=9)
ax1.grid(True, alpha=0.3)

ax2 = axes[0, 1]
for idx, category in enumerate(categories):
    cat_data = data[data['Category'] == category]
    speedup = cat_data['StandardQuickSort'] / cat_data['IntroSort']
    ax2.plot(cat_data['Size'], speedup, label=category_names[category],
             linewidth=2, alpha=0.8, color=colors[idx])

ax2.axhline(y=1.0, color='black', linestyle='--', linewidth=1.5, alpha=0.5, label='Без ускорения')
ax2.set_xlabel('Размер массива', fontsize=11)
ax2.set_ylabel('Ускорение (QuickSort/IntroSort)', fontsize=11)
ax2.set_title('Анализ ускорения по категориям', fontsize=12, fontweight='bold')
ax2.legend(fontsize=10)
ax2.grid(True, alpha=0.3)

ax3 = axes[1, 0]
for idx, category in enumerate(categories):
    cat_data = data[data['Category'] == category]
    time_diff = cat_data['IntroSort'] - cat_data['StandardQuickSort']
    ax3.plot(cat_data['Size'], time_diff, label=category_names[category],
             linewidth=2, alpha=0.8, color=colors[idx])

ax3.axhline(y=0, color='black', linestyle='--', linewidth=1.5, alpha=0.5, label='Равное время')
ax3.set_xlabel('Размер массива', fontsize=11)
ax3.set_ylabel('Разница времени (мс)', fontsize=11)
ax3.set_title('Разница времени: IntroSort - QuickSort', fontsize=12, fontweight='bold')
ax3.legend(fontsize=10)
ax3.grid(True, alpha=0.3)

ax4 = axes[1, 1]
avg_times_quick = []
avg_times_intro = []

for category in categories:
    cat_data = data[data['Category'] == category]
    avg_times_quick.append(cat_data['StandardQuickSort'].mean())
    avg_times_intro.append(cat_data['IntroSort'].mean())

x = np.arange(len(categories))
width = 0.35

bars1 = ax4.bar(x - width/2, avg_times_quick, width, label='QuickSort',
                alpha=0.8, color='#ff7f0e')
bars2 = ax4.bar(x + width/2, avg_times_intro, width, label='IntroSort',
                alpha=0.8, color='#2ca02c')

ax4.set_xlabel('Категория', fontsize=11)
ax4.set_ylabel('Среднее время (мс)', fontsize=11)
ax4.set_title('Среднее время по категориям', fontsize=12, fontweight='bold')
ax4.set_xticks(x)
ax4.set_xticklabels([category_names[cat] for cat in categories])
ax4.legend(fontsize=10)
ax4.grid(True, alpha=0.3, axis='y')

for bars in [bars1, bars2]:
    for bar in bars:
        height = bar.get_height()
        ax4.text(bar.get_x() + bar.get_width()/2., height,
                f'{height:.2f}', ha='center', va='bottom', fontsize=8)

plt.tight_layout()
plt.savefig('../graphs/A3_analysis.png', dpi=300, bbox_inches='tight')
print("Graph saved to ../graphs/A3_analysis.png")

fig2, axes2 = plt.subplots(1, 3, figsize=(18, 5))
fig2.suptitle('A3: Детальное сравнение по категориям', fontsize=16, fontweight='bold')

for idx, category in enumerate(categories):
    ax = axes2[idx]
    cat_data = data[data['Category'] == category]

    ax.plot(cat_data['Size'], cat_data['StandardQuickSort'],
            label='QuickSort', linewidth=2, color='#ff7f0e', marker='o',
            markersize=2, alpha=0.7)
    ax.plot(cat_data['Size'], cat_data['IntroSort'],
            label='IntroSort', linewidth=2, color='#2ca02c', marker='s',
            markersize=2, alpha=0.7)

    ax.set_xlabel('Размер массива', fontsize=11)
    ax.set_ylabel('Время (мс)', fontsize=11)
    ax.set_title(f'{category_names[category]}', fontsize=12, fontweight='bold')
    ax.legend(fontsize=10)
    ax.grid(True, alpha=0.3)

plt.tight_layout()
plt.savefig('../graphs/A3_categories.png', dpi=300, bbox_inches='tight')
print("Category graphs saved to ../graphs/A3_categories.png")

fig3, ax = plt.subplots(figsize=(12, 6))

random_data = data[data['Category'] == 'Random']
ax.plot(random_data['Size'], random_data['StandardQuickSort'],
        label='Стандартный QuickSort', linewidth=2, color='#ff7f0e', alpha=0.7)
ax.plot(random_data['Size'], random_data['IntroSort'],
        label='IntroSort (Гибридный)', linewidth=2, color='#2ca02c', alpha=0.9)

ax.set_xlabel('Размер массива', fontsize=12)
ax.set_ylabel('Время (мс)', fontsize=12)
ax.set_title('Случайные данные: Стабильность QuickSort vs IntroSort', fontsize=14, fontweight='bold')
ax.legend(fontsize=11)
ax.grid(True, alpha=0.3)
plt.tight_layout()
plt.savefig('../graphs/A3_stability.png', dpi=300, bbox_inches='tight')
print("Stability graph saved to ../graphs/A3_stability.png")

print("\n=== A3 STATISTICS ===")
print("\nAverage times by category:")
for i, category in enumerate(categories):
    cat_data = data[data['Category'] == category]
    avg_quick = cat_data['StandardQuickSort'].mean()
    avg_intro = cat_data['IntroSort'].mean()
    speedup = avg_quick / avg_intro

    print(f"\n{category}:")
    print(f"  QuickSort avg: {avg_quick:.2f} ms")
    print(f"  IntroSort avg: {avg_intro:.2f} ms")
    print(f"  Speedup: {speedup:.4f}x")

    if speedup > 1:
        print(f"  IntroSort is {(speedup-1)*100:.2f}% faster")
    else:
        print(f"  QuickSort is {(1/speedup-1)*100:.2f}% faster")

print("\n=== OVERALL ===")
overall_quick = data['StandardQuickSort'].mean()
overall_intro = data['IntroSort'].mean()
overall_speedup = overall_quick / overall_intro

print(f"Overall QuickSort avg: {overall_quick:.2f} ms")
print(f"Overall IntroSort avg: {overall_intro:.2f} ms")
print(f"Overall speedup: {overall_speedup:.4f}x")

if overall_speedup > 1:
    print(f"IntroSort is {(overall_speedup-1)*100:.2f}% faster on average")
else:
    print(f"QuickSort is {(1/overall_speedup-1)*100:.2f}% faster on average")
