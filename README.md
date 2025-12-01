# Reddit Feed Manager: Treap vs BST

A comprehensive comparative analysis of **Treap** (Randomized Binary Search Tree) and **Binary Search Tree (BST)** data structures for managing Reddit posts with real-world performance metrics, visualizations, and validation.

## 📊 Project Overview

This project implements both a **Treap** and a **BST** to manage a Reddit feed, comparing their performance in terms of:
- **Tree Height** (balance efficiency)
- **Build Time** (insertion speed)
- **Operation Performance** (like, delete, search)
- **Rebalancing Operations** (rotations)

The analysis uses a real Reddit dataset and provides statistical comparisons with professional visualizations.

## 🚀 Features

✅ **Treap Implementation** - Randomized priority-based balancing  
✅ **BST Implementation** - Classic binary search tree  
✅ **Real-world Dataset** - Reddit posts from 2019  
✅ **Interactive CLI** - Menu-driven tree operations  
✅ **Automated Testing** - Unit tests with 21 assertions  
✅ **CSV Metrics** - Performance tracking across multiple runs  
✅ **Professional Visualizations** - 6 comparative performance charts  
✅ **Tree Structure Diagrams** - Visual representation of both trees (limited to 5 levels)  

## 📥 Dataset

The project uses Reddit posts from the `RC_2019-04.zst` compressed archive.

**Download Instructions:**

1. Go to [Kaggle - Reddit Comments 2019](https://www.kaggle.com/datasets/sushmohan/reddit-2019-comments)
2. Download `RC_2019-04.zst` (~20GB compressed, ~100GB uncompressed)
3. Save it to: `C:\Users\YourName\Downloads\RC_2019-04.zst`

**Note:** You can specify the file location when running the program. Only the first N posts are loaded based on your input.

## 🛠️ Build & Compile

### Requirements
- **C++17 compiler** (g++ or MSVC)
- **Python 3.8+** (for visualizations and validation)
- **Libraries**: matplotlib, numpy

### Compile

```bash
# Compile main program
g++ -std=c++17 -Wall -O2 main.cpp -o main.exe

# Compile unit tests
g++ -std=c++17 -Wall -O2 test_validation.cpp -o test_validation.exe
```

## ▶️ Usage

### Run Interactive Feed Manager

```bash
g++ -std=c++17 -Wall -O2 main.cpp -o main.exe && .\main.exe
```

Then:
1. Enter dataset path: `C:\Users\YourName\Downloads\RC_2019-04.zst`
2. Enter sample size: `100000` (or any number)
3. Choose menu options:
   - **1-5**: Perform tree operations (like post, delete, search, etc.)
   - **6**: Generate tree structure visualizations
   - **8**: Exit and save metrics to CSV

### Run Unit Tests

```bash
g++ -std=c++17 -o test_validation.exe test_validation.cpp && .\test_validation.exe
```

All 21 assertions should pass ✓

### Generate Performance Charts

```bash
python "Other graphs\create_visualizations.py"
```

This generates 6 PNG charts comparing Treap vs BST across multiple dataset sizes.

### Validate Tree Structures

```bash
python validate_structures.py
```

Checks heap property, BST ordering, and tree connectivity.

## 📈 Sample Results

For **100,000 Reddit posts**:

| Metric | Treap | BST | Advantage |
|--------|-------|-----|-----------|
| **Height** | 39-43 | 93-102 | **2.3-2.5x shorter** |
| **Build Time** | 4.6 ms | 24 ms | **5.2x faster** |
| **Rotations** | ~170K | N/A | Maintains balance |

For **5,000,000 posts**:

| Metric | Treap | BST | Advantage |
|--------|-------|-----|-----------|
| **Height** | 62 | 150 | **2.4x shorter** |
| **Build Time** | 7.4s | 17.4s | **2.3x faster** |

## 📁 Project Structure

```
Treap/
├── main.cpp                          # Main program
├── treap.h                           # Treap implementation
├── bst.h                             # BST implementation
├── test_validation.cpp               # Unit tests (21 assertions)
├── validate_structures.py            # JSON structure validator
├── create_structure_visualization.py # Tree diagram generator
├── Other graphs/
│   └── create_visualizations.py     # Performance chart generator
├── visualisations/
│   ├── metrics.csv                  # Performance data
│   ├── treap_structure.json         # Exported tree structure
│   ├── bst_structure.json           # Exported tree structure
│   ├── 01-06_*.png                  # Generated charts
│   ├── 09_treap_structure.png       # Tree diagram
│   └── 10_bst_structure.png         # Tree diagram
└── README.md                         # This file
```

## 🔬 Implementation Details

### Treap Features
- **Randomized Priorities**: Each node gets a random priority (≠ insertion order)
- **Max-Heap on Scores**: Maintains heap property for efficient max queries
- **Automatic Rotations**: Balances tree through left/right rotations (~2.3x better height than BST)
- **O(log n) average** operations on randomized input

### BST Features
- **Timestamp Ordering**: Nodes ordered by Reddit post creation time
- **Linear degeneration**: On sorted timestamps (without shuffling, height ~100k for 100k posts)
- **With shuffled insertion**: Height improves to ~97 (still worse than Treap)
- **O(n) worst case** without rebalancing

### Shuffling Strategy
- Loads all posts into a vector
- Randomly shuffles insertion order (not timestamp order)
- Inserts shuffled posts into both trees identically
- Dramatically improves BST performance while keeping Treap consistent

## 📊 Generated Visualizations

1. **01_height_comparison.png** - Tree height scaling (log-log plot)
2. **02_build_time.png** - Insertion time comparison
3. **03_efficiency.png** - Efficiency vs optimal height
4. **04_height_advantage.png** - Treap height advantage multiplier
5. **05_speed_advantage.png** - Treap speed advantage multiplier
6. **06_rotations.png** - Rebalancing operations count
7. **09_treap_structure.png** - Visual tree diagram (max 5 levels)
8. **10_bst_structure.png** - Visual tree diagram (max 5 levels)

## ✅ Testing

### Run All Tests

```bash
# Unit tests
g++ -std=c++17 -o test_validation.exe test_validation.cpp && .\test_validation.exe

# Structure validation
python validate_structures.py

# Performance test (100K posts)
echo "C:\Users\YourName\Downloads\RC_2019-04.zst`n100000`n8" | .\main.exe
```

## 🎯 Key Findings

1. **Treap consistently maintains O(log n) height** regardless of insertion order
2. **BST suffers severe degeneration** when timestamps are pre-sorted (~100x worse height)
3. **Shuffling helps BST significantly** but Treap still wins on consistency
4. **Speed advantage grows with dataset size** (5x faster at 100K, 2.3x at 5M)
5. **Treap uses more operations** for rotations but maintains better structure

## 📝 CSV Metrics Format

Each run appends a row to `visualisations/metrics.csv`:

```
sample_size, treap_height, bst_height, treap_time, bst_time, treap_rotations, treap_efficiency, bst_efficiency, height_advantage, speed_advantage, optimal_height
100000, 39, 98, 4.875, 23.499, 170867, 39.53, 17.17, 2.30, 5.00, 17
```

## 🔧 Commands Reference

```powershell
# Compile everything
g++ -std=c++17 -Wall -O2 main.cpp -o main.exe
g++ -std=c++17 -o test_validation.exe test_validation.cpp

# Run main program
.\main.exe

# Run tests
.\test_validation.exe

# Quick test (100K posts, immediate exit)
echo "C:\Users\sfate\Downloads\RC_2019-04.zst`n100000`n8" | .\main.exe

# Generate charts
python "Other graphs\create_visualizations.py"

# Validate structures
python validate_structures.py
```

## 📄 License

This project is open source and available for educational and research purposes.

## 👨‍💻 Author

Fateh Haneef  
GitHub: [@FaatehHaneef](https://github.com/FaatehHaneef)

## 🙏 Acknowledgments

- Reddit dataset from Kaggle
- Treap algorithm research and academic papers
- BST fundamentals from CLRS "Introduction to Algorithms"

---

**Last Updated:** December 2025  
**Status:** Complete and Tested ✅
