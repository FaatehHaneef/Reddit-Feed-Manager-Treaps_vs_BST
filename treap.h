#ifndef TREAP_H
#define TREAP_H

#include <string>
#include <vector>
#include <random>
#include <stdexcept>
#include <algorithm>
#include <fstream>

using namespace std;

struct Post {
    string postid;
    long long timestamp;
    int score;
    
    Post() : postid(""), timestamp(0), score(0) {}
    Post(string id, long long ts, int sc) : postid(id), timestamp(ts), score(sc) {}
};

struct TreapNode {
    string postid;
    long long timestamp;
    int score;
    int priority;
    TreapNode* left;
    TreapNode* right;
    
    TreapNode(string id, long long ts, int sc, int prio) 
        : postid(id), timestamp(ts), score(sc), priority(prio), 
          left(nullptr), right(nullptr) {}
};

class Treap {
private:
    TreapNode* root;
    mt19937 rng;
    long long rotationCount;
    
    int getRandomPriority() {
        uniform_int_distribution<int> dist(1, 1000000);
        return dist(rng);
    }
    
    TreapNode* rotateRight(TreapNode* node) {
        if (!node || !node->left) return node;
        rotationCount++;
        TreapNode* left = node->left;
        node->left = left->right;
        left->right = node;
        return left;
    }
    
    TreapNode* rotateLeft(TreapNode* node) {
        if (!node || !node->right) return node;
        rotationCount++;
        TreapNode* right = node->right;
        node->right = right->left;
        right->left = node;
        return right;
    }
    
    TreapNode* insertNode(TreapNode* node, string postid, long long timestamp, int score) {
        if (!node) {
            return new TreapNode(postid, timestamp, score, score);
        }
        
        if (timestamp < node->timestamp) {
            node->left = insertNode(node->left, postid, timestamp, score);
            // Maintain max-heap property: rotate up if left child has higher score
            while (node->left && node->left->score > node->score) {
                node = rotateRight(node);
            }
        } 
        else if (timestamp > node->timestamp) {
            node->right = insertNode(node->right, postid, timestamp, score);
            // Maintain max-heap property: rotate up if right child has higher score
            while (node->right && node->right->score > node->score) {
                node = rotateLeft(node);
            }
        }
        else {
            if (postid == node->postid) {
                node->score = score;
                node->priority = score;
                return node;
            }
            
            node->right = insertNode(node->right, postid, timestamp, score);
            while (node->right && node->right->score > node->score) {
                node = rotateLeft(node);
            }
        }
        return node;
    }
    
    TreapNode* searchNode(TreapNode* node, const string& postid) {
        if (!node) return nullptr;
        if (node->postid == postid) return node;
        TreapNode* res = searchNode(node->left, postid);
        if (res) return res;
        return searchNode(node->right, postid);
    }
    
    TreapNode* deleteNode(TreapNode* node, const string& postid) {
        if (!node) return nullptr;
        if (node->postid == postid) {
            if (!node->left && !node->right) {
                delete node;
                return nullptr;
            }
            if (!node->left) {
                TreapNode* temp = node->right;
                delete node;
                return temp;
            }
            if (!node->right) {
                TreapNode* temp = node->left;
                delete node;
                return temp;
            }
            if (node->left->priority > node->right->priority) {
                node = rotateRight(node);
                node->right = deleteNode(node->right, postid);
            } else {
                node = rotateLeft(node);
                node->left = deleteNode(node->left, postid);
            }
            return node;
        }
        node->left = deleteNode(node->left, postid);
        node->right = deleteNode(node->right, postid);
        return node;
    }
    
    TreapNode* findMaxScore(TreapNode* node, TreapNode* cur) {
        if (!node) return cur;
        if (!cur || node->score > cur->score) {
            cur = node;
        }
        cur = findMaxScore(node->left, cur);
        cur = findMaxScore(node->right, cur);
        return cur;
    }
    
    void collectKMostRecent(TreapNode* node, int k, vector<Post>& result) {
        if (!node || (int)result.size() >= k) return;
        collectKMostRecent(node->right, k, result);
        if ((int)result.size() < k) {
            result.push_back(Post(node->postid, node->timestamp, node->score));
        }
        collectKMostRecent(node->left, k, result);
    }
    
    int calculateHeight(TreapNode* node) const {
        if (!node) return -1;
        return 1 + max(calculateHeight(node->left), calculateHeight(node->right));
    }
    
    int countNodes(TreapNode* node) const {
        if (!node) return 0;
        return 1 + countNodes(node->left) + countNodes(node->right);
    }
    
    void destroyTree(TreapNode* node) {
        if (!node) return;
        destroyTree(node->left);
        destroyTree(node->right);
        delete node;
    }
    
    void serializeNode(TreapNode* node, ofstream& file) {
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
        file.write((char*)&node->priority, sizeof(int));
        
        serializeNode(node->left, file);
        serializeNode(node->right, file);
    }
    
    static TreapNode* deserializeNode(ifstream& file) {
        int marker;
        file.read((char*)&marker, sizeof(int));
        
        if (marker == 0) return nullptr;
        
        size_t idLen;
        file.read((char*)&idLen, sizeof(size_t));
        char idBuffer[256];
        file.read(idBuffer, idLen);
        string postid(idBuffer, idLen);
        
        long long timestamp;
        int score, priority;
        file.read((char*)&timestamp, sizeof(long long));
        file.read((char*)&score, sizeof(int));
        file.read((char*)&priority, sizeof(int));
        
        TreapNode* node = new TreapNode(postid, timestamp, score, priority);
        node->left = deserializeNode(file);
        node->right = deserializeNode(file);
        
        return node;
    }
    
    void mergeTree(TreapNode* node) {
        if (!node) return;
        mergeTree(node->left);
        addPost(node->postid, node->timestamp, node->score);
        mergeTree(node->right);
    }
    
    TreapNode* reheapifyUp(TreapNode* node, const string& postid) {
        if (!node) return nullptr;
        
        if (node->postid == postid) {
            return node;  // Found the node, return it as-is (parent will handle rotation)
        }
        
        if (node->left) {
            node->left = reheapifyUp(node->left, postid);
            // If left child has higher score, rotate right
            if (node->left && node->left->score > node->score) {
                node = rotateRight(node);
            }
        }
        
        if (node->right) {
            node->right = reheapifyUp(node->right, postid);
            // If right child has higher score, rotate left
            if (node->right && node->right->score > node->score) {
                node = rotateLeft(node);
            }
        }
        
        return node;
    }
    
public:
    Treap() : root(nullptr), rotationCount(0) {
        random_device rd;
        rng.seed(rd());
    }
    
    ~Treap() { destroyTree(root); }
    
    Treap(Treap&& other) noexcept : root(other.root), rotationCount(other.rotationCount) {
        other.root = nullptr;
        other.rotationCount = 0;
    }
    
    Treap& operator=(Treap&& other) noexcept {
        if (this != &other) {
            destroyTree(root);
            root = other.root;
            rotationCount = other.rotationCount;
            other.root = nullptr;
            other.rotationCount = 0;
        }
        return *this;
    }
    
    void addPost(const string& postid, long long timestamp, int score) {
        if (postid.empty() || timestamp <= 0) return;
        if (score < 0) score = 0;
        root = insertNode(root, postid, timestamp, score);
    }
    
    void likePost(const string& postid) {
        TreapNode* node = searchNode(root, postid);
        if (node) {
            node->score++;
            node->priority = node->score;
            // Reheapify from this node upward
            root = reheapifyUp(root, postid);
        }
    }
    
    Post getPostById(const string& postid) {
        TreapNode* node = searchNode(root, postid);
        if (!node) throw runtime_error("Post not found: " + postid);
        return Post(node->postid, node->timestamp, node->score);
    }
    
    void deletePost(const string& postid) {
        if (searchNode(root, postid)) {
            root = deleteNode(root, postid);
        }
    }
    
    Post getMostPopular() {
        if (!root) throw runtime_error("No posts");
        TreapNode* maxNode = findMaxScore(root, root);
        return Post(maxNode->postid, maxNode->timestamp, maxNode->score);
    }
    
    vector<Post> getMostRecent(int k) {
        vector<Post> result;
        if (k > 0) collectKMostRecent(root, k, result);
        return result;
    }
    
    int getHeight() const { return calculateHeight(root); }
    int getNodeCount() const { return countNodes(root); }
    long long getRotationCount() const { return rotationCount; }
    bool isEmpty() const { return root == nullptr; }
    
    void serializeToFile(const string& filename) {
        ofstream file(filename, ios::binary);
        if (!file) throw runtime_error("Failed to open file for writing: " + filename);
        serializeNode(root, file);
        file.close();
    }
    
    static Treap deserializeFromFile(const string& filename) {
        ifstream file(filename, ios::binary);
        if (!file) throw runtime_error("Failed to open file for reading: " + filename);
        Treap treap;
        treap.root = deserializeNode(file);
        file.close();
        return treap;
    }
    
    void merge(const Treap& other) {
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
    
    void exportNodeToJSON(TreapNode* node, ofstream& file, bool& first) const {
        if (!node) return;
        
        if (!first) file << ",\n";
        first = false;
        
        file << "  \"" << node->postid << "\": {";
        file << "\"score\": " << node->score << ", ";
        file << "\"timestamp\": " << node->timestamp << ", ";
        file << "\"priority\": " << node->priority << ", ";
        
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
    
    void exportNodeToJSONFix(TreapNode* node, ofstream& file) const {
        if (!node) return;
        
        vector<pair<string, TreapNode*>> entries;
        collectAllNodes(node, entries);
        
        for (size_t i = 0; i < entries.size(); i++) {
            if (i > 0) file << ",\n";
            TreapNode* n = entries[i].second;
            file << "  \"" << n->postid << "\": {";
            file << "\"score\": " << n->score << ", ";
            file << "\"timestamp\": " << n->timestamp << ", ";
            file << "\"priority\": " << n->priority << ", ";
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
    
    void collectAllNodes(TreapNode* node, vector<pair<string, TreapNode*>>& entries) const {
        if (!node) return;
        collectAllNodes(node->left, entries);
        entries.push_back({node->postid, node});
        collectAllNodes(node->right, entries);
    }
    
    void exportAllNodes(TreapNode* node, ofstream& file) const {
        if (!node) return;
        
        // Collect all nodes in pre-order: parent first, then left, then right
        vector<TreapNode*> allNodes;
        collectPreOrder(node, allNodes);
        
        // Now output them
        for (size_t i = 0; i < allNodes.size(); i++) {
            if (i > 0) file << ",\n";
            TreapNode* n = allNodes[i];
            file << "  \"" << n->postid << "\": {";
            file << "\"score\": " << n->score << ", ";
            file << "\"timestamp\": " << n->timestamp << ", ";
            file << "\"priority\": " << n->priority << ", ";
            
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
    
    void collectPreOrder(TreapNode* node, vector<TreapNode*>& result) const {
        if (!node) return;
        result.push_back(node);
        collectPreOrder(node->left, result);
        collectPreOrder(node->right, result);
    }
    
    void inorderTraverse(TreapNode* node, vector<Post*>& result) {
        if (!node) return;
        inorderTraverse(node->left, result);
        result.push_back(new Post(node->postid, node->timestamp, node->score));
        inorderTraverse(node->right, result);
    }
};

#endif
