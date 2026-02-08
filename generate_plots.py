import pandas as pd
import matplotlib.pyplot as plt
import matplotlib
import numpy as np

matplotlib.use('Agg')
plt.rcParams['figure.figsize'] = (12, 7)
plt.rcParams['font.size'] = 12

DATA_DIR = '/home/claude/A3_HyperLogLog/data'
PLOT_DIR = '/home/claude/A3_HyperLogLog/plots'

# ============================================
# График №1: Сравнение оценки Nt и F0
# ============================================
df1 = pd.read_csv(f'{DATA_DIR}/graph1_data.csv')

fig, ax = plt.subplots(figsize=(12, 7))
ax.plot(df1['step'], df1['exact_F0'], 'b-o', linewidth=2, markersize=6, label='Exact $F_0^t$')
ax.plot(df1['step'], df1['hll_estimate'], 'r--s', linewidth=2, markersize=6, label='HyperLogLog $N_t$')
ax.plot(df1['step'], df1['hll_plus_estimate'], 'g-.^', linewidth=2, markersize=5, label='HyperLogLog++ $N_t$')

ax.set_xlabel('Step (moment of time $t$)', fontsize=14)
ax.set_ylabel('Number of unique elements', fontsize=14)
ax.set_title('Graph 1: HyperLogLog Estimate vs Exact Count ($B=14$, stream=200K)', fontsize=15)
ax.legend(fontsize=12)
ax.grid(True, alpha=0.3)

plt.tight_layout()
plt.savefig(f'{PLOT_DIR}/graph1_estimate_vs_exact.png', dpi=150)
plt.close()
print("Graph 1 saved")

# ============================================
# График №2: Статистики оценки (среднее + σ)
# ============================================
df2 = pd.read_csv(f'{DATA_DIR}/graph2_data.csv')

fig, ax = plt.subplots(figsize=(12, 7))

ax.plot(df2['step'], df2['mean_exact'], 'b-o', linewidth=2, markersize=6, label='Mean Exact $F_0^t$')

# HLL средняя + область неопределённости
ax.plot(df2['step'], df2['mean_hll'], 'r--s', linewidth=2, markersize=5, label='$E(N_t)$ HLL')
ax.fill_between(df2['step'], 
                df2['mean_hll'] - df2['std_hll'], 
                df2['mean_hll'] + df2['std_hll'], 
                alpha=0.2, color='red', label='$E(N_t) \pm \sigma_{N_t}$ HLL')

# HLL++ средняя + область неопределённости
ax.plot(df2['step'], df2['mean_hll_plus'], 'g-.^', linewidth=2, markersize=5, label='$E(N_t)$ HLL++')
ax.fill_between(df2['step'], 
                df2['mean_hll_plus'] - df2['std_hll_plus'], 
                df2['mean_hll_plus'] + df2['std_hll_plus'], 
                alpha=0.15, color='green', label='$E(N_t) \pm \sigma_{N_t}$ HLL++')

ax.set_xlabel('Step (moment of time $t$)', fontsize=14)
ax.set_ylabel('Number of unique elements', fontsize=14)
ax.set_title('Graph 2: HLL Statistics over 10 streams ($B=14$, stream=200K)', fontsize=15)
ax.legend(fontsize=10, loc='upper left')
ax.grid(True, alpha=0.3)

plt.tight_layout()
plt.savefig(f'{PLOT_DIR}/graph2_statistics.png', dpi=150)
plt.close()
print("Graph 2 saved")

# ============================================
# График №3: Анализ по разным B
# ============================================
dfb = pd.read_csv(f'{DATA_DIR}/b_analysis.csv')

fig, (ax1, ax2) = plt.subplots(1, 2, figsize=(16, 7))

# Относительная ошибка vs теоретическая
ax1.semilogy(dfb['B'], dfb['relative_error'], 'ro-', linewidth=2, markersize=8, label='Empirical error')
ax1.semilogy(dfb['B'], dfb['theoretical_error_104'], 'b--', linewidth=2, label='$1.04 / \sqrt{2^B}$')
ax1.semilogy(dfb['B'], dfb['theoretical_error_130'], 'g-.', linewidth=2, label='$1.3 / \sqrt{2^B}$')
ax1.set_xlabel('B (index bits)', fontsize=14)
ax1.set_ylabel('Relative error', fontsize=14)
ax1.set_title('Relative Error vs B', fontsize=15)
ax1.legend(fontsize=12)
ax1.grid(True, alpha=0.3, which='both')

# Память
ax2.plot(dfb['B'], dfb['memory_standard'], 'b-o', linewidth=2, markersize=8, label='Standard (8 bit/reg)')
ax2.plot(dfb['B'], dfb['memory_compact'], 'r--s', linewidth=2, markersize=8, label='Compact (6 bit/reg)')
ax2.set_xlabel('B (index bits)', fontsize=14)
ax2.set_ylabel('Memory (bytes)', fontsize=14)
ax2.set_title('Memory Usage vs B', fontsize=15)
ax2.set_yscale('log')
ax2.legend(fontsize=12)
ax2.grid(True, alpha=0.3, which='both')

plt.tight_layout()
plt.savefig(f'{PLOT_DIR}/graph3_b_analysis.png', dpi=150)
plt.close()
print("Graph 3 saved")

# ============================================
# График №4: Распределение хеш-функции
# ============================================
dfh = pd.read_csv(f'{DATA_DIR}/hash_distribution.csv')

fig, ax = plt.subplots(figsize=(14, 5))
ax.bar(dfh['bucket'], dfh['count'], color='steelblue', alpha=0.7, width=1.0)
expected = dfh['count'].sum() / len(dfh)
ax.axhline(y=expected, color='red', linestyle='--', linewidth=2, label=f'Expected ({expected:.0f})')
ax.set_xlabel('Bucket', fontsize=14)
ax.set_ylabel('Count', fontsize=14)
ax.set_title('Hash Function Distribution (FNV-1a + fmix, 256 buckets, 100K strings)', fontsize=15)
ax.legend(fontsize=12)
ax.grid(True, alpha=0.3, axis='y')

plt.tight_layout()
plt.savefig(f'{PLOT_DIR}/graph4_hash_distribution.png', dpi=150)
plt.close()
print("Graph 4 saved")

# ============================================
# График №5: Сводная ошибка по размерам потоков
# ============================================
dfe = pd.read_csv(f'{DATA_DIR}/error_summary.csv')

fig, ax = plt.subplots(figsize=(10, 6))
x = np.arange(len(dfe))
width = 0.25

ax.bar(x - width, dfe['hll_rel_error'] * 100, width, label='HLL', color='steelblue', alpha=0.8)
ax.bar(x, dfe['hll_plus_rel_error'] * 100, width, label='HLL++', color='green', alpha=0.8)
ax.bar(x + width, dfe['hll_compact_rel_error'] * 100, width, label='HLL Compact', color='orange', alpha=0.8)

# Теоретическая граница
theo = 1.04 / np.sqrt(2**14) * 100
ax.axhline(y=theo, color='red', linestyle='--', linewidth=2, label=f'Theoretical 1σ ({theo:.2f}%)')

ax.set_xlabel('Stream size', fontsize=14)
ax.set_ylabel('Relative error (%)', fontsize=14)
ax.set_title('Relative Error by Stream Size ($B=14$)', fontsize=15)
ax.set_xticks(x)
ax.set_xticklabels([f'{int(s/1000)}K' for s in dfe['stream_size']])
ax.legend(fontsize=11)
ax.grid(True, alpha=0.3, axis='y')

plt.tight_layout()
plt.savefig(f'{PLOT_DIR}/graph5_error_summary.png', dpi=150)
plt.close()
print("Graph 5 saved")

print("\nAll graphs generated successfully!")
