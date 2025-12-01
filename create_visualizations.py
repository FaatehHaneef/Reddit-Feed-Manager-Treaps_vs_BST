#!/usr/bin/env python3
"""
Simple visualization script for Treap and BST structures.
"""

import json
import matplotlib.pyplot as plt
from matplotlib.patches import Circle, FancyBboxPatch
import math

def visualize_trees():
    """Generate visualizations from exported JSON structures."""
    
    try:
        with open('visualisations/treap_structure.json') as f:
            treap_data = json.load(f)
        with open('visualisations/bst_structure.json') as f:
            bst_data = json.load(f)
    except FileNotFoundError as e:
        print(f"[ERROR] Could not load JSON files: {e}")
        return
    
    def draw_tree(tree_data, output_file, title):
        """Draw a single tree."""
        nodes = tree_data.get('nodes', {})
        root_id = tree_data.get('root')
        
        if not root_id or root_id not in nodes:
            print(f"[WARNING] Invalid tree data for {title}")
            return
        
        # Build tree layout
        positions = {}
        
        def layout_tree(node_id, x=0, y=0, offset=10):
            if node_id not in nodes or node_id in positions:
                return
            
            positions[node_id] = (x, -y)
            node = nodes[node_id]
            
            if node.get('left'):
                layout_tree(node['left'], x - offset, y + 2, offset / 1.5)
            if node.get('right'):
                layout_tree(node['right'], x + offset, y + 2, offset / 1.5)
        
        layout_tree(root_id)
        
        # Create figure
        fig, ax = plt.subplots(figsize=(14, 10))
        
        # Draw edges
        for node_id, (x, y) in positions.items():
            node = nodes[node_id]
            if node.get('left') and node['left'] in positions:
                lx, ly = positions[node['left']]
                ax.plot([x, lx], [y, ly], 'k-', alpha=0.5, linewidth=1)
            if node.get('right') and node['right'] in positions:
                rx, ry = positions[node['right']]
                ax.plot([x, rx], [y, ry], 'k-', alpha=0.5, linewidth=1)
        
        # Draw nodes
        max_score = max(n.get('score', 0) for n in nodes.values())
        
        for node_id, (x, y) in positions.items():
            node = nodes[node_id]
            score = node.get('score', 0)
            
            # Color based on score
            if max_score > 0:
                ratio = score / max_score
                if ratio > 0.8:
                    color = '#FF6B6B'
                elif ratio > 0.6:
                    color = '#FFA500'
                elif ratio > 0.4:
                    color = '#FFD93D'
                elif ratio > 0.2:
                    color = '#6BCB77'
                else:
                    color = '#4D96FF'
            else:
                color = '#4D96FF'
            
            circle = Circle((x, y), 0.5, color=color, ec='black', linewidth=1.5, zorder=3)
            ax.add_patch(circle)
            ax.text(x, y, str(score), ha='center', va='center', fontsize=8, weight='bold', zorder=4)
        
        ax.set_aspect('equal')
        ax.axis('off')
        ax.set_title(title, fontsize=16, weight='bold')
        
        plt.tight_layout()
        plt.savefig(output_file, dpi=150, bbox_inches='tight', facecolor='white')
        plt.close()
        print(f"  -> Saved: {output_file}")
    
    print("[VISUALIZING] Creating tree structure diagrams...")
    draw_tree(treap_data, 'visualisations/09_treap_structure.png', 'Treap Structure')
    draw_tree(bst_data, 'visualisations/10_bst_structure.png', 'BST Structure')
    print("[SUCCESS] Visualization complete!")

if __name__ == '__main__':
    visualize_trees()
