#include <iostream>
#include <fstream>
#include <sstream>
#include <chrono>
#include <iomanip>
#include <vector>
#include <cstdlib>
#include <cmath>
#include <filesystem>
#include <algorithm>
#include <random>
#include "treap.h"
#include "bst.h"

using namespace std;
using namespace chrono;
namespace fs = filesystem;

struct OperationMetrics {
    string operationType;
    long long durationMicroseconds;
    int treapHeightBefore, treapHeightAfter;
    int bstHeightBefore, bstHeightAfter;
    long long treapRotationsBefore, treapRotationsAfter;
    bool changed;
    
    OperationMetrics() : operationType(""), durationMicroseconds(0), 
                         treapHeightBefore(0), treapHeightAfter(0),
                         bstHeightBefore(0), bstHeightAfter(0),
                         treapRotationsBefore(0), treapRotationsAfter(0), changed(false) {}
};

vector<OperationMetrics> operationLog;

bool parseRedditJSON(const string& line, string& id, long long& timestamp, int& score) {
    try {
        size_t idPos = line.find("\"id\":");
        size_t timePos = line.find("\"created_utc\":");
        size_t scorePos = line.find("\"score\":");
        
        if (idPos == string::npos || timePos == string::npos || scorePos == string::npos) {
            return false;
        }
        
        size_t idStart = line.find("\"", idPos + 5) + 1;
        size_t idEnd = line.find("\"", idStart);
        if (idStart == string::npos || idEnd == string::npos) return false;
        id = line.substr(idStart, idEnd - idStart);
        
        size_t timeStart = timePos + 14;
        while (timeStart < line.length() && !isdigit(line[timeStart])) timeStart++;
        size_t timeEnd = timeStart;
        while (timeEnd < line.length() && (isdigit(line[timeEnd]) || line[timeEnd] == '.')) timeEnd++;
        if (timeStart >= line.length()) return false;
        string timeStr = line.substr(timeStart, timeEnd - timeStart);
        timestamp = stoll(timeStr);
        
        size_t scoreStart = scorePos + 8;
        while (scoreStart < line.length() && !isdigit(line[scoreStart]) && line[scoreStart] != '-') scoreStart++;
        size_t scoreEnd = scoreStart;
        if (scoreStart < line.length() && line[scoreStart] == '-') scoreEnd++;
        while (scoreEnd < line.length() && isdigit(line[scoreEnd])) scoreEnd++;
        if (scoreStart >= line.length()) return false;
        string scoreStr = line.substr(scoreStart, scoreEnd - scoreStart);
        score = stoi(scoreStr);
        
        return !id.empty() && timestamp > 0;
    } catch (...) {
        return false;
    }
}

void exportTreeToJSON(const Treap& treap, const BST& bst, const string& filename) {
    try {
        ofstream jsonFile(filename);
        if (!jsonFile) throw runtime_error("Failed to open JSON file for writing");
        
        jsonFile << "{\n";
        jsonFile << "  \"treapHeight\": " << treap.getHeight() << ",\n";
        jsonFile << "  \"bstHeight\": " << bst.getHeight() << ",\n";
        jsonFile << "  \"treapNodeCount\": " << treap.getNodeCount() << ",\n";
        jsonFile << "  \"bstNodeCount\": " << bst.getNodeCount() << ",\n";
        jsonFile << "  \"treapRotations\": " << treap.getRotationCount() << "\n";
        jsonFile << "}\n";
        
        jsonFile.close();
    } catch (const exception& e) {
        cerr << "Error exporting tree to JSON: " << e.what() << endl;
    }
}

void displayMainMenu() {
    cout << "\n" << string(50, '=') << endl;
    cout << "|| TREAP vs BST - INTERACTIVE FEED MANAGER ||" << endl;
    cout << string(50, '=') << endl;
    cout << "1. Like a post" << endl;
    cout << "2. Delete a post" << endl;
    cout << "3. Get most popular post" << endl;
    cout << "4. Get k most recent posts" << endl;
    cout << "5. View tree statistics" << endl;
    cout << "6. Visualize trees NOW (runs Python)" << endl;
    cout << "7. View operation log" << endl;
    cout << "8. Exit and save metrics" << endl;
    cout << string(50, '=') << endl;
    cout << "Enter choice (1-8): ";
}

void printTreeStats(const Treap& treap, const BST& bst) {
    cout << "\n" << string(40, '-') << endl;
    cout << "CURRENT TREE STATISTICS" << endl;
    cout << string(40, '-') << endl;
    cout << "\nTREAP:" << endl;
    cout << "  Height: " << treap.getHeight() << endl;
    cout << "  Node Count: " << treap.getNodeCount() << endl;
    cout << "  Total Rotations: " << treap.getRotationCount() << endl;
    
    cout << "\nBST:" << endl;
    cout << "  Height: " << bst.getHeight() << endl;
    cout << "  Node Count: " << bst.getNodeCount() << endl;
    cout << string(40, '-') << endl;
}

void printOperationLog() {
    if (operationLog.empty()) {
        cout << "\n[INFO] No operations recorded yet.\n";
        return;
    }
    
    cout << "\n" << string(90, '=') << endl;
    cout << "OPERATION LOG" << endl;
    cout << string(90, '=') << endl;
    cout << left << setw(15) << "Operation" << setw(15) << "Duration (µs)" 
         << setw(15) << "Treap H" << setw(15) << "BST H" << setw(12) << "Status" << endl;
    cout << string(90, '-') << endl;
    
    for (const auto& op : operationLog) {
        cout << left << setw(15) << op.operationType 
             << setw(15) << op.durationMicroseconds
             << setw(15) << op.treapHeightAfter
             << setw(15) << op.bstHeightAfter
             << setw(12) << (op.changed ? "CHANGED" : "NO CHANGE") << endl;
    }
    cout << string(90, '=') << endl;
}

void loadDataset(const string& filename, int sampleSize, Treap& treap, BST& bst, 
                 long long& treapBuildTime, long long& bstBuildTime) {
    string command = "zstd -dc \"" + filename + "\" 2>nul";
    #if defined(_WIN32)
        FILE* pipe = _popen(command.c_str(), "rb");
    #else
        FILE* pipe = popen(command.c_str(), "r");
    #endif
    
    if (!pipe) throw runtime_error("Failed to open ZST file");
    
    vector<Post> posts;
    char buffer[16384];
    int count = 0;
    int parseErrors = 0;
    
    cout << "\n[LOADING] Reading dataset..." << endl;
    
    while (fgets(buffer, sizeof(buffer), pipe) && count < sampleSize) {
        string line(buffer);
        string id;
        long long timestamp;
        int score;
        
        if (parseRedditJSON(line, id, timestamp, score)) {
            posts.emplace_back(id, timestamp, score);
            count++;
            
            if (count % max(1, sampleSize / 10) == 0) {
                cout << "  [" << count << "/" << sampleSize << "]" << endl;
            }
        } else {
            parseErrors++;
        }
    }
    
    #if defined(_WIN32)
        _pclose(pipe);
    #else
        pclose(pipe);
    #endif
    
    cout << "[SHUFFLING] Randomizing insertion order..." << endl;
    random_device rd;
    mt19937 gen(rd());
    shuffle(posts.begin(), posts.end(), gen);
    
    cout << "[BUILDING] Inserting into trees..." << endl;
    
    for (const auto& post : posts) {
        auto treapStart = high_resolution_clock::now();
        treap.addPost(post.postid, post.timestamp, post.score);
        auto treapEnd = high_resolution_clock::now();
        treapBuildTime += duration_cast<microseconds>(treapEnd - treapStart).count();
        
        auto bstStart = high_resolution_clock::now();
        bst.addPost(post.postid, post.timestamp, post.score);
        auto bstEnd = high_resolution_clock::now();
        bstBuildTime += duration_cast<microseconds>(bstEnd - bstStart).count();
    }
    
    cout << "\n[SUCCESS] Trees built!" << endl;
    cout << "  Posts loaded: " << count << endl;
    cout << "  Parse errors: " << parseErrors << endl;
}

int main() {
    try {
        cout << "\n" << string(50, '=') << endl;
        cout << "|| TREAP vs BST - REDDIT FEED MANAGER ||" << endl;
        cout << string(50, '=') << endl;
        
        // STEP 1: Get dataset path
        cout << "\nEnter path to compressed Reddit dataset (.zst file):" << endl;
        cout << "Example: C:\\Users\\YourName\\Downloads\\RC_2019-04.zst" << endl;
        cout << "Path: ";
        
        string filename;
        getline(cin, filename);
        
        if (!fs::exists(filename)) {
            cerr << "\n[ERROR] File not found: " << filename << endl;
            return 1;
        }
        
        // STEP 2: Get sample size with validation
        int sampleSize = 0;
        while (sampleSize <= 0) {
            cout << "\nEnter number of posts to load (minimum 1): ";
            cin >> sampleSize;
            cin.ignore();
            
            if (sampleSize <= 0) {
                cout << "[ERROR] Please enter a positive number." << endl;
                sampleSize = 0;
            }
        }
        
        cout << "\n[INFO] Dataset: " << filename << endl;
        cout << "[INFO] Sample size: " << sampleSize << " posts\n";
        
        Treap treap;
        BST bst;
        long long treapBuildTime = 0;
        long long bstBuildTime = 0;
        
        // STEP 3: Load and build trees
        loadDataset(filename, sampleSize, treap, bst, treapBuildTime, bstBuildTime);
        
        // STEP 4: Print verification and metrics
        printTreeStats(treap, bst);
        
        cout << "\nBuild Times:" << endl;
        cout << "  Treap: " << fixed << setprecision(3) << (treapBuildTime / 1000.0) << " ms" << endl;
        cout << "  BST: " << fixed << setprecision(3) << (bstBuildTime / 1000.0) << " ms" << endl;
        
        try {
            Post treapMax = treap.getMostPopular();
            Post bstMax = bst.getMaxScore();
            cout << "\nMax Score Posts:" << endl;
            cout << "  Treap: ID=" << treapMax.postid << " Score=" << treapMax.score << endl;
            cout << "  BST: ID=" << bstMax.postid << " Score=" << bstMax.score << endl;
            
            if (treapMax.score == bstMax.score) {
                cout << " -> MATCH" << endl;
            } else {
                cout << " -> MISMATCH!" << endl;
            }
        } catch (const exception& e) {
            cout << "\n[ERROR] " << e.what() << endl;
        }
        
        // Export initial state
        exportTreeToJSON(treap, bst, "visualisations/tree_state.json");
        treap.exportStructureToJSON("visualisations/treap_structure.json");
        bst.exportStructureToJSON("visualisations/bst_structure.json");
        
        // STEP 5: Interactive menu loop
        bool running = true;
        while (running) {
            displayMainMenu();
            
            int choice;
            cin >> choice;
            if(choice <1 || choice >8) {
                cout << "\n[ERROR] Invalid choice. Please enter a number between 1 and 8.\n";
                cout << "Enter choice (1-8): ";
                cin >> choice;
            }
            cin.ignore();
            
            switch (choice) {
                case 1: { // Like a post
                    cout << "\nEnter post ID to like: ";
                    string postId;
                    getline(cin, postId);
                    
                    if (postId.empty()) {
                        cout << "[ERROR] Post ID cannot be empty.\n";
                        break;
                    }
                    
                    auto start = high_resolution_clock::now();
                    int treapHeightBefore = treap.getHeight();
                    int bstHeightBefore = bst.getHeight();
                    long long treapRotBefore = treap.getRotationCount();
                    
                    treap.likePost(postId);
                    bst.likePost(postId);
                    
                    auto end = high_resolution_clock::now();
                    long long duration = duration_cast<microseconds>(end - start).count();
                    
                    int treapHeightAfter = treap.getHeight();
                    int bstHeightAfter = bst.getHeight();
                    long long treapRotAfter = treap.getRotationCount();
                    
                    bool changed = (treapHeightAfter != treapHeightBefore) || 
                                  (bstHeightAfter != bstHeightBefore) ||
                                  (treapRotAfter != treapRotBefore);
                    
                    OperationMetrics metric;
                    metric.operationType = "LIKE";
                    metric.durationMicroseconds = duration;
                    metric.treapHeightBefore = treapHeightBefore;
                    metric.treapHeightAfter = treapHeightAfter;
                    metric.bstHeightBefore = bstHeightBefore;
                    metric.bstHeightAfter = bstHeightAfter;
                    metric.treapRotationsBefore = treapRotBefore;
                    metric.treapRotationsAfter = treapRotAfter;
                    metric.changed = changed;
                    operationLog.push_back(metric);
                    
                    try {
                        Post updatedPost = treap.getPostById(postId);
                        if (changed) {
                            cout << "\n[UPDATED] Post liked and tree restructured.\n";
                            cout << "  Post: " << updatedPost.postid << endl;
                            cout << "  New Score: " << updatedPost.score << endl;
                            cout << "  Rotations performed: " << (treapRotAfter - treapRotBefore) << endl;
                        } else {
                            cout << "\n[LIKED] Post score incremented (no structural change).\n";
                            cout << "  Post: " << updatedPost.postid << endl;
                            cout << "  New Score: " << updatedPost.score << endl;
                        }
                    } catch (const exception& e) {
                        cout << "\n[ERROR] " << e.what() << endl;
                    }
                    
                    exportTreeToJSON(treap, bst, "visualisations/tree_state.json");
                    treap.exportStructureToJSON("visualisations/treap_structure.json");
                    bst.exportStructureToJSON("visualisations/bst_structure.json");
                    break;
                }
                
                case 2: { // Delete a post
                    cout << "\nEnter post ID to delete: ";
                    string postId;
                    getline(cin, postId);
                    
                    if (postId.empty()) {
                        cout << "[ERROR] Post ID cannot be empty.\n";
                        break;
                    }
                    
                    auto start = high_resolution_clock::now();
                    int treapHeightBefore = treap.getHeight();
                    int bstHeightBefore = bst.getHeight();
                    long long treapRotBefore = treap.getRotationCount();
                    
                    treap.deletePost(postId);
                    bst.deletePost(postId);
                    
                    auto end = high_resolution_clock::now();
                    long long duration = duration_cast<microseconds>(end - start).count();
                    
                    int treapHeightAfter = treap.getHeight();
                    int bstHeightAfter = bst.getHeight();
                    long long treapRotAfter = treap.getRotationCount();
                    
                    bool changed = (treapHeightAfter != treapHeightBefore) || 
                                  (bstHeightAfter != bstHeightBefore) ||
                                  (treapRotAfter != treapRotBefore);
                    
                    OperationMetrics metric;
                    metric.operationType = "DELETE";
                    metric.durationMicroseconds = duration;
                    metric.treapHeightBefore = treapHeightBefore;
                    metric.treapHeightAfter = treapHeightAfter;
                    metric.bstHeightBefore = bstHeightBefore;
                    metric.bstHeightAfter = bstHeightAfter;
                    metric.treapRotationsBefore = treapRotBefore;
                    metric.treapRotationsAfter = treapRotAfter;
                    metric.changed = changed;
                    operationLog.push_back(metric);
                    
                    if (changed) {
                        cout << "\n[UPDATED] Post deleted and trees restructured.\n";
                        cout << "  Rotations performed: " << (treapRotAfter - treapRotBefore) << endl;
                    } else {
                        cout << "\n[NO CHANGE] Post not found or deletion caused no structural change.\n";
                    }
                    
                    exportTreeToJSON(treap, bst, "visualisations/tree_state.json");
                    treap.exportStructureToJSON("visualisations/treap_structure.json");
                    bst.exportStructureToJSON("visualisations/bst_structure.json");
                    break;
                }
                
                case 3: { // Get most popular
                    try {
                        Post treapMax = treap.getMostPopular();
                        cout << "\n[TREAP] Most Popular Post:" << endl;
                        cout << "  ID: " << treapMax.postid << endl;
                        cout << "  Score: " << treapMax.score << endl;
                        cout << "  Timestamp: " << treapMax.timestamp << endl;
                    } catch (const exception& e) {
                        cout << "\n[ERROR] " << e.what() << endl;
                    }
                    break;
                }
                
                case 4: { // Get k most recent
                    cout << "\nEnter number of recent posts (k): ";
                    int k;
                    cin >> k;
                    cin.ignore();
                    
                    if (k <= 0) {
                        cout << "[ERROR] k must be positive.\n";
                        break;
                    }
                    
                    vector<Post> recent = treap.getMostRecent(k);
                    cout << "\n[TREAP] " << recent.size() << " Most Recent Posts:" << endl;
                    for (size_t i = 0; i < recent.size(); i++) {
                        cout << "  " << (i + 1) << ". ID: " << recent[i].postid 
                             << " | Score: " << recent[i].score << endl;
                    }
                    break;
                }
                
                case 5: { // View statistics
                    printTreeStats(treap, bst);
                    break;
                }
                
                case 6: { // Visualize now
                    cout << "\n[RUNNING] Generating tree structure visualizations...\n";
                    
                    string structCmd = "python create_structure_visualization.py";
                    int structResult = system(structCmd.c_str());
                    
                    if (structResult == 0) {
                        cout << "\n[SUCCESS] Tree structure visualizations generated!\n";
                        cout << "[INFO] Generated files in visualisations/:\n";
                        cout << "  - 09_treap_structure.png\n";
                        cout << "  - 10_bst_structure.png\n";
                    } else {
                        cout << "\n[ERROR] Visualization script failed (exit code: " << structResult << ")\n";
                        cout << "[INFO] Make sure Python is installed\n";
                    }
                    break;
                }
                
                case 7: { // View operation log
                    printOperationLog();
                    break;
                }
                
                case 8: { // Exit
                    cout << "\n[EXITING] Saving final metrics...\n";
                    try {
                        ofstream csvFile("visualisations/metrics.csv", ios::app);
                        
                        int finalTreapHeight = treap.getHeight();
                        int finalBstHeight = bst.getHeight();
                        
                        // Calculate efficiency metrics
                        int optimalHeight = (int)ceil(log2(sampleSize + 1));
                        double treapEfficiency = (optimalHeight > 0) ? (double)optimalHeight / finalTreapHeight * 100.0 : 0;
                        double bstEfficiency = (optimalHeight > 0) ? (double)optimalHeight / finalBstHeight * 100.0 : 0;
                        double heightAdvantage = (finalTreapHeight > 0) ? (double)finalBstHeight / finalTreapHeight : 0;
                        double speedAdvantage = (treapBuildTime > 0) ? bstBuildTime / treapBuildTime : 0;
                        
                        csvFile << sampleSize << ","
                                << finalTreapHeight << ","
                                << finalBstHeight << ","
                                << fixed << setprecision(3) << (treapBuildTime / 1000.0) << ","
                                << (bstBuildTime / 1000.0) << ","
                                << treap.getRotationCount() << ","
                                << setprecision(2) << treapEfficiency << ","
                                << bstEfficiency << ","
                                << heightAdvantage << ","
                                << speedAdvantage << ","
                                << optimalHeight << "\n";
                        
                        csvFile.close();
                        cout << "[CSV] Metrics saved to visualisations/metrics.csv\n";
                    } catch (const exception& e) {
                        cerr << "[CSV] Failed to write metrics: " << e.what() << endl;
                    }
                    
                    running = false;
                    cout << "\n[DONE] Thank you for using the Treap vs BST Feed Manager!\n";
                    break;
                }
                
                default:
                    cout << "\n[ERROR] Invalid choice (1-8).\n";
            }
        }
        
    } catch (const exception& e) {
        cerr << "\n[FATAL ERROR] " << e.what() << endl;
        return 1;
    }
    
    return 0;
}
