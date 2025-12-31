#include <iostream>
#include <string>
#include <map>
#include <vector>
#include <fstream>  
#include <sstream>
#include <ctime>
#include <cstring>
#include <cstdlib>
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <thread>
#include <mutex>
#include <functional>
#include <algorithm>
#include "database.h"

using namespace std;

class Server {
private:
    int server_fd;
    struct sockaddr_in address;
    int addrlen = sizeof(address);
    Database db;
    mutex db_mutex;
    bool running;
    
public:
    Server(int port = 5000) : running(true) {
        db.loadFromFiles();
        
        server_fd = socket(AF_INET, SOCK_STREAM, 0);
        if (server_fd == 0) {
            cerr << "Socket creation failed" << endl;
            exit(EXIT_FAILURE);
        }
        
        int opt = 1;
        if (setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt))) {
            cerr << "setsockopt failed" << endl;
            exit(EXIT_FAILURE);
        }
        
        address.sin_family = AF_INET;
        address.sin_addr.s_addr = INADDR_ANY;
        address.sin_port = htons(port);
        
        if (bind(server_fd, (struct sockaddr *)&address, sizeof(address)) < 0) {
            cerr << "Bind failed" << endl;
            exit(EXIT_FAILURE);
        }
        
        cout << "Server started on port " << port << endl;
    }
    
    string processRequest(const string& request) {
        stringstream ss(request);
        string command;
        ss >> command;    
        if (command == "REGISTER") {
            string username, password, email;
            ss >> username >> password >> email;
            lock_guard<mutex> lock(db_mutex);
            return db.registerUser(username, password, email);
        }
        else if (command == "LOGIN") {
            string username, password;
            ss >> username >> password;
            lock_guard<mutex> lock(db_mutex);
            return db.loginUser(username, password);
        }
        else if (command == "GET_PROBLEMS") {
            string difficulty;
            ss >> difficulty;
            lock_guard<mutex> lock(db_mutex);
            return db.getProblems(difficulty);
        }
        else if (command == "GET_PROBLEM") {
            int problemId;
            ss >> problemId;
            lock_guard<mutex> lock(db_mutex);
           return db.getProblem(problemId);
    }
        else if (command == "SUBMIT") {
            string username;
            int problemId;
            ss >> username >> problemId;
            
            string line;
            string code;
            while (getline(ss, line)) {
                code += line + "\n";
            }
            
            lock_guard<mutex> lock(db_mutex);
            return db.submitSolution(username, problemId, code);
        }
        else if (command == "GET_PROFILE") {
            string username;
            ss >> username;
            lock_guard<mutex> lock(db_mutex);
            return db.getUserProfile(username);
        }
        else if (command == "GET_USER_SUBMISSIONS") {
            string username;
            ss >> username;
            lock_guard<mutex> lock(db_mutex);
            return db.getUserSubmissions(username);
        }
   
        else if (command == "GET_LEADERBOARD") {
            lock_guard<mutex> lock(db_mutex);
            return db.getLeaderboard();
        }

        else if (command == "GET_STUDY_MATERIALS") {
        string topic;
        ss >> topic;
        lock_guard<mutex> lock(db_mutex);
        return db.getStudyMaterials(topic);
    }
    else if (command == "GET_MATERIAL_PDF") {
        int materialId;
        ss >> materialId;
        lock_guard<mutex> lock(db_mutex);
        return db.getMaterialPDF(materialId);
    }
    else if (command == "GET_TOPICS") {
        lock_guard<mutex> lock(db_mutex);
        return db.getAvailableTopics();
    }
    else if (command == "GET_PROBLEMS_BY_TOPIC") {
        string topic;
        ss >> topic;
        lock_guard<mutex> lock(db_mutex);
        return db.getProblemsByTopic(topic);
    }
    else if (command == "GET_PROBLEM_TOPICS") {
        lock_guard<mutex> lock(db_mutex);
        return db.getProblemTopics();
    }

    
    else if (command == "EXIT") {
        lock_guard<mutex> lock(db_mutex);
        db.saveToFiles();
        running = false;
        return "Server shutting down...";
    }
        return "ERROR: Unknown command";
    }
    
    void handleClient(int client_socket) {
    char buffer[4096] = {0};
    memset(buffer, 0, sizeof(buffer));
    
    // Read the request with timeout
    fd_set readfds;
    struct timeval timeout;
    timeout.tv_sec = 5;  // 5 second timeout
    timeout.tv_usec = 0;
    
    FD_ZERO(&readfds);
    FD_SET(client_socket, &readfds);
    
    int select_result = select(client_socket + 1, &readfds, NULL, NULL, &timeout);
    
    if (select_result > 0) {
        int bytes_read = read(client_socket, buffer, sizeof(buffer) - 1);
        
        if (bytes_read > 0) {
            string request(buffer);
            cout << "Processing request: " << request.substr(0, min(100, (int)request.length())) << "..." << endl;
            
            // Process the request
            string response = processRequest(request);
            
            // Send response
            send(client_socket, response.c_str(), response.length(), 0);
            
            // Small delay to ensure data is sent
            usleep(10000); // 10ms delay
        }
    }
    
    // Close the connection
    close(client_socket);
    cout << "Client connection closed" << endl;
}
    
    void run() {
        if (listen(server_fd, 3) < 0) {
            cerr << "Listen failed" << endl;
            exit(EXIT_FAILURE);
        }
        
        cout << "Waiting for connections..." << endl;
        
        while (running) {
            int client_socket = accept(server_fd, (struct sockaddr *)&address, 
                                     (socklen_t*)&addrlen);
            
            if (client_socket < 0) {
                cerr << "Accept failed" << endl;
                continue;
            }
            
            cout << "New client connected" << endl;
            
            thread client_thread(&Server::handleClient, this, client_socket);
            client_thread.detach();
        }
        
        close(server_fd);
        cout << "Server stopped" << endl;
    }
    
    ~Server() {
        db.saveToFiles();
    }
};

int main() {
    Server server(5000);
    server.run();
    return 0;
}