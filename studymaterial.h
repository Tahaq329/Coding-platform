#ifndef STUDYMATERIAL_H
#define STUDYMATERIAL_H

#include <iostream>
#include <string>
#include <vector>

using namespace std;

struct StudyMaterial {
    int id;
    string topic;
    string title;
    string description;
    string pdfFilePath;
    string difficulty;
    vector<string> relatedProblems;
    
    string serialize() const {
        string result = to_string(id) + "|" + 
                       topic + "|" + 
                       title + "|" + 
                       description + "|" + 
                       pdfFilePath + "|" + 
                       difficulty + "|";
        
        for (size_t i = 0; i < relatedProblems.size(); i++) {
            if (i > 0) result += ",";
            result += relatedProblems[i];
        }
        return result;
    }
    
    static StudyMaterial deserialize(const string& data) {
    StudyMaterial material;
    
    vector<string> tokens;
    size_t start = 0;
    size_t end = data.find('|');
    
    while (end != string::npos) {
        tokens.push_back(data.substr(start, end - start));
        start = end + 1;
        end = data.find('|', start);
    }
    tokens.push_back(data.substr(start));
    
    if (tokens.size() >= 7) {
        material.id = stoi(tokens[0]);
        material.topic = tokens[1];
        material.title = tokens[2];
        material.description = tokens[3];
        material.pdfFilePath = tokens[4];
        material.difficulty = tokens[5];
        
        if (!tokens[6].empty()) {
            start = 0;
            end = tokens[6].find(',');
            
            while (end != string::npos) {
                material.relatedProblems.push_back(tokens[6].substr(start, end - start));
                start = end + 1;
                end = tokens[6].find(',', start);
            }
            material.relatedProblems.push_back(tokens[6].substr(start));
        }
    }
    
    return material;
    }
};

#endif