#ifndef BTREE_H
#define BTREE_H

#include <iostream>
#include <vector>
#include <string>

using namespace std;

class BTreeNode {
public:
    vector<string> keys;
    vector<vector<string>> values;  
    vector<BTreeNode*> children;
    bool isLeaf;
    int degree;
    
    BTreeNode(int t, bool leaf) : isLeaf(leaf), degree(t) {
        keys.reserve(2*t-1);
        values.reserve(2*t-1);
        children.reserve(2*t);
    }
    
    void traverse() {
        for (size_t i = 0; i < keys.size(); i++) {
            if (!isLeaf) {
                children[i]->traverse();
            }
            cout << "(" << keys[i] << ":[";
            for (size_t j = 0; j < values[i].size(); j++) {
                if (j > 0) cout << ",";
                cout << values[i][j];
            }
            cout << "]) ";
        }
        if (!isLeaf) {
            children[keys.size()]->traverse();
        }
    }
    
    vector<string> search(const string& key) {
        vector<string> result;
        size_t i = 0;
        while (i < keys.size() && key > keys[i]) {
            i++;
        }
        
        if (i < keys.size() && keys[i] == key) {
            result.insert(result.end(), values[i].begin(), values[i].end());
        }
        
        if (!isLeaf) {
            vector<string> childResult = children[i]->search(key);
            result.insert(result.end(), childResult.begin(), childResult.end());
        }
        
        return result;
    }
    
    void insertInLeaf(const string& key, const string& value) {
        int i = 0;
        while (i < keys.size() && key > keys[i]) {
            i++;
        }
        
        if (i < keys.size() && keys[i] == key) {
            values[i].push_back(value);
        } else {
            keys.insert(keys.begin() + i, key);
            values.insert(values.begin() + i, vector<string>{value});
        }
    }
    
    bool isFull() {
        return keys.size() == (2*degree - 1);
    }
};

class BTree {
private:
    BTreeNode* root;
    int degree;
    
    void splitChild(BTreeNode* parent, int i, BTreeNode* child) {
        BTreeNode* newChild = new BTreeNode(degree, child->isLeaf);
        
        for (int j = 0; j < degree - 1; j++) {
            newChild->keys.push_back(child->keys[degree + j]);
            newChild->values.push_back(child->values[degree + j]);
        }
        
        if (!child->isLeaf) {
            for (int j = 0; j < degree; j++) {
                newChild->children.push_back(child->children[degree + j]);
            }
        }
        
        parent->keys.insert(parent->keys.begin() + i, child->keys[degree - 1]);
        parent->values.insert(parent->values.begin() + i, child->values[degree - 1]);
        
        parent->children.insert(parent->children.begin() + i + 1, newChild);
        
        child->keys.resize(degree - 1);
        child->values.resize(degree - 1);
        if (!child->isLeaf) {
            child->children.resize(degree);
        }
    }
    
    void insertNonFull(BTreeNode* node, const string& key, const string& value) {
        if (node->isLeaf) {
            node->insertInLeaf(key, value);
        } else {
            int i = node->keys.size() - 1;
            while (i >= 0 && key < node->keys[i]) {
                i--;
            }
            i++;
            
            if (node->children[i]->isFull()) {
                splitChild(node, i, node->children[i]);
                if (key > node->keys[i]) {
                    i++;
                }
            }
            
            insertNonFull(node->children[i], key, value);
        }
    }
    
public:
    BTree(int t = 3) : root(nullptr), degree(t) {}
    
    vector<string> search(const string& key) {
        if (root == nullptr) {
            return vector<string>();
        }
        return root->search(key);
    }
    
    void insert(const string& key, const string& value) {
        if (root == nullptr) {
            root = new BTreeNode(degree, true);
            root->keys.push_back(key);
            root->values.push_back(vector<string>{value});
        } else {
            if (root->isFull()) {
                BTreeNode* newRoot = new BTreeNode(degree, false);
                newRoot->children.push_back(root);
                splitChild(newRoot, 0, root);
                root = newRoot;
            }
            insertNonFull(root, key, value);
        }
    }
    
    void traverse() {
        if (root != nullptr) {
            root->traverse();
            cout << endl;
        }
    }
};

#endif