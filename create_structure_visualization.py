#!/usr/bin/env python3
"""
Professional Tree Structure Visualization
Generates clean, hierarchical visualizations of Treap and BST structures.
"""

import json
import matplotlib.pyplot as plt
from matplotlib.patches import Circle
from collections import deque, defaultdict
import math

def get_score_color(score, max_score):
    """Map score to color gradient"""
    if max_score == 0:
        return '#4D96FF'
    ratio = score / max_score
    if ratio >= 0.8:
        return '#FF4444'      # Red
    elif ratio >= 0.6:
        return '#FF8C00'      # Orange
    elif ratio >= 0.4:
        return '#FFD700'      # Yellow
    elif ratio >= 0.2:
        return '#FFA500'      # Orange-Yellow
    else:
        return '#4D96FF'      # Blue

def build_levels(nodes, root_id, max_depth=5):
    """Build BFS levels up to max_depth"""
    q = deque()
    levels = defaultdict(list)
    seen = set()
    
    if not root_id or root_id not in nodes:
        return levels
    
    q.append((root_id, 0))
    seen.add(root_id)
    
    while q:
        nid, depth = q.popleft()
        if depth >= max_depth:
            continue
        levels[depth].append(nid)
        node = nodes.get(nid, {})
        
        left = node.get('left')
        right = node.get('right')
        
        if left and left not in seen and left in nodes:
            seen.add(left)
            q.append((left, depth + 1))
        if right and right not in seen and right in nodes:
            seen.add(right)
            q.append((right, depth + 1))
    
    return levels

def calculate_positions(levels, h_spacing=3.0, v_spacing=4.0):
    """Calculate x,y positions for all nodes in levels"""
    positions = {}
    
    for depth in sorted(levels.keys()):
        row = levels[depth]
        n = len(row)
        
        if n == 0:
            continue
        
        # Calculate total width for this level
        total_width = (n - 1) * h_spacing
        start_x = -total_width / 2.0
        
        # Assign positions
        for i, nid in enumerate(row):
            x = start_x + i * h_spacing
            y = -depth * v_spacing
            positions[nid] = (x, y, depth)
    
    return positions

def visualize_tree(tree_data, output_file, title):
    """Create professional tree visualization"""
    if not tree_data:
        return
    
    nodes = tree_data.get('nodes', {})
    root_id = tree_data.get('root')
    rotations = tree_data.get('rotations', 0)
    
    if not root_id or root_id not in nodes:
        print(f"  [WARNING] Invalid tree: root not found")
        return
    
    # Build hierarchy limited to 5 levels
    levels = build_levels(nodes, root_id, max_depth=5)
    
    if not levels:
        print(f"  [WARNING] No levels in tree")
        return
    
    # Calculate positions
    positions = calculate_positions(levels, h_spacing=3.5, v_spacing=4.5)
    
    if not positions:
        return
    
    # Get tree stats
    depth_used = max(levels.keys()) + 1
    node_count = len(positions)
    max_score = max([nodes[nid].get('score', 0) for nid in positions.keys()]) if positions else 0
    
    # Figure sizing
    max_width = max([len(row) for row in levels.values()])
    fig_width = max(16, max_width * 3.5 + 3)
    fig_height = max(10, depth_used * 4.5 + 3)
    
    # Create figure
    fig, ax = plt.subplots(figsize=(fig_width, fig_height), facecolor='white')
    ax.set_facecolor('white')
    ax.axis('off')
    
    # Get bounds for axis limits
    xs = [p[0] for p in positions.values()]
    ys = [p[1] for p in positions.values()]
    min_x, max_x = min(xs), max(xs)
    min_y, max_y = min(ys), max(ys)
    
    pad_x = (max_x - min_x) * 0.2 + 2
    pad_y = (max_y - min_y) * 0.2 + 2
    
    ax.set_xlim(min_x - pad_x, max_x + pad_x)
    ax.set_ylim(min_y - pad_y, max_y + pad_y)
    ax.set_aspect('equal')
    
    # Draw edges first (behind nodes)
    for nid, (x, y, depth) in positions.items():
        node = nodes.get(nid, {})
        left = node.get('left')
        right = node.get('right')
        
        if left and left in positions:
            lx, ly, _ = positions[left]
            ax.plot([x, lx], [y, ly], color='#666666', linewidth=1.5, zorder=1, alpha=0.6)
        
        if right and right in positions:
            rx, ry, _ = positions[right]
            ax.plot([x, rx], [y, ry], color='#666666', linewidth=1.5, zorder=1, alpha=0.6)
    
    # Draw nodes
    radius = 0.5
    for nid, (x, y, depth) in positions.items():
        node = nodes.get(nid, {})
        score = node.get('score', 0)
        color = get_score_color(score, max_score)
        
        circle = Circle((x, y), radius, color=color, ec='black', linewidth=1.5, zorder=3)
        ax.add_patch(circle)
        
        # Node label
        ax.text(x, y, str(score), ha='center', va='center', fontsize=9, weight='bold', zorder=4)
    
    # Title
    title_text = f"{title}: {node_count} Posts (5 Levels)"
    if rotations:
        title_text += f", {rotations} Rotations"
    ax.text(0.5, 0.98, title_text, transform=ax.transAxes, fontsize=16, weight='bold', ha='center', va='top')
    
    # Legend
    legend_y = 0.94
    ax.text(0.02, legend_y, "Score:", transform=ax.transAxes, fontsize=11, weight='bold')
    
    colors = [
        ("Red (80-100)", '#FF4444'),
        ("Orange (60-80)", '#FF8C00'),
        ("Yellow (40-60)", '#FFD700'),
        ("Orange-Y (20-40)", '#FFA500'),
        ("Blue (<20)", '#4D96FF')
    ]
    
    x_pos = 0.14
    for label, color in colors:
        circle = Circle((x_pos, legend_y - 0.02), 0.012, transform=ax.transAxes, color=color, ec='black', linewidth=0.8)
        ax.add_patch(circle)
        ax.text(x_pos + 0.035, legend_y - 0.02, label, transform=ax.transAxes, fontsize=9, va='center')
        x_pos += 0.18
    
    # Stats box
    stats = f"Nodes: {node_count}\nLevels: {depth_used}\nMax Score: {max_score}"
    if rotations:
        stats += f"\nRotations: {rotations}"
    
    ax.text(0.02, 0.08, stats, transform=ax.transAxes, fontsize=10, 
            bbox=dict(boxstyle='round,pad=0.8', facecolor='lightyellow', edgecolor='black', linewidth=1.5),
            verticalalignment='top', family='monospace', weight='bold')
    
    plt.tight_layout()
    plt.savefig(output_file, dpi=150, bbox_inches='tight', facecolor='white', edgecolor='none')
    plt.close()
    print(f"  -> Generated: {output_file}")

def main():
    try:
        with open('visualisations/treap_structure.json') as f:
            treap = json.load(f)
        with open('visualisations/bst_structure.json') as f:
            bst = json.load(f)
        
        print("[VISUALIZING] Creating professional tree visualizations...")
        visualize_tree(treap, 'visualisations/09_treap_structure.png', 'TREAP Structure')
        visualize_tree(bst, 'visualisations/10_bst_structure.png', 'BST Structure')
        
        print("[SUCCESS] Visualizations generated successfully!")
    except Exception as e:
        print(f"[ERROR] Visualization failed: {e}")
        import traceback
        traceback.print_exc()

if __name__ == '__main__':
    main()
