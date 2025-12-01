#ifndef BST_H
#define BST_H

#include <string>
#include <vector>
#include <stdexcept>
#include <algorithm>
#include <functional>
#include <fstream>

using namespace std;

struct BSTNode {
    string postid;
    long long timestamp;
    int score;
    BSTNode* left;
    BSTNode* right;
    
    BSTNode(string id, long long ts, int sc) 
        : postid(id), timestamp(ts), score(sc), left(nullptr), right(nullptr) {}
};

class BST {
private:
    BSTNode* root;
    int maxScoreInTree;
    string maxScorePostId;
    
    BSTNode* insertNode(BSTNode* node, string postid, long long timestamp, int score) {
        if (!node) {
            return new BSTNode(postid, timestamp, score);
        }
        
        BSTNode* current = node;
        while (true) {
            if (timestamp < current->timestamp) {
                if (!current->left) {
                    current->left = new BSTNode(postid, timestamp, score);
                    break;
                }
                current = current->left;
            } else {
                if (!current->right) {
                    current->right = new BSTNode(postid, timestamp, score);
                    break;
                }
                current = current->right;
            }
        }
        return node;
    }
    
    BSTNode* searchNode(BSTNode* node, const string& postid) {
        if (!node) return nullptr;
        if (node->postid == postid) return node;
        BSTNode* res = searchNode(node->left, postid);
        if (res) return res;
        return searchNode(node->right, postid);
    }
    
    void findMaxScore(BSTNode* node) {
        if (!node) return;
        if (node->score > maxScoreInTree) {
            maxScoreInTree = node->score;
            maxScorePostId = node->postid;
        }
        findMaxScore(node->left);
        findMaxScore(node->right);
    }
    
    void findMaxScoreFull(BSTNode* node, int& maxScore, string& maxId) {
        if (!node) return;
        if (node->score > maxScore) {
            maxScore = node->score;
            maxId = node->postid;
        }
        findMaxScoreFull(node->left, maxScore, maxId);
        findMaxScoreFull(node->right, maxScore, maxId);
    }
    
    BSTNode* findFirstOccurrence(BSTNode* node, const string& postid) {
        if (!node) return nullptr;
        if (node->postid == postid) return node;
        BSTNode* left_res = findFirstOccurrence(node->left, postid);
        if (left_res) return left_res;
        return findFirstOccurrence(node->right, postid);
    }
    
    BSTNode* findMin(BSTNode* node) {
        while (node && node->left) {
            node = node->left;
        }
        return node;
    }
    
    BSTNode* deleteNode(BSTNode* node, const string& postid) {
        if (!node) return nullptr;
        if (node->postid == postid) {
            if (!node->left && !node->right) {
                delete node;
                return nullptr;
            }
            if (!node->left) {
                BSTNode* temp = node->right;
                delete node;
                return temp;
            }
            if (!node->right) {
                BSTNode* temp = node->left;
                delete node;
                return temp;
            }
            BSTNode* successor = findMin(node->right);
            node->postid = successor->postid;
            node->timestamp = successor->timestamp;
            node->score = successor->score;
            node->right = deleteNode(node->right, successor->postid);
            return node;
        }
        node->left = deleteNode(node->left, postid);
        node->right = deleteNode(node->right, postid);
        return node;
    }
    
    int calculateHeight(BSTNode* node) const {
        if (!node) return -1;
        return 1 + max(calculateHeight(node->left), calculateHeight(node->right));
    }
    
    int countNodes(BSTNode* node) const {
        if (!node) return 0;
        return 1 + countNodes(node->left) + countNodes(node->right);
    }
    
    void destroyTree(BSTNode* node) {
        if (!node) return;
        destroyTree(node->left);
        destroyTree(node->right);
        delete node;
    }
    
    void serializeNode(BSTNode* node, ofstream& file) {
        if (!node) {
            int nullMarker = 0;
            file.write((char*)&nullMarker, sizeof(int));
            return;
        }
        int marker = 1;
        file.write((char*)&marker, sizeof(int));
        
        size_t idLen = node->postid.length();
        file.write((char*)&idLen, sizeof(size_t));
        file.write(node->postid.c_str(), idLen);
        file.write((char*)&node->timestamp, sizeof(long long));
        file.write((char*)&node->score, sizeof(int));
        
        serializeNode(node->left, file);
        serializeNode(node->right, file);
    }
    
    static BSTNode* deserializeNode(ifstream& file) {
        int marker;
        file.read((char*)&marker, sizeof(int));
        
        if (marker == 0) return nullptr;
        
        size_t idLen;
        file.read((char*)&idLen, sizeof(size_t));
        char idBuffer[256];
        file.read(idBuffer, idLen);
        string postid(idBuffer, idLen);
        
        long long timestamp;
        int score;
        file.read((char*)&timestamp, sizeof(long long));
        file.read((char*)&score, sizeof(int));
        
        BSTNode* node = new BSTNode(postid, timestamp, score);
        node->left = deserializeNode(file);
        node->right = deserializeNode(file);
        
        return node;
    }
    
    void mergeTree(BSTNode* node) {
        if (!node) return;
        mergeTree(node->left);
        addPost(node->postid, node->timestamp, node->score);
        mergeTree(node->right);
    }
    
public:
    BST() : root(nullptr), maxScoreInTree(-1), maxScorePostId("") {}
    ~BST() { destroyTree(root); }
    
    BST(BST&& other) noexcept : root(other.root), maxScoreInTree(other.maxScoreInTree), 
                                  maxScorePostId(other.maxScorePostId) {
        other.root = nullptr;
        other.maxScoreInTree = -1;
        other.maxScorePostId = "";
    }
    
    BST& operator=(BST&& other) noexcept {
        if (this != &other) {
            destroyTree(root);
            root = other.root;
            maxScoreInTree = other.maxScoreInTree;
            maxScorePostId = other.maxScorePostId;
            other.root = nullptr;
            other.maxScoreInTree = -1;
            other.maxScorePostId = "";
        }
        return *this;
    }
    
    void addPost(const string& postid, long long timestamp, int score) {
        if (postid.empty() || timestamp <= 0) return;
        if (score < 0) score = 0;
        root = insertNode(root, postid, timestamp, score);
        
        if (score > maxScoreInTree) {
            maxScoreInTree = score;
            maxScorePostId = postid;
        }
    }
    
    void likePost(const string& postid) {
        BSTNode* node = searchNode(root, postid);
        if (node) node->score++;
    }
    
    Post getPostById(const string& postid) {
        BSTNode* node = searchNode(root, postid);
        if (!node) throw runtime_error("Post not found: " + postid);
        return Post(node->postid, node->timestamp, node->score);
    }
    
    void deletePost(const string& postid) {
        if (searchNode(root, postid)) {
            root = deleteNode(root, postid);
        }
    }
    
    Post getMaxScore() {
        if (!root) throw runtime_error("No posts");
        
        // Do a complete scan to find the actual max
        int currentMax = -1;
        string maxId = "";
        findMaxScoreFull(root, currentMax, maxId);
        
        if (currentMax < 0 || maxId.empty()) {
            throw runtime_error("No valid posts in BST");
        }
        
        // Find FIRST occurrence of this ID (in case duplicates exist)
        BSTNode* node = findFirstOccurrence(root, maxId);
        if (!node) throw runtime_error("Max score post not found: " + maxId);
        
        // Return the one with highest score
        return Post(node->postid, node->timestamp, currentMax);
    }
    
    vector<Post> getMostRecent(int k) {
        vector<Post> result;
        if (k > 0) {
            function<void(BSTNode*, int, vector<Post>&)> collect = 
                [&](BSTNode* node, int k, vector<Post>& result) {
                    if (!node || (int)result.size() >= k) return;
                    collect(node->right, k, result);
                    if ((int)result.size() < k) {
                        result.push_back(Post(node->postid, node->timestamp, node->score));
                    }
                    collect(node->left, k, result);
                };
            collect(root, k, result);
        }
        return result;
    }
    
    int getHeight() const { return calculateHeight(root); }
    int getNodeCount() const { return countNodes(root); }
    bool isEmpty() const { return root == nullptr; }
    
    void serializeToFile(const string& filename) {
        ofstream file(filename, ios::binary);
        if (!file) throw runtime_error("Failed to open file for writing: " + filename);
        serializeNode(root, file);
        file.close();
    }
    
    static BST deserializeFromFile(const string& filename) {
        ifstream file(filename, ios::binary);
        if (!file) throw runtime_error("Failed to open file for reading: " + filename);
        BST bst;
        bst.root = deserializeNode(file);
        file.close();
        return bst;
    }
    
    void merge(const BST& other) {
        mergeTree(other.root);
    }
    
    void exportStructureToJSON(const string& filename) const {
        ofstream file(filename);
        if (!file) throw runtime_error("Failed to open file for writing: " + filename);
        
        file << "{\n\"root\": ";
        if (root) {
            file << "\"" << root->postid << "\"";
        } else {
            file << "null";
        }
        file << ",\n\"nodes\": {\n";
        
        exportAllNodes(root, file);
        
        file << "\n}\n}\n";
        file.close();
    }
    
    vector<Post*> getInorderTraversal() {
        vector<Post*> result;
        inorderTraverse(root, result);
        return result;
    }
    
private:
    
    void exportNodeToJSON(BSTNode* node, ofstream& file, bool& first) const {
        if (!node) return;
        
        if (!first) file << ",\n";
        first = false;
        
        file << "  \"" << node->postid << "\": {";
        file << "\"score\": " << node->score << ", ";
        file << "\"timestamp\": " << node->timestamp << ", ";
        
        if (node->left) {
            file << "\"left\": \"" << node->left->postid << "\"";
        } else {
            file << "\"left\": null";
        }
        
        file << ", ";
        
        if (node->right) {
            file << "\"right\": \"" << node->right->postid << "\"";
        } else {
            file << "\"right\": null";
        }
        
        file << "}";
        
        // Export child nodes
        if (node->left) exportNodeToJSON(node->left, file, first);
        if (node->right) exportNodeToJSON(node->right, file, first);
    }
    
    void exportNodeToJSONFix(BSTNode* node, ofstream& file) const {
        if (!node) return;
        
        vector<pair<string, BSTNode*>> entries;
        collectAllNodes(node, entries);
        
        for (size_t i = 0; i < entries.size(); i++) {
            if (i > 0) file << ",\n";
            BSTNode* n = entries[i].second;
            file << "  \"" << n->postid << "\": {";
            file << "\"score\": " << n->score << ", ";
            file << "\"timestamp\": " << n->timestamp << ", ";
            if (n->left) {
                file << "\"left\": \"" << n->left->postid << "\"";
            } else {
                file << "\"left\": null";
            }
            file << ", ";
            if (n->right) {
                file << "\"right\": \"" << n->right->postid << "\"";
            } else {
                file << "\"right\": null";
            }
            file << "}";
        }
    }
    
    void collectAllNodes(BSTNode* node, vector<pair<string, BSTNode*>>& entries) const {
        if (!node) return;
        collectAllNodes(node->left, entries);
        entries.push_back({node->postid, node});
        collectAllNodes(node->right, entries);
    }
    
    void exportAllNodes(BSTNode* node, ofstream& file) const {
        if (!node) return;
        
        // Collect all nodes in pre-order: parent first, then left, then right
        vector<BSTNode*> allNodes;
        collectPreOrder(node, allNodes);
        
        // Now output them
        for (size_t i = 0; i < allNodes.size(); i++) {
            if (i > 0) file << ",\n";
            BSTNode* n = allNodes[i];
            file << "  \"" << n->postid << "\": {";
            file << "\"score\": " << n->score << ", ";
            file << "\"timestamp\": " << n->timestamp << ", ";
            
            if (n->left) {
                file << "\"left\": \"" << n->left->postid << "\"";
            } else {
                file << "\"left\": null";
            }
            
            file << ", ";
            
            if (n->right) {
                file << "\"right\": \"" << n->right->postid << "\"";
            } else {
                file << "\"right\": null";
            }
            
            file << "}";
        }
    }
    
    void collectPreOrder(BSTNode* node, vector<BSTNode*>& result) const {
        if (!node) return;
        result.push_back(node);
        collectPreOrder(node->left, result);
        collectPreOrder(node->right, result);
    }
    
    void inorderTraverse(BSTNode* node, vector<Post*>& result) {
        if (!node) return;
        inorderTraverse(node->left, result);
        result.push_back(new Post(node->postid, node->timestamp, node->score));
        inorderTraverse(node->right, result);
    }
};

#endif
