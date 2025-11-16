import matplotlib.pyplot as plt
import pandas as pd
import numpy as np

data = pd.read_csv('../data/A1_results.csv')

fig, ((ax1, ax2), (ax3, ax4)) = plt.subplots(2, 2, figsize=(14, 10))

ax1.plot(data['NumPoints'], data['WideApproach'], label='Широкая область', alpha=0.7, linewidth=2)
ax1.plot(data['NumPoints'], data['NarrowApproach'], label='Узкая область', alpha=0.7, linewidth=2)
ax1.axhline(y=0.944517, color='r', linestyle='--', label='Точное решение', linewidth=2)
ax1.set_xlabel('Количество точек (N)', fontsize=11)
ax1.set_ylabel('Оценка площади', fontsize=11)
ax1.set_title('Оценка методом Монте-Карло vs Количество точек', fontsize=12, fontweight='bold')
ax1.legend()
ax1.grid(True, alpha=0.3)

ax2.plot(data['NumPoints'], data['WideError'], label='Ошибка широкой области', alpha=0.7, linewidth=2, color='orange')
ax2.plot(data['NumPoints'], data['NarrowError'], label='Ошибка узкой области', alpha=0.7, linewidth=2, color='green')
ax2.set_xlabel('Количество точек (N)', fontsize=11)
ax2.set_ylabel('Абсолютная ошибка', fontsize=11)
ax2.set_title('Ошибка аппроксимации vs Количество точек', fontsize=12, fontweight='bold')
ax2.legend()
ax2.grid(True, alpha=0.3)
ax2.set_yscale('log')

ax3.scatter(data['NumPoints'], data['WideError'], label='Широкая область', alpha=0.5, s=10)
ax3.scatter(data['NumPoints'], data['NarrowError'], label='Узкая область', alpha=0.5, s=10)
ax3.set_xlabel('Количество точек (N)', fontsize=11)
ax3.set_ylabel('Абсолютная ошибка', fontsize=11)
ax3.set_title('Сравнение распределения ошибок', fontsize=12, fontweight='bold')
ax3.legend()
ax3.grid(True, alpha=0.3)

window_size = 20
wide_rolling = pd.Series(data['WideError']).rolling(window=window_size).mean()
narrow_rolling = pd.Series(data['NarrowError']).rolling(window=window_size).mean()

ax4.plot(data['NumPoints'], wide_rolling, label='Широкая область (скользящее среднее)', linewidth=2)
ax4.plot(data['NumPoints'], narrow_rolling, label='Узкая область (скользящее среднее)', linewidth=2)
ax4.set_xlabel('Количество точек (N)', fontsize=11)
ax4.set_ylabel('Средняя ошибка', fontsize=11)
ax4.set_title(f'Скользящее среднее ошибки (окно={window_size})', fontsize=12, fontweight='bold')
ax4.legend()
ax4.grid(True, alpha=0.3)

plt.tight_layout()
plt.savefig('../graphs/A1_analysis.png', dpi=300, bbox_inches='tight')
print("Graph saved to ../graphs/A1_analysis.png")

fig2, ax = plt.subplots(figsize=(10, 6))
ax.plot(data['NumPoints'], data['WideApproach'], label='Оценка широкой области', alpha=0.7, linewidth=2)
ax.axhline(y=0.944517, color='r', linestyle='--', label='Точное решение', linewidth=2)
ax.fill_between(data['NumPoints'], 0.944517 - 0.01, 0.944517 + 0.01, alpha=0.2, color='red', label='±0.01 допуск')
ax.set_xlabel('Количество точек (N)', fontsize=12)
ax.set_ylabel('Оценка площади', fontsize=12)
ax.set_title('Сходимость метода Монте-Карло (широкая область)', fontsize=14, fontweight='bold')
ax.legend()
ax.grid(True, alpha=0.3)
plt.tight_layout()
plt.savefig('../graphs/A1_convergence.png', dpi=300, bbox_inches='tight')
print("Convergence graph saved to ../graphs/A1_convergence.png")

print("\n=== STATISTICS ===")
print(f"Wide approach - Mean error: {data['WideError'].mean():.6f}")
print(f"Wide approach - Std error: {data['WideError'].std():.6f}")
print(f"Narrow approach - Mean error: {data['NarrowError'].mean():.6f}")
print(f"Narrow approach - Std error: {data['NarrowError'].std():.6f}")
print(f"\nBest wide estimate: {data.loc[data['WideError'].idxmin(), 'WideApproach']:.6f} at N={data.loc[data['WideError'].idxmin(), 'NumPoints']}")
print(f"Best narrow estimate: {data.loc[data['NarrowError'].idxmin(), 'NarrowApproach']:.6f} at N={data.loc[data['NarrowError'].idxmin(), 'NumPoints']}")
