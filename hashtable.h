#ifndef HASHTABLE_H
#define HASHTABLE_H

#include <iostream>
#include <vector>
#include <string>

using namespace std;

template<typename K>
struct KeyHash {
    size_t operator()(const K& key) const {
        return static_cast<size_t>(key);
    }
};

template<>
struct KeyHash<string> {
    size_t operator()(const string& key) const {
        size_t hash = 5381;
        for (char c : key) {
            hash = ((hash << 5) + hash) + c; 
        }
        return hash;
    }
};

template<typename K, typename V>
struct HashNode {
    K key;
    V value;
    HashNode* next;
    
    HashNode(K k, V v) : key(k), value(v), next(nullptr) {}
};

template<typename K, typename V>
class HashTable {
private:
    vector<HashNode<K, V>*> table;
    int capacity;
    int size;
    
    int hashFunction(const K& key) {
        KeyHash<K> hasher;
        return hasher(key) % capacity;
    }
    
public:
    HashTable(int cap = 100) : capacity(cap), size(0) {
        table.resize(capacity, nullptr);
    }
    
    void insert(const K& key, const V& value) {
        int index = hashFunction(key);
        
        // Create new node
        HashNode<K, V>* newNode = new HashNode<K, V>(key, value);
        
        if (table[index] == nullptr) {
            // Empty bucket, just insert
            table[index] = newNode;
        } else {
            // Check if key already exists in the chain
            HashNode<K, V>* current = table[index];
            HashNode<K, V>* prev = nullptr;
            
            while (current != nullptr) {
                if (current->key == key) {
                    // Key exists, update value
                    current->value = value;
                    delete newNode;  // Don't leak memory
                    return;
                }
                prev = current;
                current = current->next;
            }
            
            // Key doesn't exist, append to end of chain
            prev->next = newNode;
        }
        size++;
    }
    
    V get(const K& key) {
        int index = hashFunction(key);
        HashNode<K, V>* current = table[index];
        
        while (current != nullptr) {
            if (current->key == key) {
                return current->value;
            }
            current = current->next;
        }
        
        return V();
    }
    
    bool contains(const K& key) {
        int index = hashFunction(key);
        HashNode<K, V>* current = table[index];
        
        while (current != nullptr) {
            if (current->key == key) {
                return true;
            }
            current = current->next;
        }
        return false;
    }
    
    vector<K> getAllKeys() {
        vector<K> keys;
        for (int i = 0; i < capacity; i++) {
            HashNode<K, V>* current = table[i];
            while (current != nullptr) {
                keys.push_back(current->key);
                current = current->next;
            }
        }
        return keys;
    }
    
    ~HashTable() {
        for (int i = 0; i < capacity; i++) {
            HashNode<K, V>* current = table[i];
            while (current != nullptr) {
                HashNode<K, V>* temp = current;
                current = current->next;
                delete temp;
            }
        }
    }
};

#endif