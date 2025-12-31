#ifndef DATABASE_H
#define DATABASE_H

#include <iostream>
#include <string>
#include <vector>
#include <fstream>
#include <sstream>
#include <ctime>
#include <sys/wait.h>
#include <signal.h>
#include <unistd.h>
#include <sys/resource.h>
#include "btree.h"
#include <iomanip>
#include <map>
#include "hashtable.h"
#include "studymaterial.h"
#include "simple_sandbox.h"

using namespace std;

struct User {
    string username;
    string passwordHash;
    string email;
    int points;
    vector<int> solvedProblems;
    vector<string> badges;
    time_t lastLogin;
    
    string serialize() const {
        stringstream ss;
        ss << username << "|" << passwordHash << "|" << email << "|" 
           << points << "|" << lastLogin << "|";
        
        for (size_t i = 0; i < solvedProblems.size(); i++) {
            if (i > 0) ss << ",";
            ss << solvedProblems[i];
        }
        ss << "|";
        
        for (size_t i = 0; i < badges.size(); i++) {
            if (i > 0) ss << ",";
            ss << badges[i];
        }
        return ss.str();
    }
    
    static User deserialize(const string& data) {
        User user;
        stringstream ss(data);
        string token;
        vector<string> tokens;
        
        while (getline(ss, token, '|')) {
            tokens.push_back(token);
        }
        
        if (tokens.size() >= 6) {
            user.username = tokens[0];
            user.passwordHash = tokens[1];
            user.email = tokens[2];
            user.points = stoi(tokens[3]);
            user.lastLogin = stol(tokens[4]);
            
            stringstream spss(tokens[5]);
            while (getline(spss, token, ',')) {
                if (!token.empty()) {
                    user.solvedProblems.push_back(stoi(token));
                }
            }
            
            if (tokens.size() > 6) {
                stringstream bss(tokens[6]);
                while (getline(bss, token, ',')) {
                    if (!token.empty()) {
                        user.badges.push_back(token);
                    }
                }
            }
        }
        
        return user;
    }
};

struct Problem {
    int id;
    string title;
    string description;
    string difficulty;
    string topic;
    int points;
    vector<pair<string, string>> testCases;
    
    string serialize() const {
        stringstream ss;
        
        string flat_desc = description;
        for (size_t i = 0; i < flat_desc.size(); i++) {
            if (flat_desc[i] == '\n') flat_desc[i] = ' ';
            else if (flat_desc[i] == '|') flat_desc[i] = '_';
            else if (flat_desc[i] == ';') flat_desc[i] = '_';
            else if (flat_desc[i] == '=') flat_desc[i] = '_';
            else if (flat_desc[i] == '>') flat_desc[i] = '_';
        }
        
        ss << id << "$$$" << title << "$$$" << flat_desc << "$$$" 
           << difficulty << "$$$" << topic<<"$$$" << points << "$$$";
        
        for (size_t i = 0; i < testCases.size(); i++) {
            string flat_input = testCases[i].first;
            string flat_output = testCases[i].second;
            
            for (size_t j = 0; j < flat_input.size(); j++) {
                if (flat_input[j] == '\n') flat_input[j] = ' ';
                else if (flat_input[j] == '|') flat_input[j] = '_';
                else if (flat_input[j] == ';') flat_input[j] = '_';
                else if (flat_input[j] == '=') flat_input[j] = '_';
                else if (flat_input[j] == '>') flat_input[j] = '_';
            }
            
            for (size_t j = 0; j < flat_output.size(); j++) {
                if (flat_output[j] == '\n') flat_output[j] = ' ';
                else if (flat_output[j] == '|') flat_output[j] = '_';
                else if (flat_output[j] == ';') flat_output[j] = '_';
                else if (flat_output[j] == '=') flat_output[j] = '_';
                else if (flat_output[j] == '>') flat_output[j] = '_';
            }
            
            ss << flat_input << "==>" << flat_output;
            if (i < testCases.size() - 1) ss << ";;;";
        }
        return ss.str();
    }
    
    static Problem deserialize(const string& data) {
        Problem problem;
        
        vector<string> parts;
        size_t start = 0;
        size_t end = data.find("$$$");
        
        while (end != string::npos) {
            parts.push_back(data.substr(start, end - start));
            start = end + 3;
            end = data.find("$$$", start);
        }
        parts.push_back(data.substr(start));
        
        if (parts.size() >= 7) {
            problem.id = stoi(parts[0]);
            problem.title = parts[1];
            problem.description = parts[2];
            problem.difficulty = parts[3];
            problem.topic = parts[4];  
            problem.points = stoi(parts[5]);
            
            string testCasesStr = parts[6];
            size_t pos = 0;
            while ((pos = testCasesStr.find(";;;")) != string::npos) {
                string testCase = testCasesStr.substr(0, pos);
                if (!testCase.empty()) {
                    size_t sep = testCase.find("==>");
                    if (sep != string::npos) {
                        string input = testCase.substr(0, sep);
                        string output = testCase.substr(sep + 3);
                        problem.testCases.push_back(make_pair(input, output));
                    }
                }
                testCasesStr.erase(0, pos + 3);
            }
            
            if (!testCasesStr.empty()) {
                size_t sep = testCasesStr.find("==>");
                if (sep != string::npos) {
                    string input = testCasesStr.substr(0, sep);
                    string output = testCasesStr.substr(sep + 3);
                    problem.testCases.push_back(make_pair(input, output));
                }
            }
        }
        
        return problem;
    }
};

struct Submission {
    int id;
    string username;
    int problemId;
    string code;
    int score;
    time_t timestamp;
    string status;
    
    string serialize() const {
        stringstream ss;
        ss << id << "|" << username << "|" << problemId << "|" 
           << score << "|" << timestamp << "|" << status << "|" << code;
        return ss.str();
    }
    
    static Submission deserialize(const string& data) {
        Submission sub;
        stringstream ss(data);
        string token;
        vector<string> tokens;
        
        while (getline(ss, token, '|')) {
            tokens.push_back(token);
        }
        
        if (tokens.size() >= 7) {
            sub.id = stoi(tokens[0]);
            sub.username = tokens[1];
            sub.problemId = stoi(tokens[2]);
            sub.score = stoi(tokens[3]);
            sub.timestamp = stol(tokens[4]);
            sub.status = tokens[5];
            sub.code = tokens[6];
        }
        
        return sub;
    }
};

class Database {
private:
    HashTable<string, User> users;
    HashTable<int, Problem> problems;
    HashTable<int, Submission> submissions;
    BTree userIndex;
    BTree submissionTimeIndex;
    
    int nextSubmissionId;
    int nextProblemId;

    HashTable<int, StudyMaterial> studyMaterials; 
    BTree studyTopicIndex;                        
    BTree studyDifficultyIndex;
    BTree problemTopicIndex;
    BTree problemDifficultyIndex;

    int nextMaterialId; 
    
    string hashPassword(const string& password) {
        size_t hash = 5381;
        for (size_t i = 0; i < password.size(); i++) {
            hash = ((hash << 5) + hash) + password[i];
        }
        return to_string(hash);
    }
    

    string compileAndTest(const string& code, const Problem& problem) {
    // Create unique filenames using better randomization
    string timestamp = to_string(time(0));
    string random_suffix = to_string(rand() % 100000);
    string filename = "/tmp/code_" + timestamp + "_" + random_suffix + ".cpp";
    string exename = "/tmp/exec_" + timestamp + "_" + random_suffix;
    
    // Write code to file
    ofstream codeFile(filename.c_str());
    if (!codeFile.is_open()) {
        return "COMPILE_ERROR|Cannot create temporary file";
    }
    codeFile << code;
    codeFile.close();
    
    // Step 1: Compile the code without sandbox first
    string compileCmd = "g++ '" + filename + "' -o '" + exename + "' -std=c++11 2>&1";
    
    FILE* pipe = popen(compileCmd.c_str(), "r");
    if (!pipe) {
        remove(filename.c_str());
        return "COMPILE_ERROR|Failed to start compiler";
    }
    
    char buffer[256];
    string compileOutput = "";
    while (fgets(buffer, sizeof(buffer), pipe) != NULL) {
        compileOutput += buffer;
    }
    int compileStatus = pclose(pipe);
    
    // Check compilation result
    if (compileStatus != 0 || compileOutput.find("error:") != string::npos) {
        remove(filename.c_str());
        remove(exename.c_str());
        return "COMPILE_ERROR|" + compileOutput;
    }
    
    // Verify executable exists
    if (access(exename.c_str(), X_OK) != 0) {
        remove(filename.c_str());
        return "COMPILE_ERROR|Executable not created after compilation";
    }
    
    // Step 2: Run test cases with sandbox
    int passed = 0;
    int total = problem.testCases.size();
    stringstream results;
    
    for (size_t i = 0; i < problem.testCases.size(); i++) {
        string input = problem.testCases[i].first;
        string expected = problem.testCases[i].second;
        
        // Clean the expected output first
        string cleanedExpected = expected;
        while (!cleanedExpected.empty() && 
               (cleanedExpected.back() == '\n' || 
                cleanedExpected.back() == '\r' || 
                cleanedExpected.back() == ' ' ||
                cleanedExpected.back() == '\t')) {
            cleanedExpected.pop_back();
        }
        
        // Run with sandbox - give it 3 seconds to be safe
        string output = SimpleSandbox::runWithTimeout(exename, input, 3, 256);
        
        // Handle special error cases
        if (output == "TIMEOUT") {
            results << "TIMEOUT:TC" << (i+1) << ";";
            continue;
        }
        
        if (output.find("MEMORY_ERROR") == 0) {
            results << "MEMORY_ERROR:TC" << (i+1) << ";";
            continue;
        }
        
        if (output.find("RUNTIME_ERROR") == 0) {
            results << "RUNTIME_ERROR:TC" << (i+1) << ";";
            continue;
        }
        
        if (output.find("ERROR") == 0) {
            results << "ERROR:TC" << (i+1) << ";";
            continue;
        }
        
        // Clean the actual output
        string cleanedOutput = output;
        while (!cleanedOutput.empty() && 
               (cleanedOutput.back() == '\n' || 
                cleanedOutput.back() == '\r' || 
                cleanedOutput.back() == ' ' ||
                cleanedOutput.back() == '\t')) {
            cleanedOutput.pop_back();
        }
        
        // Also clean leading whitespace
        while (!cleanedOutput.empty() && 
               (cleanedOutput.front() == '\n' || 
                cleanedOutput.front() == '\r' || 
                cleanedOutput.front() == ' ' ||
                cleanedOutput.front() == '\t')) {
            cleanedOutput.erase(0, 1);
        }
        
        while (!cleanedExpected.empty() && 
               (cleanedExpected.front() == '\n' || 
                cleanedExpected.front() == '\r' || 
                cleanedExpected.front() == ' ' ||
                cleanedExpected.front() == '\t')) {
            cleanedExpected.erase(0, 1);
        }
        
        // Compare outputs
        if (cleanedOutput == cleanedExpected) {
            passed++;
            results << "PASS:TC" << (i+1) << ";";
        } else {
            results << "FAIL:TC" << (i+1) << "|Exp:'" << cleanedExpected 
                    << "'|Got:'" << cleanedOutput << "';";
        }
    }
    
    // Step 3: Cleanup
    remove(filename.c_str());
    remove(exename.c_str());
    
    // Step 4: Determine result
    int score = total > 0 ? (passed * 100) / total : 0;
    string status = "failed";
    
    if (passed == total) {
        status = "accepted";
    } else if (passed > 0) {
        status = "partial";
    }
    
    return status + "|" + to_string(score) + "|" + to_string(passed) + "/" + 
           to_string(total) + "|" + results.str();
    }

    
    void addProblem(const Problem& problem) {
        problems.insert(problem.id, problem);
        problemDifficultyIndex.insert(problem.difficulty, to_string(problem.id));
        problemTopicIndex.insert(problem.topic, to_string(problem.id));  // Add this
        if (problem.id >= nextProblemId) {
            nextProblemId = problem.id + 1;
        }
    }
    
    static bool sortPairsDesc(const pair<string, int>& a, const pair<string, int>& b) {
        return b.second < a.second;
    }
    
    static bool sortIntsAsc(int a, int b) {
        return a < b;
    }
    
    static bool sortIntsDesc(int a, int b) {
        return b < a;
    }
    
    static bool sortPairsAsc(const pair<string, int>& a, const pair<string, int>& b) {
        return a.second < b.second;
    }

public:
     Database() : userIndex(3), problemDifficultyIndex(3), 
                 problemTopicIndex(3), submissionTimeIndex(3),  // Add this
                 studyTopicIndex(3), studyDifficultyIndex(3),   
                 nextSubmissionId(1), nextProblemId(1),
                 nextMaterialId(1) {                            
    users = HashTable<string, User>(100);
    problems = HashTable<int, Problem>(50);
    submissions = HashTable<int, Submission>(1000);
    studyMaterials = HashTable<int, StudyMaterial>(50);
    
    // Initialize random seed for unique filenames
    srand(time(0));
    
    // Clean up old temporary files
    cleanupTempFiles();
}

    void initializeSampleMaterials() {
        StudyMaterial m1;
        m1.id = 1;
        m1.topic = "basics";
        m1.title = "C++ Basics and Syntax";
        m1.description = "Introduction to C++ programming language, basic syntax, variables, data types, and I/O operations.";
        m1.pdfFilePath = "materials/cpp_basics.pdf";
        m1.difficulty = "beginner";
        m1.relatedProblems = {"1", "2", "3"};
        addStudyMaterial(m1);
        
        StudyMaterial m2;
        m2.id = 2;
        m2.topic = "functions";
        m2.title = "Functions and Recursion";
        m2.description = "Learn about functions, parameters, return types, and recursion with examples.";
        m2.pdfFilePath = "materials/functions_recursion.pdf";
        m2.difficulty = "beginner";
        m2.relatedProblems = {"4", "5"};
        addStudyMaterial(m2);
        
        StudyMaterial m3;
        m3.id = 3;
        m3.topic = "arrays";
        m3.title = "Arrays and Strings";
        m3.description = "Working with arrays, strings, and common algorithms like searching and sorting.";
        m3.pdfFilePath = "materials/arrays_strings.pdf";
        m3.difficulty = "intermediate";
        m3.relatedProblems = {"7", "9", "11"};
        addStudyMaterial(m3);
        
        StudyMaterial m4;
        m4.id = 4;
        m4.topic = "mathematics";
        m4.title = "Mathematics for Programming";
        m4.description = "Prime numbers, factorial, Fibonacci series, and other mathematical concepts.";
        m4.pdfFilePath = "materials/mathematics.pdf";
        m4.difficulty = "intermediate";
        m4.relatedProblems = {"4", "5", "6"};
        addStudyMaterial(m4);
        
        StudyMaterial m5;
        m5.id = 5;
        m5.topic = "algorithms";
        m5.title = "Basic Algorithms";
        m5.description = "Binary search, sorting algorithms, and complexity analysis.";
        m5.pdfFilePath = "materials/algorithms.pdf";
        m5.difficulty = "advanced";
        m5.relatedProblems = {"9", "10", "11"};
        addStudyMaterial(m5);
        
        cout << "Initialized " << studyMaterials.getAllKeys().size() << " study materials" << endl;
    }
    
    void addStudyMaterial(const StudyMaterial& material) {
        studyMaterials.insert(material.id, material);
        studyTopicIndex.insert(material.topic, to_string(material.id));
        studyDifficultyIndex.insert(material.difficulty, to_string(material.id));
        if (material.id >= nextMaterialId) {
            nextMaterialId = material.id + 1;
        }
    }
    
    string getStudyMaterials(const string& topic) {
        stringstream ss;
        
        if (topic == "all") {
            vector<int> materialIds = studyMaterials.getAllKeys();
            
            for (size_t i = 0; i < materialIds.size(); i++) {
                for (size_t j = i + 1; j < materialIds.size(); j++) {
                    if (materialIds[j] < materialIds[i]) {
                        int temp = materialIds[i];
                        materialIds[i] = materialIds[j];
                        materialIds[j] = temp;
                    }
                }
            }
            
            for (size_t i = 0; i < materialIds.size(); i++) {
                if (studyMaterials.contains(materialIds[i])) {
                    StudyMaterial m = studyMaterials.get(materialIds[i]);
                    ss << "ID: " << m.id << " | Topic: " << m.topic 
                       << " | Title: " << m.title 
                       << " | Difficulty: " << m.difficulty 
                       << " | Related Problems: ";
                    
                    for (size_t j = 0; j < m.relatedProblems.size(); j++) {
                        if (j > 0) ss << ", ";
                        ss << m.relatedProblems[j];
                    }
                    ss << "\n";
                }
            }
        } else {
            vector<string> materialIdStrs = studyTopicIndex.search(topic);
            vector<int> materialIds;
            
            for (size_t i = 0; i < materialIdStrs.size(); i++) {
                materialIds.push_back(stoi(materialIdStrs[i]));
            }
            
            for (size_t i = 0; i < materialIds.size(); i++) {
                for (size_t j = i + 1; j < materialIds.size(); j++) {
                    if (materialIds[j] < materialIds[i]) {
                        int temp = materialIds[i];
                        materialIds[i] = materialIds[j];
                        materialIds[j] = temp;
                    }
                }
            }
            
            for (size_t i = 0; i < materialIds.size(); i++) {
                if (studyMaterials.contains(materialIds[i])) {
                    StudyMaterial m = studyMaterials.get(materialIds[i]);
                    ss << "ID: " << m.id << " | Title: " << m.title 
                       << " | Difficulty: " << m.difficulty 
                       << " | Description: " << m.description 
                       << " | Related Problems: ";
                    
                    for (size_t j = 0; j < m.relatedProblems.size(); j++) {
                        if (j > 0) ss << ", ";
                        ss << m.relatedProblems[j];
                    }
                    ss << "\n";
                }
            }
        }
        
        if (ss.str().empty()) {
            ss << "No study materials found for topic: " << topic << "\n";
        }
        
        return ss.str();
    }
    
    string getUserSubmissions(const string& username) {
    stringstream ss;
    
    vector<int> allSubIds = submissions.getAllKeys();
    vector<Submission> userSubmissions;
    
    for (size_t i = 0; i < allSubIds.size(); i++) {
        Submission sub = submissions.get(allSubIds[i]);
        if (sub.username == username) {
            userSubmissions.push_back(sub);
        }
    }
    
    if (userSubmissions.empty()) {
        return "No submissions found for user: " + username;
    }
    
    // Sort by timestamp (newest first)
    for (size_t i = 0; i < userSubmissions.size(); i++) {
        for (size_t j = i + 1; j < userSubmissions.size(); j++) {
            if (userSubmissions[j].timestamp > userSubmissions[i].timestamp) {
                Submission temp = userSubmissions[i];
                userSubmissions[i] = userSubmissions[j];
                userSubmissions[j] = temp;
            }
        }
    }
    
    ss << "========== ALL SUBMISSIONS ==========\n";
    ss << "Total: " << userSubmissions.size() << " submissions\n\n";
    ss << "ID  | Problem ID | Score | Status | Date\n";
    ss << "----------------------------------------\n";
    
    for (size_t i = 0; i < userSubmissions.size(); i++) {
        Submission sub = userSubmissions[i];
        
        // Format date
        char dateStr[100];
        struct tm* timeinfo = localtime(&sub.timestamp);
        strftime(dateStr, sizeof(dateStr), "%Y-%m-%d %H:%M", timeinfo);
        
        ss << setw(4) << sub.id << " | " 
           << setw(10) << sub.problemId << " | "
           << setw(5) << sub.score << " | "
           << setw(8) << sub.status << " | "
           << dateStr << "\n";
    }
    
    ss << "====================================\n";
    
    return ss.str();
    }

    string getMaterialPDF(int materialId) {
        if (!studyMaterials.contains(materialId)) {
            return "ERROR: Material not found";
        }
        
        StudyMaterial material = studyMaterials.get(materialId);
        
        ifstream file(material.pdfFilePath.c_str());
        if (!file.good()) {
            return "ERROR: PDF file not found at path: " + material.pdfFilePath;
        }
        file.close();
        
        return "PDF_PATH|" + material.pdfFilePath;
    }
    

    void loadFromFiles() {
        ifstream userFile("data/users.dat");
        if (userFile.is_open()) {
            string line;
            while (getline(userFile, line)) {
                User user = User::deserialize(line);
                users.insert(user.username, user);
                userIndex.insert(user.username, "user");
            }
            userFile.close();
            cout << "Loaded " << users.getAllKeys().size() << " users" << endl;
        }
        
        ifstream problemFile("data/problems.dat");
        if (problemFile.is_open()) {
            string line;
            while (getline(problemFile, line)) {
                Problem problem = Problem::deserialize(line);
                problems.insert(problem.id, problem);
                problemDifficultyIndex.insert(problem.difficulty, to_string(problem.id));
                problemTopicIndex.insert(problem.topic, to_string(problem.id));  // Add this
                if (problem.id >= nextProblemId) {
                    nextProblemId = problem.id + 1;
                }
            }
            problemFile.close();
            cout << "Loaded " << problems.getAllKeys().size() << " problems from file" << endl;
        }
        
        ifstream materialFile("data/materials.dat");
        if (materialFile.is_open()) {
            string line;
            while (getline(materialFile, line)) {
                StudyMaterial material = StudyMaterial::deserialize(line);
                studyMaterials.insert(material.id, material);
                studyTopicIndex.insert(material.topic, to_string(material.id));
                studyDifficultyIndex.insert(material.difficulty, to_string(material.id));
                if (material.id >= nextMaterialId) {
                    nextMaterialId = material.id + 1;
                }
            }
            materialFile.close();
            cout << "Loaded " << studyMaterials.getAllKeys().size() << " study materials" << endl;
        }
        
        if (problems.getAllKeys().empty()) {
            cout << "No problems found. Initializing sample problems..." << endl;
            initializeSampleProblems();
        }
        
        if (studyMaterials.getAllKeys().empty()) {
            cout << "No study materials found. Initializing sample materials..." << endl;
            initializeSampleMaterials();
        }
        
        ifstream subFile("data/submissions.dat");
        if (subFile.is_open()) {
            string line;
            while (getline(subFile, line)) {
                Submission sub = Submission::deserialize(line);
                submissions.insert(sub.id, sub);
                submissionTimeIndex.insert(to_string(sub.timestamp), to_string(sub.id));
                if (sub.id >= nextSubmissionId) {
                    nextSubmissionId = sub.id + 1;
                }
            }
            subFile.close();
            cout << "Loaded " << submissions.getAllKeys().size() << " submissions" << endl;
        }
    }
    
    
    void saveToFiles() {
        system("mkdir -p data 2>/dev/null");
        system("mkdir -p materials 2>/dev/null");  
        
        ofstream userFile("data/users.dat");
        vector<string> userKeys = users.getAllKeys();
        for (size_t i = 0; i < userKeys.size(); i++) {
            User user = users.get(userKeys[i]);
            userFile << user.serialize() << endl;
        }
        userFile.close();
        
        ofstream problemFile("data/problems.dat");
        vector<int> problemKeys = problems.getAllKeys();
        for (size_t i = 0; i < problemKeys.size(); i++) {
            Problem problem = problems.get(problemKeys[i]);
            problemFile << problem.serialize() << endl;
        }
        problemFile.close();
        
        ofstream materialFile("data/materials.dat");
        vector<int> materialKeys = studyMaterials.getAllKeys();
        for (size_t i = 0; i < materialKeys.size(); i++) {
            StudyMaterial material = studyMaterials.get(materialKeys[i]);
            materialFile << material.serialize() << endl;
        }
        materialFile.close();
        
        ofstream subFile("data/submissions.dat");
        vector<int> subKeys = submissions.getAllKeys();
        for (size_t i = 0; i < subKeys.size(); i++) {
            Submission sub = submissions.get(subKeys[i]);
            subFile << sub.serialize() << endl;
        }
        subFile.close();
    }
    
    void initializeSampleProblems() {
        problems = HashTable<int, Problem>(50);
        problemDifficultyIndex = BTree(3);
        
        Problem p1;
        p1.id = 1;
        p1.title = "Sum of Two Numbers";
        p1.difficulty = "easy";
        p1.topic = "mathematics"; 
        p1.points = 10;
        p1.description = "Write a program that reads two integers and prints their sum.\n\n"
                        "Input Format:\n"
                        "Two integers separated by space\n\n"
                        "Output Format:\n"
                        "A single integer representing the sum\n\n"
                        "Constraints:\n"
                        "-1000 a, b 1000";
        p1.testCases.push_back(make_pair("2 3", "5"));
        p1.testCases.push_back(make_pair("10 20", "30"));
        p1.testCases.push_back(make_pair("-5 8", "3"));
        p1.testCases.push_back(make_pair("0 0", "0"));
        p1.testCases.push_back(make_pair("100 -100", "0"));
        p1.testCases.push_back(make_pair("-10 -20", "-30"));
        p1.testCases.push_back(make_pair("999 -999", "0"));
        p1.testCases.push_back(make_pair("500 600", "1100"));
        addProblem(p1);
        
        Problem p2;
        p2.id = 2;
        p2.title = "Maximum of Three Numbers";
        p2.difficulty = "easy";
        p2.topic = "mathematics"; 
        p2.points = 15;
        p2.description = "Write a program to find the maximum of three integers.\n\n"
                        "Input Format:\n"
                        "Three integers separated by spaces\n\n"
                        "Output Format:\n"
                        "The maximum of the three numbers\n\n"
                        "Constraints:\n"
                        "-1000 a, b, c 1000";
        p2.testCases.push_back(make_pair("1 2 3", "3"));
        p2.testCases.push_back(make_pair("10 5 8", "10"));
        p2.testCases.push_back(make_pair("-1 -2 -3", "-1"));
        p2.testCases.push_back(make_pair("0 0 0", "0"));
        p2.testCases.push_back(make_pair("100 200 150", "200"));
        p2.testCases.push_back(make_pair("-5 0 5", "5"));
        p2.testCases.push_back(make_pair("7 7 7", "7"));
        p2.testCases.push_back(make_pair("-10 -5 -20", "-5"));
        addProblem(p2);
        
        Problem p3;
        p3.id = 3;
        p3.title = "Even or Odd";
        p3.difficulty = "easy";
        p3.topic = "mathematics"; 
        p3.points = 5;
        p3.description = "Write a program to check if a number is even or odd.\n\n"
                        "Input Format:\n"
                        "A single integer n\n\n"
                        "Output Format:\n"
                        "Print 'Even' if the number is even, 'Odd' if it's odd\n\n"
                        "Constraints:\n"
                        "-1000 n 1000";
        p3.testCases.push_back(make_pair("4", "Even"));
        p3.testCases.push_back(make_pair("7", "Odd"));
        p3.testCases.push_back(make_pair("0", "Even"));
        p3.testCases.push_back(make_pair("-2", "Even"));
        p3.testCases.push_back(make_pair("-3", "Odd"));
        p3.testCases.push_back(make_pair("100", "Even"));
        p3.testCases.push_back(make_pair("101", "Odd"));
        p3.testCases.push_back(make_pair("-100", "Even"));
        addProblem(p3);
        
        Problem p4;
        p4.id = 4;
        p4.title = "Factorial Calculation";
        p4.difficulty = "medium";
        p4.topic = "mathematics"; 
        p4.points = 20;
        p4.description = "Calculate factorial of a non-negative integer.\n\n"
                        "Input Format:\n"
                        "A single integer n (0 n 10)\n\n"
                        "Output Format:\n"
                        "Factorial of n\n\n"
                        "Note: 0! = 1";
        p4.testCases.push_back(make_pair("0", "1"));
        p4.testCases.push_back(make_pair("1", "1"));
        p4.testCases.push_back(make_pair("5", "120"));
        p4.testCases.push_back(make_pair("7", "5040"));
        p4.testCases.push_back(make_pair("10", "3628800"));
        p4.testCases.push_back(make_pair("3", "6"));
        p4.testCases.push_back(make_pair("8", "40320"));
        p4.testCases.push_back(make_pair("6", "720"));
        addProblem(p4);
        
        Problem p5;
        p5.id = 5;
        p5.title = "Nth Fibonacci Number";
        p5.difficulty = "medium";
        p5.topic = "mathematics"; 
        p5.points = 25;
        p5.description = "Find the nth Fibonacci number.\n"
                        "Fibonacci sequence: 0, 1, 1, 2, 3, 5, 8, 13, ...\n"
                        "where F(0) = 0, F(1) = 1, F(n) = F(n-1) + F(n-2)\n\n"
                        "Input Format:\n"
                        "A single integer n (0 n 20)\n\n"
                        "Output Format:\n"
                        "The nth Fibonacci number\n\n"
                        "Example:\n"
                        "Input: 6\n"
                        "Output: 8";
        p5.testCases.push_back(make_pair("0", "0"));
        p5.testCases.push_back(make_pair("1", "1"));
        p5.testCases.push_back(make_pair("2", "1"));
        p5.testCases.push_back(make_pair("6", "8"));
        p5.testCases.push_back(make_pair("10", "55"));
        p5.testCases.push_back(make_pair("15", "610"));
        p5.testCases.push_back(make_pair("20", "6765"));
        p5.testCases.push_back(make_pair("7", "13"));
        p5.testCases.push_back(make_pair("12", "144"));
        addProblem(p5);
        
        Problem p6;
        p6.id = 6;
        p6.title = "Prime Number Check";
        p6.difficulty = "medium";
        p6.topic = "mathematics"; 
        p6.points = 30;
        p6.description = "Check if a given number is prime.\n\n"
                        "Input Format:\n"
                        "A single integer n (1 n 1000)\n\n"
                        "Output Format:\n"
                        "Print 'Prime' if the number is prime, 'Not Prime' otherwise\n\n"
                        "Note: 1 is not a prime number";
        p6.testCases.push_back(make_pair("2", "Prime"));
        p6.testCases.push_back(make_pair("3", "Prime"));
        p6.testCases.push_back(make_pair("4", "Not Prime"));
        p6.testCases.push_back(make_pair("17", "Prime"));
        p6.testCases.push_back(make_pair("20", "Not Prime"));
        p6.testCases.push_back(make_pair("97", "Prime"));
        p6.testCases.push_back(make_pair("100", "Not Prime"));
        p6.testCases.push_back(make_pair("1", "Not Prime"));
        p6.testCases.push_back(make_pair("29", "Prime"));
        p6.testCases.push_back(make_pair("1000", "Not Prime"));
        addProblem(p6);
        
        Problem p7;
        p7.id = 7;
        p7.title = "Reverse a String";
        p7.difficulty = "medium";
        p7.topic = "strings";
        p7.points = 20;
        p7.description = "Write a program to reverse a given string.\n\n"
                        "Input Format:\n"
                        "A string S (1 length(S) 1000)\n\n"
                        "Output Format:\n"
                        "The reversed string\n\n"
                        "Note: The string may contain spaces";
        p7.testCases.push_back(make_pair("hello", "olleh"));
        p7.testCases.push_back(make_pair("world", "dlrow"));
        p7.testCases.push_back(make_pair("a", "a"));
        p7.testCases.push_back(make_pair("abcd", "dcba"));
        p7.testCases.push_back(make_pair("hello world", "dlrow olleh"));
        p7.testCases.push_back(make_pair("12345", "54321"));
        p7.testCases.push_back(make_pair("A B C", "C B A"));
        p7.testCases.push_back(make_pair("racecar", "racecar"));
        addProblem(p7);
        
        Problem p8;
        p8.id = 8;
        p8.title = "Palindrome Check";
        p8.difficulty = "hard";
        p8.topic = "strings";
        p8.points = 40;
        p8.description = "Check if a given string is a palindrome.\n"
                        "A palindrome reads the same forwards and backwards.\n"
                        "Ignore case and non-alphanumeric characters.\n\n"
                        "Input Format:\n"
                        "A string S (1 length(S) 1000)\n\n"
                        "Output Format:\n"
                        "Print 'Palindrome' if the string is a palindrome,\n"
                        "'Not Palindrome' otherwise";
        p8.testCases.push_back(make_pair("racecar", "Palindrome"));
        p8.testCases.push_back(make_pair("hello", "Not Palindrome"));
        p8.testCases.push_back(make_pair("A man a plan a canal Panama", "Palindrome"));
        p8.testCases.push_back(make_pair("12321", "Palindrome"));
        p8.testCases.push_back(make_pair("No 'x' in Nixon", "Palindrome"));
        p8.testCases.push_back(make_pair("test", "Not Palindrome"));
        p8.testCases.push_back(make_pair("Madam", "Palindrome"));
        p8.testCases.push_back(make_pair("Was it a car or a cat I saw?", "Palindrome"));
        p8.testCases.push_back(make_pair("abcdef", "Not Palindrome"));
        addProblem(p8);
        
        Problem p9;
        p9.id = 9;
        p9.title = "Binary Search";
        p9.difficulty = "hard";
        p9.topic = "algorithms";
        p9.points = 50;
        p9.description = "Implement binary search to find a target in a sorted array.\n\n"
                        "Input Format:\n"
                        "First line: n (size of array) and target separated by space\n"
                        "Second line: n sorted integers separated by spaces\n\n"
                        "Output Format:\n"
                        "Index of target if found, -1 otherwise\n\n"
                        "Constraints:\n"
                        "1 n 1000\n"
                        "Array is sorted in ascending order";
        p9.testCases.push_back(make_pair("5 3\n1 2 3 4 5", "2"));
        p9.testCases.push_back(make_pair("7 10\n2 4 6 8 10 12 14", "4"));
        p9.testCases.push_back(make_pair("4 5\n1 2 3 4", "-1"));
        p9.testCases.push_back(make_pair("1 1\n1", "0"));
        p9.testCases.push_back(make_pair("6 100\n10 20 30 40 50 60", "-1"));
        p9.testCases.push_back(make_pair("8 15\n1 3 5 7 9 11 13 15", "7"));
        p9.testCases.push_back(make_pair("3 2\n1 2 3", "1"));
        p9.testCases.push_back(make_pair("10 45\n10 20 30 40 50 60 70 80 90 100", "3"));
        addProblem(p9);
        
        Problem p10;
        p10.id = 10;
        p10.title = "Matrix Multiplication";
        p10.difficulty = "hard";
        p10.topic = "matrices";
        p10.points = 60;
        p10.description = "Multiply two matrices.\n\n"
                        "Input Format:\n"
                        "First line: r1 c1 (rows and columns of first matrix)\n"
                        "Next r1 lines: c1 integers each (first matrix)\n"
                        "Next line: r2 c2 (rows and columns of second matrix)\n"
                        "Next r2 lines: c2 integers each (second matrix)\n\n"
                        "Output Format:\n"
                        "Result matrix with each row on a new line,\n"
                        "values separated by space\n\n"
                        "Constraints:\n"
                        "1 r1, c1, r2, c2 10\n"
                        "c1 must equal r2 for valid multiplication";
        p10.testCases.push_back(make_pair("2 3\n1 2 3\n4 5 6\n3 2\n7 8\n9 10\n11 12", "58 64\n139 154"));
        p10.testCases.push_back(make_pair("1 3\n1 2 3\n3 1\n4\n5\n6", "32"));
        p10.testCases.push_back(make_pair("2 2\n1 0\n0 1\n2 2\n5 6\n7 8", "5 6\n7 8"));
        p10.testCases.push_back(make_pair("3 3\n1 2 3\n4 5 6\n7 8 9\n3 3\n9 8 7\n6 5 4\n3 2 1", "30 24 18\n84 69 54\n138 114 90"));
        addProblem(p10);
        
        Problem p11;
        p11.id = 11;
        p11.title = "Merge Sorted Arrays";
        p11.difficulty = "medium";
        p11.topic = "arrays";  
        p11.points = 35;
        p11.description = "Merge two sorted arrays into one sorted array.\n\n"
                        "Input Format:\n"
                        "First line: n m (sizes of two arrays)\n"
                        "Second line: n sorted integers\n"
                        "Third line: m sorted integers\n\n"
                        "Output Format:\n"
                        "Merged sorted array with values separated by space\n\n"
                        "Constraints:\n"
                        "1 n, m 100";
        p11.testCases.push_back(make_pair("3 3\n1 3 5\n2 4 6", "1 2 3 4 5 6"));
        p11.testCases.push_back(make_pair("2 1\n1 2\n3", "1 2 3"));
        p11.testCases.push_back(make_pair("4 2\n1 5 8 10\n2 6", "1 2 5 6 8 10"));
        p11.testCases.push_back(make_pair("0 3\n\n1 2 3", "1 2 3"));
        p11.testCases.push_back(make_pair("3 0\n1 2 3\n\n", "1 2 3"));
        p11.testCases.push_back(make_pair("2 2\n10 20\n15 25", "10 15 20 25"));
        addProblem(p11);
        
        Problem p12;
        p12.id = 12;
        p12.title = "Second Largest Element";
        p12.difficulty = "easy";
        p12.topic = "arrays"; 
        p12.points = 15;
        p12.description = "Find the second largest element in an array.\n\n"
                        "Input Format:\n"
                        "First line: n (size of array)\n"
                        "Second line: n integers separated by spaces\n\n"
                        "Output Format:\n"
                        "The second largest element\n\n"
                        "Constraints:\n"
                        "2 n 1000\n"
                        "All elements are distinct";
        p12.testCases.push_back(make_pair("5\n1 2 3 4 5", "4"));
        p12.testCases.push_back(make_pair("3\n10 5 8", "8"));
        p12.testCases.push_back(make_pair("4\n100 200 150 300", "200"));
        p12.testCases.push_back(make_pair("2\n1 2", "1"));
        p12.testCases.push_back(make_pair("6\n6 5 4 3 2 1", "5"));
        p12.testCases.push_back(make_pair("7\n-10 -5 -15 -20 -25 -30 -35", "-15"));
        addProblem(p12);

        Problem p13;
        p13.id = 13;
        p13.title = "Sort Array";
        p13.difficulty = "medium";
        p13.topic = "sorting";
        p13.points = 25;
        p13.description = "Sort an array in ascending order.";
        p13.testCases.push_back(make_pair("5\n5 2 8 1 9", "1 2 5 8 9"));
        p13.testCases.push_back(make_pair("3\n3 2 1", "1 2 3"));
        addProblem(p13);

        Problem p14;
        p14.id = 14;
        p14.title = "Linear Search";
        p14.difficulty = "easy";
        p14.topic = "searching";
        p14.points = 10;
        p14.description = "Find the index of an element in an array.";
        p14.testCases.push_back(make_pair("5 3\n1 2 3 4 5", "2"));
        p14.testCases.push_back(make_pair("4 10\n1 2 3 4", "-1"));
        addProblem(p14);
        
        cout << "Initialized " << problems.getAllKeys().size() << " problems" << endl;
    }
    
    string registerUser(const string& username, const string& password, const string& email) {
        if (users.contains(username)) {
            return "ERROR: Username already exists";
        }
        
        User user;
        user.username = username;
        user.passwordHash = hashPassword(password);
        user.email = email;
        user.points = 0;
        user.lastLogin = time(0);
        
        user.badges.push_back("New Coder");
        
        users.insert(username, user);
        userIndex.insert(username, "user");
        
        saveToFiles();
        return "SUCCESS: Registration successful";
    }
    
    string loginUser(const string& username, const string& password) {
        if (!users.contains(username)) {
            return "ERROR: User not found";
        }
        
        User user = users.get(username);
        string inputHash = hashPassword(password);
        
        if (user.passwordHash != inputHash) {
            return "ERROR: Invalid password";
        }
        
        user.lastLogin = time(0);
        users.insert(username, user);
        
        saveToFiles();
        return "SUCCESS: Login successful";
    }
    
    string getProblemsByTopic(const string& topic) {
        stringstream ss;
        
        if (topic == "all") {
            return getProblems("all");  // Reuse existing method
        }
        
        vector<string> problemIdStrs = problemTopicIndex.search(topic);
        vector<int> problemIds;
        
        for (size_t i = 0; i < problemIdStrs.size(); i++) {
            problemIds.push_back(stoi(problemIdStrs[i]));
        }
        
        // Sort problem IDs
        for (size_t i = 0; i < problemIds.size(); i++) {
            for (size_t j = i + 1; j < problemIds.size(); j++) {
                if (problemIds[j] < problemIds[i]) {
                    int temp = problemIds[i];
                    problemIds[i] = problemIds[j];
                    problemIds[j] = temp;
                }
            }
        }
        
        for (size_t i = 0; i < problemIds.size(); i++) {
            if (problems.contains(problemIds[i])) {
                Problem p = problems.get(problemIds[i]);
                ss << "ID: " << p.id << " | " << p.title 
                   << " | Difficulty: " << p.difficulty 
                   << " | Topic: " << p.topic
                   << " | Points: " << p.points << "\n";
            }
        }
        
        if (problemIds.empty()) {
            ss << "No problems found for topic: " << topic << "\n";
        }
        
        return ss.str();
    }

    string getProblemTopics() {
        vector<int> problemIds = problems.getAllKeys();
        vector<string> topics;
        
        // Collect unique topics
        for (size_t i = 0; i < problemIds.size(); i++) {
            Problem p = problems.get(problemIds[i]);
            bool found = false;
            for (size_t j = 0; j < topics.size(); j++) {
                if (topics[j] == p.topic) {
                    found = true;
                    break;
                }
            }
            if (!found) {
                topics.push_back(p.topic);
            }
        }
        
        stringstream ss;
        ss << "Available problem topics: ";
        for (size_t i = 0; i < topics.size(); i++) {
            if (i > 0) ss << ", ";
            ss << topics[i];
        }
        return ss.str();
    }
    

    string getProblems(const string& difficulty) {
    stringstream ss;
    
    if (difficulty == "all") {
        vector<int> problemIds = problems.getAllKeys();
        
        for (size_t i = 0; i < problemIds.size(); i++) {
            for (size_t j = i + 1; j < problemIds.size(); j++) {
                if (problemIds[j] < problemIds[i]) {
                    int temp = problemIds[i];
                    problemIds[i] = problemIds[j];
                    problemIds[j] = temp;
                }
            }
        }
        
        for (size_t i = 0; i < problemIds.size(); i++) {
            if (problems.contains(problemIds[i])) {
                Problem p = problems.get(problemIds[i]);
                ss << "ID: " << p.id << " | " << p.title 
                   << " | Difficulty: " << p.difficulty 
                   << " | Points: " << p.points << "\n";
            }
        }
        
        if (problemIds.empty()) {
            ss << "No problems found. Initializing sample problems...\n";
            initializeSampleProblems();
            return getProblems(difficulty);
        }
    } else {
        cout << "DEBUG: Searching for difficulty: " << difficulty << endl;
        vector<string> problemIdStrs = problemDifficultyIndex.search(difficulty);
        cout << "DEBUG: Found " << problemIdStrs.size() << " problems" << endl;
        
        vector<int> problemIds;
        
        for (size_t i = 0; i < problemIdStrs.size(); i++) {
            problemIds.push_back(stoi(problemIdStrs[i]));
            cout << "DEBUG: Problem ID: " << problemIdStrs[i] << endl;
        }
        
        for (size_t i = 0; i < problemIds.size(); i++) {
            for (size_t j = i + 1; j < problemIds.size(); j++) {
                if (problemIds[j] < problemIds[i]) {
                    int temp = problemIds[i];
                    problemIds[i] = problemIds[j];
                    problemIds[j] = temp;
                }
            }
        }
        
        for (size_t i = 0; i < problemIds.size(); i++) {
            if (problems.contains(problemIds[i])) {
                Problem p = problems.get(problemIds[i]);
                ss << "ID: " << p.id << " | " << p.title 
                   << " | Points: " << p.points << "\n";
            }
        }
        
        if (problemIds.empty()) {
            ss << "No " << difficulty << " problems found.\n";
        }
    }
    
    return ss.str();
    }


    string getUserProfileDetailed(const string& username) {
    if (!users.contains(username)) {
        return "ERROR: User not found";
    }
    
    User user = users.get(username);
    stringstream ss;
    
    // Basic user info
    ss << "=========== USER PROFILE ===========\n";
    ss << "Username: " << user.username << "\n";
    ss << "Email: " << user.email << "\n";
    ss << "Total Points: " << user.points << "\n";
    
    // Format last login time
    char timeBuffer[100];
    struct tm* timeinfo = localtime(&user.lastLogin);
    strftime(timeBuffer, sizeof(timeBuffer), "%Y-%m-%d %H:%M:%S", timeinfo);
    ss << "Last Login: " << timeBuffer << "\n";
    
    // Solved problems count and list
    ss << "\n--- Solved Problems ---\n";
    ss << "Total Solved: " << user.solvedProblems.size() << "\n";
    
    if (!user.solvedProblems.empty()) {
        ss << "Solved Problem IDs: ";
        for (size_t i = 0; i < user.solvedProblems.size(); i++) {
            if (i > 0) ss << ", ";
            ss << user.solvedProblems[i];
        }
        ss << "\n";
        
        // Show solved problems with details
        ss << "\nDetailed Solved Problems:\n";
        for (size_t i = 0; i < user.solvedProblems.size(); i++) {
            int problemId = user.solvedProblems[i];
            if (problems.contains(problemId)) {
                Problem p = problems.get(problemId);
                ss << "  " << problemId << ". " << p.title 
                   << " (" << p.difficulty << ", " << p.points << " points)\n";
            }
        }
    } else {
        ss << "No problems solved yet.\n";
    }
    
    // Badges
    ss << "\n--- Badges ---\n";
    if (!user.badges.empty()) {
        for (size_t i = 0; i < user.badges.size(); i++) {
            ss << "  • " << user.badges[i] << "\n";
        }
    } else {
        ss << "No badges earned yet.\n";
    }
    
    // Submission statistics
    ss << "\n--- Submission Statistics ---\n";
    
    // Get all submissions for this user
    vector<int> allSubIds = submissions.getAllKeys();
    vector<Submission> userSubmissions;
    int totalSubmissions = 0;
    int acceptedSubmissions = 0;
    
    for (size_t i = 0; i < allSubIds.size(); i++) {
        Submission sub = submissions.get(allSubIds[i]);
        if (sub.username == username) {
            userSubmissions.push_back(sub);
            totalSubmissions++;
            if (sub.status == "accepted") {
                acceptedSubmissions++;
            }
        }
    }
    
    ss << "Total Submissions: " << totalSubmissions << "\n";
    ss << "Accepted Submissions: " << acceptedSubmissions << "\n";
    
    if (totalSubmissions > 0) {
        double acceptanceRate = (acceptedSubmissions * 100.0) / totalSubmissions;
        ss << "Acceptance Rate: " << fixed << setprecision(2) << acceptanceRate << "%\n";
        
        // Show recent submissions
        ss << "\nRecent Submissions (last 5):\n";
        int count = 0;
        
        // Sort submissions by timestamp (newest first)
        for (size_t i = 0; i < userSubmissions.size(); i++) {
            for (size_t j = i + 1; j < userSubmissions.size(); j++) {
                if (userSubmissions[j].timestamp > userSubmissions[i].timestamp) {
                    Submission temp = userSubmissions[i];
                    userSubmissions[i] = userSubmissions[j];
                    userSubmissions[j] = temp;
                }
            }
        }
        
        for (size_t i = 0; i < userSubmissions.size() && count < 5; i++) {
            Submission sub = userSubmissions[i];
            string problemTitle = "Problem " + to_string(sub.problemId);
            if (problems.contains(sub.problemId)) {
                Problem p = problems.get(sub.problemId);
                problemTitle = p.title;
            }
            
            // Format date
            char dateStr[100];
            struct tm* timeinfo = localtime(&sub.timestamp);
            strftime(dateStr, sizeof(dateStr), "%Y-%m-%d %H:%M", timeinfo);
            
            ss << "  " << sub.id << ". " << problemTitle 
               << " - Score: " << sub.score << "/100"
               << " - Status: " << sub.status
               << " - " << dateStr << "\n";
            count++;
        }
    }
    
    // Difficulty breakdown
    ss << "\n--- Difficulty Breakdown ---\n";
    int easySolved = 0, mediumSolved = 0, hardSolved = 0;
    
    for (size_t i = 0; i < user.solvedProblems.size(); i++) {
        int problemId = user.solvedProblems[i];
        if (problems.contains(problemId)) {
            Problem p = problems.get(problemId);
            if (p.difficulty == "easy") easySolved++;
            else if (p.difficulty == "medium") mediumSolved++;
            else if (p.difficulty == "hard") hardSolved++;
        }
    }
    
    ss << "Easy Problems: " << easySolved << "\n";
    ss << "Medium Problems: " << mediumSolved << "\n";
    ss << "Hard Problems: " << hardSolved << "\n";
    
    // Add topic breakdown
    ss << "\n--- Topic Breakdown ---\n";
    map<string, int> topicCount;
    for (size_t i = 0; i < user.solvedProblems.size(); i++) {
        int problemId = user.solvedProblems[i];
        if (problems.contains(problemId)) {
            Problem p = problems.get(problemId);
            topicCount[p.topic]++;
        }
    }
    
    if (!topicCount.empty()) {
        for (auto& entry : topicCount) {
            ss << "  " << entry.first << ": " << entry.second << " problems\n";
        }
    } else {
        ss << "No problems solved by topic.\n";
    }
    
    ss << "\n===============================\n";
    
    return ss.str();
    }

    
    string getProblem(int problemId) {
        if (!problems.contains(problemId)) {
            return "ERROR: Problem not found. Available IDs: " + 
                   getProblemIdList();
        }
        
        Problem p = problems.get(problemId);
        stringstream ss;
        ss << "ID: " << p.id << "\n";
        ss << "Title: " << p.title << "\n";
        ss << "Difficulty: " << p.difficulty << "\n";
        ss << "Points: " << p.points << "\n";
        ss << "Description:\n" << p.description << "\n";
        ss << "Sample Test Cases:\n";
        
        int count = 0;
        for (size_t i = 0; i < p.testCases.size() && count < 2; i++) {
            ss << "  Input: " << p.testCases[i].first << "\n";
            ss << "  Output: " << p.testCases[i].second << "\n";
            count++;
        }
        
        ss << "\nTotal Test Cases: " << p.testCases.size();
        
        return ss.str();
    }
    
    string getProblemIdList() {
        vector<int> ids = problems.getAllKeys();
        
        for (size_t i = 0; i < ids.size(); i++) {
            for (size_t j = i + 1; j < ids.size(); j++) {
                if (ids[j] < ids[i]) {
                    int temp = ids[i];
                    ids[i] = ids[j];
                    ids[j] = temp;
                }
            }
        }
        
        stringstream ss;
        for (size_t i = 0; i < ids.size(); i++) {
            if (i > 0) ss << ", ";
            ss << ids[i];
        }
        return ss.str();
    }

    string compileCode(const string& filename, const string& exename) {
    string compile_cmd = "g++ " + filename + " -o " + exename + " -std=c++11 2>&1";
    string result = SimpleSandbox::runWithTimeout(compile_cmd, "", 10, 512);
    
    if (result.find("ERROR") == 0 || result.find("TIMEOUT") == 0) {
        return "COMPILE_ERROR|" + result;
    }
    
    return result;
    }
    
    string submitSolution(const string& username, int problemId, const string& code) {
        if (!users.contains(username)) {
            return "ERROR: User not found";
        }
        
        if (!problems.contains(problemId)) {
            return "ERROR: Problem not found. Available IDs: " + 
                   getProblemIdList();
        }
        
        Problem problem = problems.get(problemId);
        string result = compileAndTest(code, problem);
        
        stringstream ss(result);
        string token;
        vector<string> tokens;
        
        while (getline(ss, token, '|')) {
            tokens.push_back(token);
        }
        
        if (tokens[0] == "COMPILE_ERROR") {
            return "COMPILE ERROR:\n" + tokens[1];
        }
        
        string status = tokens[0];
        int score = stoi(tokens[1]);
        string testResult = tokens[2];
        
        Submission sub;
        sub.id = nextSubmissionId++;
        sub.username = username;
        sub.problemId = problemId;
        sub.code = code;
        sub.score = score;
        sub.timestamp = time(0);
        sub.status = status;
        
        submissions.insert(sub.id, sub);
        submissionTimeIndex.insert(to_string(sub.timestamp), to_string(sub.id));
        
        if (status == "accepted") {
            User user = users.get(username);
            user.points += problem.points;
            user.solvedProblems.push_back(problemId);
            
            if (user.solvedProblems.size() == 1) {
                user.badges.push_back("First Problem Solved");
            }
            if (user.solvedProblems.size() >= 5) {
                user.badges.push_back("Problem Solver");
            }
            
            users.insert(username, user);
        }
        
        saveToFiles();
        
        stringstream response;
        response << "Status: " << status << "\n";
        response << "Score: " << score << "/100\n";
        response << "Test Results: " << testResult << "\n";
        response << "Submission ID: " << sub.id << "\n";
        response << "Points earned: " << (status == "accepted" ? problem.points : 0) << "\n";
        
        return response.str();
    }
    
    string getUserProfile(const string& username) {
        if (!users.contains(username)) {
            return "ERROR: User not found";
        }
        
        User user = users.get(username);
        stringstream ss;
        
        ss << "Username: " << user.username << "\n";
        ss << "Email: " << user.email << "\n";
        ss << "Points: " << user.points << "\n";
        ss << "Problems Solved: " << user.solvedProblems.size() << "\n";
        ss << "Badges: ";
        
        for (size_t i = 0; i < user.badges.size(); i++) {
            if (i > 0) ss << " ";
            ss << user.badges[i];
        }
        ss << "\n";
        
        if (!user.solvedProblems.empty()) {
            ss << "Solved Problems: ";
            for (size_t i = 0; i < user.solvedProblems.size(); i++) {
                if (i > 0) ss << ", ";
                ss << user.solvedProblems[i];
            }
            ss << "\n";
        }
        
        return ss.str();
    }
    
    string getLeaderboard() {
    vector<string> userKeys = users.getAllKeys();
    vector<pair<string, int>> userPoints;
    
    // Just for debugging
    cout << "DEBUG: Processing " << userKeys.size() << " unique users for leaderboard" << endl;
    
    for (size_t i = 0; i < userKeys.size(); i++) {
        User user = users.get(userKeys[i]);
        userPoints.push_back(make_pair(user.username, user.points));
    }
    
    // Sort by points (descending)
    for (size_t i = 0; i < userPoints.size(); i++) {
        for (size_t j = i + 1; j < userPoints.size(); j++) {
            if (userPoints[j].second > userPoints[i].second) {
                pair<string, int> temp = userPoints[i];
                userPoints[i] = userPoints[j];
                userPoints[j] = temp;
            }
        }
    }
    
    stringstream ss;
    ss << "========== LEADERBOARD ==========\n";
    ss << "Rank | Username | Points | Solved\n";
    ss << "---------------------------------\n";
    
    for (size_t i = 0; i < userPoints.size() && i < 10; i++) {
        User user = users.get(userPoints[i].first);
        ss << i+1 << ".   " << userPoints[i].first << "     " 
           << userPoints[i].second << "       " 
           << user.solvedProblems.size() << "\n";
    }
    
    if (userPoints.empty()) {
        ss << "No users yet. Be the first to register!\n";
    }
    
    ss << "=================================\n";
    
    return ss.str();
    }


    string getAvailableTopics() {
        vector<int> materials = studyMaterials.getAllKeys();
        vector<string> topics;
        
        for (size_t i = 0; i < materials.size(); i++) {
            StudyMaterial m = studyMaterials.get(materials[i]);
            bool found = false;
            for (size_t j = 0; j < topics.size(); j++) {
                if (topics[j] == m.topic) {
                    found = true;
                    break;
                }
            }
            if (!found) {
                topics.push_back(m.topic);
            }
        }
        
        stringstream ss;
        ss << "Available topics: ";
        for (size_t i = 0; i < topics.size(); i++) {
            if (i > 0) ss << ", ";
            ss << topics[i];
        }
        return ss.str();
    }
    
    void cleanupTempFiles() {
    // Clean up temp files older than 1 hour
    string cmd = "find /tmp -name 'code_*.cpp' -mmin +60 -delete 2>/dev/null";
    system(cmd.c_str());
    cmd = "find /tmp -name 'exec_*' -delete 2>/dev/null";
    system(cmd.c_str());
    cmd = "find /tmp -name 'temp_*.cpp' -mmin +60 -delete 2>/dev/null";
    system(cmd.c_str());
    cmd = "find /tmp -name 'temp_prog' -delete 2>/dev/null";
    system(cmd.c_str());
    }

// Call this in constructor
    
};

#endif