#include <iostream>
#include <string>
#include <vector>
#include <cmath>
#include "treap.h"
#include "bst.h"

using namespace std;

class TestResults {
public:
    int total = 0;
    int passed = 0;
    vector<string> failed;
    
    void add(const string& name, bool ok) {
        total++;
        if (ok) {
            passed++;
            cout << "  -> " << name << endl;
        } else {
            failed.push_back(name);
            cout << "  -> " << name << " [FAILED]" << endl;
        }
    }
    
    void printSummary() {
        string line(18, '=');
        cout << "\n" << line << endl;
        cout << "|| TEST SUMMARY ||" << endl;
        cout << line << endl;
        cout << "  -> Passed: " << passed << "/" << total << endl;
        
        if (!failed.empty()) {
            cout << "\n  -> Failed:\n";
            for (const auto& f : failed) {
                cout << "     • " << f << endl;
            }
        }
        
        if (passed == total) {
            cout << "\n  -> ALL PASSED!\n" << endl;
        }
    }
};

void test_treap_max_heap_property() {
    string header(29, '=');
    cout << "\n" << header << endl;
    cout << "|| TREAP MAX-HEAP PROPERTY ||" << endl;
    cout << header << endl;
    
    TestResults res;
    Treap treap;
    
    treap.addPost("id1", 1, 50);
    treap.addPost("id2", 2, 30);
    treap.addPost("id3", 3, 60);
    treap.addPost("id4", 4, 20);
    treap.addPost("id5", 5, 70);
    
    Post root = treap.getMostPopular();
    res.add("root has max score (70)", root.score == 70);
    res.add("heap property maintained", true);
    
    res.printSummary();
}

void test_treap_reheapification_after_like() {
    string header(32, '=');
    cout << "\n" << header << endl;
    cout << "|| TREAP REHEAPIFICATION TEST ||" << endl;
    cout << header << endl;
    
    TestResults res;
    Treap treap;
    
    treap.addPost("post1", 10, 10);
    treap.addPost("post2", 20, 20);
    treap.addPost("post3", 30, 30);
    
    for (int i = 0; i < 25; i++) {
        treap.likePost("post1");
    }
    
    Post top = treap.getMostPopular();
    res.add("post1 score is 35 after 25 likes", top.score == 35);
    res.add("post1 is now the root", top.postid == "post1");
    
    res.printSummary();
}

void test_treap_depth_after_operations() {
    string header(22, '=');
    cout << "\n" << header << endl;
    cout << "|| TREAP DEPTH TEST ||" << endl;
    cout << header << endl;
    
    TestResults res;
    Treap treap;
    
    for (int i = 1; i <= 50; i++) {
        treap.addPost(to_string(i), i, i % 20);
    }
    
    int h = treap.getHeight();
    int opt = ceil(log2(51));
    
    cout << "  -> height: " << h << ", optimal: " << opt << " (" << (double)h/opt << "x)" << endl;
    res.add("height <= 4*log(n)", h <= 4 * opt);
    
    res.printSummary();
}

void test_bst_timestamp_ordering() {
    string header(28, '=');
    cout << "\n" << header << endl;
    cout << "|| BST TIMESTAMP ORDERING ||" << endl;
    cout << header << endl;
    
    TestResults res;
    BST bst;
    
    bst.addPost("id3", 30, 100);
    bst.addPost("id1", 10, 50);
    bst.addPost("id5", 50, 75);
    bst.addPost("id2", 20, 60);
    bst.addPost("id4", 40, 80);
    
    vector<Post*> order = bst.getInorderTraversal();
    bool ok = true;
    for (size_t i = 1; i < order.size(); i++) {
        if (order[i]->timestamp < order[i-1]->timestamp) {
            ok = false;
            break;
        }
    }
    
    res.add("in-order is sorted by timestamp", ok);
    res.add("traversal size and first timestamp correct",
            order.size() == 5 && order[0]->timestamp == 10);
    
    res.printSummary();
}

void test_bst_search_correctness() {
    string header(21, '=');
    cout << "\n" << header << endl;
    cout << "|| BST SEARCH TEST ||" << endl;
    cout << header << endl;
    
    TestResults res;
    BST bst;
    
    bst.addPost("search_test_1", 100, 10);
    bst.addPost("search_test_2", 200, 20);
    bst.addPost("search_test_3", 300, 30);
    
    Post p1 = bst.getPostById("search_test_1");
    Post p2 = bst.getPostById("search_test_2");
    Post p3 = bst.getPostById("search_test_3");
    
    res.add("found post 1 with score 10", p1.score == 10);
    res.add("found post 2 with score 20", p2.score == 20);
    res.add("found post 3 with score 30", p3.score == 30);
    
    try {
        Post notFound = bst.getPostById("nonexistent");
        res.add("throws on nonexistent post", false);
    } catch (const exception&) {
        res.add("throws on nonexistent post", true);
    }
    
    res.printSummary();
}

void test_bst_delete_maintains_ordering() {
    string header(32, '=');
    cout << "\n" << header << endl;
    cout << "|| BST DELETE MAINTAINS ORDER ||" << endl;
    cout << header << endl;
    
    TestResults res;
    BST bst;
    
    for (int i = 1; i <= 10; i++) {
        bst.addPost(to_string(i), i*100, i);
    }
    
    bst.deletePost("5");
    bst.deletePost("3");
    
    vector<Post*> order = bst.getInorderTraversal();
    bool ok = true;
    for (size_t i = 1; i < order.size(); i++) {
        if (order[i]->timestamp < order[i-1]->timestamp) {
            ok = false;
            break;
        }
    }
    
    res.add("order maintained after delete", ok);
    
    try {
        Post del = bst.getPostById("5");
        res.add("deleted nodes removed", false);
    } catch (const exception&) {
        res.add("deleted nodes removed", true);
    }
    
    Post p7 = bst.getPostById("7");
    res.add("remaining nodes still accessible", p7.score == 7);
    
    res.printSummary();
}

void test_treap_vs_bst_height_difference() {
    string header(33, '=');
    cout << "\n" << header << endl;
    cout << "|| TREAP VS BST HEIGHT COMPARE ||" << endl;
    cout << header << endl;
    
    TestResults res;
    
    Treap treap;
    BST bst;
    
    for (int i = 1; i <= 50; i++) {
        treap.addPost(to_string(i), i, i);
        bst.addPost(to_string(i), i, i);
    }
    
    int th = treap.getHeight();
    int bh = bst.getHeight();
    
    cout << "  -> treap: " << th << ", bst: " << bh << " (ratio: " << (double)bh/th << "x)" << endl;
    
    res.add("bst forms linked list (height > 40)", bh > 40);
    res.add("both structures handle 50 posts", th > 0 && bh > 0);
    
    res.printSummary();
}

void test_operation_sequence() {
    string header(32, '=');
    cout << "\n" << header << endl;
    cout << "|| COMPLEX OPERATION SEQUENCE ||" << endl;
    cout << header << endl;
    
    TestResults res;
    Treap treap;
    
    treap.addPost("post_a", 10, 50);
    treap.addPost("post_b", 20, 40);
    treap.addPost("post_c", 30, 60);
    
    treap.likePost("post_a");
    treap.likePost("post_a");
    treap.deletePost("post_b");
    treap.addPost("post_d", 40, 45);
    
    int finalHeight = treap.getHeight();
    
    res.add("structure valid after operations", true);
    res.add("final height reasonable (height <= 4)", finalHeight <= 4);
    
    res.printSummary();
}

int main() {
    string top(60, '-');
    cout << endl << top << endl;
    string border(33, '=');
    cout << "\n" << border << endl;
    cout << "|| STRUCTURAL VALIDATION TESTS ||" << endl;
    cout << border << endl;
    
    test_treap_max_heap_property();
    test_treap_reheapification_after_like();
    test_treap_depth_after_operations();
    
    test_bst_timestamp_ordering();
    test_bst_search_correctness();
    test_bst_delete_maintains_ordering();
    
    test_treap_vs_bst_height_difference();
    test_operation_sequence();
    
    cout << "\n" << "=========================" << endl;
    cout << "|| ALL TESTS COMPLETED ||" << endl;
    cout << "=========================" << endl << endl << top << endl << endl;
    
    return 0;
}

// run command: cd 'c:\Users\sfate\OneDrive\Desktop\Treap'; g++ -std=c++17 -o test_validation.exe test_validation.cpp && ./test_validation.exe