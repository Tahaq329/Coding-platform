#include <iostream>
#include <string>
#include <sstream>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <vector>

using namespace std;

class Client {
private:
    int sock;
    struct sockaddr_in serv_addr;
    string username;
    bool loggedIn;
    
    string sendRequest(const string& request) {
        send(sock, request.c_str(), request.length(), 0);
        
        char buffer[4096] = {0};
        int bytes_read = read(sock, buffer, sizeof(buffer));
        
        if (bytes_read > 0) {
            return string(buffer, bytes_read);
        }
        return "ERROR: No response";
    }
    
public:
    Client() : loggedIn(false) {
        sock = socket(AF_INET, SOCK_STREAM, 0);
        if (sock < 0) {
            cerr << "Socket creation error" << endl;
            exit(1);
        }
        
        serv_addr.sin_family = AF_INET;
        serv_addr.sin_port = htons(5000);
        
        if (inet_pton(AF_INET, "127.0.0.1", &serv_addr.sin_addr) <= 0) {
            cerr << "Invalid address" << endl;
            exit(1);
        }
        
        if (connect(sock, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) < 0) {
            cerr << "Connection failed. Make sure server is running!" << endl;
            exit(1);
        }
        
        cout << "Connected to server!" << endl;
    }
    
    void openPDF(const string& filePath) {
        #ifdef _WIN32
            string command = "start " + filePath;
        #elif __APPLE__
            string command = "open " + filePath;
        #else
            string command = "xdg-open " + filePath;
        #endif
        
        system(command.c_str());
    }
    
    void viewProblemsByTopic() {
        cout << "\n--- Problems by Topic ---" << endl;
        
        // First get available topics
        string topicRequest = "GET_PROBLEM_TOPICS";
        string topicsResponse = sendRequest(topicRequest);
        cout << topicsResponse << endl;
        
        cout << "\nEnter topic (or 'all' for all problems): ";
        string topic;
        cin >> topic;
        
        string request = "GET_PROBLEMS_BY_TOPIC " + topic;
        string response = sendRequest(request);
        
        cout << "\n--- Problems ---" << endl;
        cout << response << endl;
        
        if (response.find("No problems found") != 0) {
            cout << "\nEnter problem ID to view details (0 to go back): ";
            int problemId;
            cin >> problemId;
            
            if (problemId > 0) {
                viewProblemDetails(problemId);
            }
        }
    }

    void viewStudyMaterials() {
        cout << "\n--- Study Materials ---" << endl;
        
        string topicRequest = "GET_TOPICS";
        string topicsResponse = sendRequest(topicRequest);
        cout << topicsResponse << endl;
        
        cout << "\nEnter topic (or 'all' for all materials): ";
        string topic;
        cin >> topic;
        
        string request = "GET_STUDY_MATERIALS " + topic;
        string response = sendRequest(request);
        
        cout << "\n--- Study Materials ---" << endl;
        cout << response << endl;
        
        if (response.find("No study materials") != 0) {
            cout << "\nEnter material ID to open PDF (0 to go back): ";
            int materialId;
            cin >> materialId;
            
            if (materialId > 0) {
                openStudyMaterial(materialId);
            }
        }
    }
    
    void openStudyMaterial(int materialId) {
        string request = "GET_MATERIAL_PDF " + to_string(materialId);
        string response = sendRequest(request);
        
        if (response.find("ERROR") == 0) {
            cout << response << endl;
        } else if (response.find("PDF_PATH|") == 0) {
            string filePath = response.substr(9);
            cout << "Opening PDF: " << filePath << endl;
            openPDF(filePath);
        }
    }

    
    void registerUser() {
        string username, password, email;
        cout << "\n--- Registration ---" << endl;
        cout << "Username: ";
        cin >> username;
        cout << "Password: ";
        cin >> password;
        cout << "Email: ";
        cin >> email;
        
        string request = "REGISTER " + username + " " + password + " " + email;
        string response = sendRequest(request);
        cout << response << endl;
    }
    
    void login() {
        string username, password;
        cout << "\n--- Login ---" << endl;
        cout << "Username: ";
        cin >> username;
        cout << "Password: ";
        cin >> password;
        
        string request = "LOGIN " + username + " " + password;
        string response = sendRequest(request);
        
        if (response.find("SUCCESS") == 0) {
            loggedIn = true;
            this->username = username;
            cout << "Login successful!" << endl;
        } else {
            cout << "Login failed: " << response << endl;
        }
    }
    
    void viewProblems() {
        cout << "\n--- Available Problems ---" << endl;
        cout << "1. Easy Problems" << endl;
        cout << "2. Medium Problems" << endl;
        cout << "3. Hard Problems" << endl;
        cout << "4. All Problems" << endl;
        cout << "Enter choice: ";
        
        int choice;
        cin >> choice;
        
        string difficulty;
        switch(choice) {
            case 1: difficulty = "easy"; break;
            case 2: difficulty = "medium"; break;
            case 3: difficulty = "hard"; break;
            case 4: difficulty = "all"; break;
            default: cout << "Invalid choice!" << endl; return;
        }
        
        string request = "GET_PROBLEMS " + difficulty;
        string response = sendRequest(request);
        
        cout << "\n" << response << endl;
        
        cout << "\nEnter problem ID to view details (0 to go back): ";
        int problemId;
        cin >> problemId;
        
        if (problemId > 0) {
            viewProblemDetails(problemId);
        }
    }
    
    void viewProblemDetails(int problemId) {
        string request = "GET_PROBLEM " + to_string(problemId);
        string response = sendRequest(request);
        
        cout << "\n--- Problem Details ---" << endl;
        cout << response << endl;
        
        if (loggedIn) {
            cout << "\n1. Submit Solution" << endl;
            cout << "2. Back" << endl;
            cout << "Choice: ";
            
            int choice;
            cin >> choice;
            
            if (choice == 1) {
                submitSolution(problemId);
            }
        } else {
            cout << "\nLogin to submit solution!" << endl;
        }
    }
    
    void submitSolution(int problemId) {
        if (!loggedIn) {
            cout << "Please login first!" << endl;
            return;
        }
        
        cout << "\n--- Submit Solution for Problem " << problemId << " ---" << endl;
        cout << "Enter your C++ code (type 'END' on a new line to finish):" << endl;
        
        cin.ignore(); 
        string code;
        string line;
        
        while (true) {
            getline(cin, line);
            if (line == "END") break;
            code += line + "\n";
        }
        
        string request = "SUBMIT " + username + " " + to_string(problemId) + "\n" + code;
        string response = sendRequest(request);
        
        cout << "\n--- Submission Result ---" << endl;
        cout << response << endl;
    }
    
    void viewProfile() {
    if (!loggedIn) {
        cout << "Please login first!" << endl;
        return;
    }
    
    string request = "GET_PROFILE " + username;  // Use GET_PROFILE instead
    string response = sendRequest(request);
    cout << response << endl;
    }
    
    void viewLeaderboard() {
        string request = "GET_LEADERBOARD";
        string response = sendRequest(request);
        
        cout << "\n--- Leaderboard ---" << endl;
        cout << response << endl;
    }
    
    void showMenu() {
    cout << "\n========== CODING PLATFORM ==========" << endl;
    cout << "1. Register" << endl;
    cout << "2. Login" << endl;
    cout << "3. View Problems by Difficulty" << endl;
    cout << "4. View Problems by Topic" << endl;
    cout << "5. Submit Solution" << endl;
    cout << "6. View Profile" << endl;
    cout << "7. View Leaderboard" << endl;
    cout << "8. Study Materials" << endl;
    cout << "9. Exit" << endl;
    cout << "====================================" << endl;
    cout << "Enter choice: ";
    }

    void run() {
    while (true) {
        showMenu();
        
        int choice;
        cin >> choice;
        
        switch(choice) {
            case 1:
                registerUser();
                break;
            case 2:
                login();
                break;
            case 3:
                viewProblems();
                break;
            case 4:
                viewProblemsByTopic();
                break;
            case 5:
                if (loggedIn) {
                    cout << "Enter problem ID: ";
                    int problemId;
                    cin >> problemId;
                    submitSolution(problemId);
                } else {
                    cout << "Please login first!" << endl;
                }
                break;
            case 6:
                viewProfile();  // This is the single profile view
                break;
            case 7:
                viewLeaderboard();
                break;
            case 8:
                viewStudyMaterials();
                break;
            case 9:
                cout << "Goodbye!" << endl;
                sendRequest("EXIT");
                close(sock);
                return;
            default:
                cout << "Invalid choice!" << endl;
        }
    }
    }
};

int main() {
    Client client;
    client.run();
    return 0;
}