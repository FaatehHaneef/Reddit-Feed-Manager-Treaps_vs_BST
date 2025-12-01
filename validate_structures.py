#!/usr/bin/env python3
"""
Structural Validation Suite for Treap and BST.
Verifies:
1. Treap maintains max-heap property (parent >= children by score)
2. BST maintains timestamp ordering
3. Tree connectivity and integrity
4. Balance characteristics
"""

import json
import sys

def load_structures():
    """Load both tree structures from JSON."""
    try:
        with open('visualisations/treap_structure.json') as f:
            treap = json.load(f)
        with open('visualisations/bst_structure.json') as f:
            bst = json.load(f)
        return treap, bst
    except Exception as e:
        print(f"[ERROR] Failed to load structures: {e}")
        return None, None

def validate_treap_max_heap(treap):
    """Verify Treap maintains max-heap property (parent.score >= children.score)."""
    print("\n[VALIDATING] Treap Max-Heap Property")
    print("-" * 50)
    
    nodes = treap['nodes']
    violations = []
    
    for node_id, node in nodes.items():
        parent_score = node['score']
        
        # Check left child
        left_id = node.get('left')
        if left_id and left_id in nodes:
            left_score = nodes[left_id]['score']
            if left_score > parent_score:
                violations.append(f" <-!-> {node_id}({parent_score}) > LEFT {left_id}({left_score})")
        
        # Check right child
        right_id = node.get('right')
        if right_id and right_id in nodes:
            right_score = nodes[right_id]['score']
            if right_score > parent_score:
                violations.append(f" <-!-> {node_id}({parent_score}) > RIGHT {right_id}({right_score})")
    
    if violations:
        print(f" <-!->  FAILED: {len(violations)} heap property violations:")
        for v in violations[:10]:
            print(v)
        if len(violations) > 10:
            print(f"  -- and {len(violations) - 10} more")
        return False
    else:
        print(" <-:)-> PASSED: All nodes satisfy max-heap property (parent >= children)")
        return True

def validate_bst_timestamp_ordering(bst):
    """Verify BST maintains timestamp ordering (left.timestamp < parent.timestamp < right.timestamp)."""
    print("\n[VALIDATING] == BST Timestamp Ordering")
    print("-" * 50)
    
    nodes = bst['nodes']
    violations = []
    
    def check_bst_property(node_id, min_ts=None, max_ts=None):
        """Recursively verify BST property."""
        if node_id not in nodes:
            return True
        
        node = nodes[node_id]
        node_ts = node['timestamp']
        
        # Check bounds
        if min_ts is not None and node_ts <= min_ts:
            violations.append(f"  <-!-> {node_id}({node_ts}) violates lower bound ({min_ts})")
            return False
        if max_ts is not None and node_ts >= max_ts:
            violations.append(f"  <-!-> {node_id}({node_ts}) violates upper bound ({max_ts})")
            return False
        
        # Check children recursively
        left_id = node.get('left')
        if left_id:
            if not check_bst_property(left_id, min_ts, node_ts):
                return False
        
        right_id = node.get('right')
        if right_id:
            if not check_bst_property(right_id, node_ts, max_ts):
                return False
        
        return True
    
    root_id = bst['root']
    if check_bst_property(root_id):
        print(" <-:)-> PASSED: All nodes satisfy BST timestamp ordering")
        return True
    else:
        print(f" <-!-> FAILED: {len(violations)} BST ordering violations:")
        for v in violations[:10]:
            print(v)
        if len(violations) > 10:
            print(f"  -- and {len(violations) - 10} more")
        return False

def validate_tree_connectivity(tree_dict, tree_name):
    """Verify all nodes are reachable from root and no orphaned nodes."""
    print(f"\n[VALIDATING] {tree_name} Tree Connectivity")
    print("-" * 50)
    
    nodes = tree_dict['nodes']
    root_id = tree_dict['root']
    
    if root_id not in nodes:
        print(f" <-!-> FAILED: Root {root_id} not in nodes dictionary")
        return False
    
    # Find all reachable nodes from root
    reachable = set()
    
    def traverse(node_id):
        if node_id in reachable or node_id not in nodes:
            return
        reachable.add(node_id)
        node = nodes[node_id]
        if node.get('left'):
            traverse(node['left'])
        if node.get('right'):
            traverse(node['right'])
    
    traverse(root_id)
    
    # Check for unreachable nodes
    unreachable = set(nodes.keys()) - reachable
    
    if unreachable:
        print(f" <-!-> FAILED: {len(unreachable)} unreachable nodes:")
        for node_id in list(unreachable)[:10]:
            print(f"  - {node_id}")
        return False
    else:
        print(f" <-:)-> PASSED: All {len(reachable)} nodes reachable from root")
        return True

def calculate_balance_stats(tree_dict, tree_name):
    """Calculate tree balance statistics."""
    print(f"\n[STATISTICS] {tree_name} Balance Analysis")
    print("-" * 50)
    
    nodes = tree_dict['nodes']
    root_id = tree_dict['root']
    
    # Count reachable nodes
    reachable = set()
    def traverse(node_id):
        if node_id in reachable or node_id not in nodes:
            return
        reachable.add(node_id)
        node = nodes[node_id]
        if node.get('left'):
            traverse(node['left'])
        if node.get('right'):
            traverse(node['right'])
    
    traverse(root_id)
    
    # Calculate height and balance
    def get_height_and_balance(node_id):
        if node_id not in nodes:
            return 0, True, 0
        node = nodes[node_id]
        left_height, _, _ = get_height_and_balance(node.get('left'))
        right_height, _, _ = get_height_and_balance(node.get('right'))
        height = 1 + max(left_height, right_height)
        balance_factor = abs(left_height - right_height)
        is_balanced = balance_factor <= 1
        return height, is_balanced, balance_factor
    
    height, _, _ = get_height_and_balance(root_id)
    
    import math
    optimal_height = math.ceil(math.log2(len(reachable) + 1))
    height_ratio = height / optimal_height if optimal_height > 0 else 0
    
    avg_balance_factor = sum(abs(nodes[nid].get('balance_factor', 0)) for nid in reachable) / len(reachable) if reachable else 0
    
    print(f"  Total Nodes: {len(reachable)}")
    print(f"  Actual Height: {height}")
    print(f"  Optimal Height (log₂ n): {optimal_height}")
    print(f"  Height Ratio: {height_ratio:.2f}x optimal")
    print(f"  Average Balance Factor: {avg_balance_factor:.1f}")
    
    if height_ratio <= 1.5:
        print(f"  Status: <-:)-> WELL BALANCED")
        return True
    else:
        print(f"  Status: <-!-> POORLY BALANCED")
        return False

def main():
    print("=" * 60)
    print("STRUCTURAL VALIDATION SUITE")
    print("=" * 60)
    
    treap, bst = load_structures()
    
    if not treap or not bst:
        print("[ERROR] Could not load tree structures")
        return 1
    
    results = {
        'treap_heap': validate_treap_max_heap(treap),
        'bst_ordering': validate_bst_timestamp_ordering(bst),
        'treap_connectivity': validate_tree_connectivity(treap, 'TREAP Tree Connectivity'),
        'bst_connectivity': validate_tree_connectivity(bst, 'BST Tree Connectivity'),
    }
    
    calculate_balance_stats(treap, 'TREAP')
    calculate_balance_stats(bst, 'BST')
    
    print("\n" + "=" * 60)
    print("VALIDATION SUMMARY")
    print("=" * 60)
    
    passed = sum(1 for v in results.values() if v)
    total = len(results)
    
    for test, result in results.items():
        status = " <-:)-> PASS" if result else " <-!-> FAIL"
        print(f"  {test}: {status}")
    
    print(f"\nOverall: {passed}/{total} tests passed")
    if passed < total:
        print(f" <-:( -> {total - passed} validation(s) failed")
        return 1
    else:
        print(" <-:)-> ALL TESTS PASSED")
        return 0

if __name__ == '__main__':
    sys.exit(main())
