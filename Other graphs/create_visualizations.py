import csv
import matplotlib.pyplot as plt
import numpy as np
import os

VIZ_FOLDER = "visualisations"
CSV_FILE = os.path.join(VIZ_FOLDER, "metrics.csv")

TREAP_COLOR = "#2E86AB"
BST_COLOR = "#A23B72"
ACCENT_COLOR = "#F18F01"

metrics = []
with open(CSV_FILE, 'r') as f:
    reader = csv.DictReader(f)
    for row in reader:
        try:
            metrics.append({
                'size': int(row['sample_size']),
                'treap_h': int(row['treap_height']),
                'bst_h': int(row['bst_height']),
                'treap_t': float(row['treap_time']),
                'bst_t': float(row['bst_time']),
                'rotations': int(row['treap_rotations']),
                'treap_eff': float(row['treap_efficiency']) if row.get('treap_efficiency') else 0,
                'bst_eff': float(row['bst_efficiency']) if row.get('bst_efficiency') else 0,
                'h_adv': float(row['height_advantage']) if row.get('height_advantage') else 0,
                's_adv': float(row['speed_advantage']) if row.get('speed_advantage') else 0,
                'optimal': float(row['optimal_height']) if row.get('optimal_height') else 0
            })
        except (ValueError, KeyError):
            continue

# sort by sample size
metrics.sort(key=lambda x: x['size'])

print("-> Loaded", len(metrics), "data points from CSV")
if len(metrics) == 0:
    print(" No data in CSV! Run data collection first:")
    print("   .\reddit_treap.exe 'C:\\Users\\sfate\\Downloads\\RC_2019-04.zst' 1000")
    print("   .\reddit_treap.exe 'C:\\Users\\sfate\\Downloads\\RC_2019-04.zst' 5000")
    print("   ... etc")
    exit(1)

print("   Sample sizes:", [m['size'] for m in metrics])

# Extract data (now sorted)
sizes = [m['size'] for m in metrics]
treap_heights = [m['treap_h'] for m in metrics]
bst_heights = [m['bst_h'] for m in metrics]
optimal = [m['optimal'] for m in metrics]
treap_times = [m['treap_t'] for m in metrics]
bst_times = [m['bst_t'] for m in metrics]
treap_eff = [m['treap_eff'] for m in metrics]
bst_eff = [m['bst_eff'] for m in metrics]
h_advantages = [m['h_adv'] for m in metrics]
s_advantages = [m['s_adv'] for m in metrics]
rotations = [m['rotations'] for m in metrics]

print("📊 Generating visualizations...\n")

# 1. Height Comparison
plt.figure(figsize=(12, 7))
plt.plot(sizes, treap_heights, marker='o', linewidth=2.5, markersize=8, 
         label='Treap', color=TREAP_COLOR)
plt.plot(sizes, bst_heights, marker='s', linewidth=2.5, markersize=8, 
         label='BST', color=BST_COLOR)
plt.plot(sizes, optimal, marker='^', linewidth=2, markersize=7, 
         label='Optimal (log₂ n)', color=ACCENT_COLOR, linestyle='--')

plt.xlabel('Sample Size (posts)', fontsize=12, fontweight='bold')
plt.ylabel('Tree Height', fontsize=12, fontweight='bold')
plt.title('Tree Height Comparison: Treap vs BST', fontsize=14, fontweight='bold')
plt.legend(fontsize=11)
plt.grid(True, alpha=0.3)
plt.xscale('log')
plt.yscale('log')

plt.tight_layout()
plt.savefig(os.path.join(VIZ_FOLDER, '01_height_comparison.png'), dpi=300, bbox_inches='tight')
print("-> Saved: 01_height_comparison.png")
plt.close()

# 2. Build Time
plt.figure(figsize=(12, 7))
plt.plot(sizes, treap_times, marker='o', linewidth=2.5, markersize=8, 
         label='Treap', color=TREAP_COLOR)
plt.plot(sizes, bst_times, marker='s', linewidth=2.5, markersize=8, 
         label='BST', color=BST_COLOR)

plt.xlabel('Sample Size (posts)', fontsize=12, fontweight='bold')
plt.ylabel('Build Time (ms)', fontsize=12, fontweight='bold')
plt.title('Build Time: Treap vs BST', fontsize=14, fontweight='bold')
plt.legend(fontsize=11)
plt.grid(True, alpha=0.3)
plt.xscale('log')
plt.yscale('log')

plt.tight_layout()
plt.savefig(os.path.join(VIZ_FOLDER, '02_build_time.png'), dpi=300, bbox_inches='tight')
print("-> Saved: 02_build_time.png")
plt.close()

# 3. Efficiency
plt.figure(figsize=(12, 7))
x = np.arange(len(sizes))
width = 0.35
plt.bar(x - width/2, treap_eff, width, label='Treap', color=TREAP_COLOR, alpha=0.8)
plt.bar(x + width/2, bst_eff, width, label='BST', color=BST_COLOR, alpha=0.8)

plt.xlabel('Sample Size (posts)', fontsize=12, fontweight='bold')
plt.ylabel('Efficiency (% of optimal)', fontsize=12, fontweight='bold')
plt.title('Tree Efficiency vs Optimal Height', fontsize=14, fontweight='bold')
plt.xticks(x, [f'{s//1000}k' if s >= 1000 else str(s) for s in sizes])
plt.legend(fontsize=11)
plt.grid(True, alpha=0.3, axis='y')
plt.yscale('log')

plt.tight_layout()
plt.savefig(os.path.join(VIZ_FOLDER, '03_efficiency.png'), dpi=300, bbox_inches='tight')
print("-> Saved: 03_efficiency.png")
plt.close()

# 4. Height Advantage
plt.figure(figsize=(12, 7))
bars = plt.bar(range(len(sizes)), h_advantages, color=ACCENT_COLOR, alpha=0.7, edgecolor='black', linewidth=1.5)

for i, (bar, val) in enumerate(zip(bars, h_advantages)):
    height_offset = max(bar.get_height() * 0.05, 0.1)
    plt.text(bar.get_x() + bar.get_width()/2, bar.get_height() + height_offset,
            f'{val:.2f}x', ha='center', va='bottom', fontsize=11, fontweight='bold')

plt.xlabel('Sample Size (posts)', fontsize=12, fontweight='bold')
plt.ylabel('Height Advantage Ratio', fontsize=12, fontweight='bold')
plt.title('Treap Height Advantage over BST', fontsize=14, fontweight='bold')
plt.xticks(range(len(sizes)), [f'{s//1000}k' if s >= 1000 else str(s) for s in sizes])
plt.grid(True, alpha=0.3, axis='y')
if max(h_advantages) > 0:
    plt.ylim(0, max(h_advantages) * 1.15)

plt.tight_layout()
plt.savefig(os.path.join(VIZ_FOLDER, '04_height_advantage.png'), dpi=300, bbox_inches='tight')
print("-> Saved: 04_height_advantage.png")
plt.close()

# 5. Speed Advantage
plt.figure(figsize=(14, 8))
bars = plt.bar(range(len(sizes)), s_advantages, color=ACCENT_COLOR, alpha=0.7, edgecolor='black', linewidth=1.5)

for i, (bar, val) in enumerate(zip(bars, s_advantages)):
    height_offset = max(bar.get_height() * 0.05, 0.1)
    plt.text(bar.get_x() + bar.get_width()/2, bar.get_height() + height_offset,
            f'{val:.2f}x', ha='center', va='bottom', fontsize=11, fontweight='bold')

plt.xlabel('Sample Size (posts)', fontsize=12, fontweight='bold')
plt.ylabel('Speed Advantage Ratio', fontsize=12, fontweight='bold')
plt.title('Treap Speed Advantage over BST', fontsize=14, fontweight='bold')
plt.xticks(range(len(sizes)), [f'{s//1000}k' if s >= 1000 else str(s) for s in sizes], fontsize=10)
plt.grid(True, alpha=0.3, axis='y')
if max(s_advantages) > 0:
    plt.ylim(0, max(s_advantages) * 1.2)

plt.tight_layout()
plt.savefig(os.path.join(VIZ_FOLDER, '05_speed_advantage.png'), dpi=300, bbox_inches='tight')
print("-> Saved: 05_speed_advantage.png")
plt.close()

# 6. Rotations
plt.figure(figsize=(12, 7))
plt.plot(sizes, rotations, marker='o', linewidth=2.5, markersize=8, color=TREAP_COLOR)

for size, rot in zip(sizes, rotations):
    plt.text(size, rot, f'{rot:,}', ha='center', va='bottom', fontsize=9)

plt.xlabel('Sample Size (posts)', fontsize=12, fontweight='bold')
plt.ylabel('Number of Rotations', fontsize=12, fontweight='bold')
plt.title('Treap Rebalancing Operations (Rotations)', fontsize=14, fontweight='bold')
plt.grid(True, alpha=0.3)
plt.xscale('log')
plt.yscale('log')

plt.tight_layout()
plt.savefig(os.path.join(VIZ_FOLDER, '06_rotations.png'), dpi=300, bbox_inches='tight')
print("-> Saved: 06_rotations.png")
plt.close()

print("\n  All visualizations generated!")
print(f" Check: {VIZ_FOLDER}/ folder")
