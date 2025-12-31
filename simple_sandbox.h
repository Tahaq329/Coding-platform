#ifndef SIMPLE_SANDBOX_H
#define SIMPLE_SANDBOX_H

#include <string>
#include <cstdio>
#include <cstdlib>
#include <unistd.h>
#include <sys/wait.h>
#include <signal.h>
#include <fcntl.h>
#include <sys/time.h>
#include <sys/resource.h>
#include <errno.h>
#include <string.h>

class SimpleSandbox {
public:
    static std::string runWithTimeout(const std::string& program,
                                      const std::string& input = "",
                                      int timeout_seconds = 2,
                                      int memory_limit_mb = 256) {
        
        // Create pipes for communication
        int in_pipe[2], out_pipe[2], err_pipe[2];
        if (pipe(in_pipe) < 0 || pipe(out_pipe) < 0 || pipe(err_pipe) < 0) {
            return "ERROR:PIPE_CREATION_FAILED";
        }
        
        pid_t pid = fork();
        
        if (pid == 0) {
            // Child process
            
            // Redirect stdin
            close(in_pipe[1]);
            dup2(in_pipe[0], STDIN_FILENO);
            close(in_pipe[0]);
            
            // Redirect stdout
            close(out_pipe[0]);
            dup2(out_pipe[1], STDOUT_FILENO);
            close(out_pipe[1]);
            
            // Redirect stderr
            close(err_pipe[0]);
            dup2(err_pipe[1], STDERR_FILENO);
            close(err_pipe[1]);
            
            // Set resource limits
            struct rlimit rlim;
            
            // CPU time limit
            rlim.rlim_cur = timeout_seconds + 1;
            rlim.rlim_max = timeout_seconds + 2;
            setrlimit(RLIMIT_CPU, &rlim);
            
            // Memory limit (virtual memory)
            rlim.rlim_cur = (rlim_t)memory_limit_mb * 1024 * 1024 * 2;
            rlim.rlim_max = (rlim_t)memory_limit_mb * 1024 * 1024 * 2;
            setrlimit(RLIMIT_AS, &rlim);
            
            // Stack limit
            rlim.rlim_cur = 8 * 1024 * 1024;
            rlim.rlim_max = 8 * 1024 * 1024;
            setrlimit(RLIMIT_STACK, &rlim);
            
            // Number of processes (prevent fork bombs)
            rlim.rlim_cur = 0;
            rlim.rlim_max = 0;
            setrlimit(RLIMIT_NPROC, &rlim);
            
            // Execute the program directly (not through shell for security)
            execl(program.c_str(), program.c_str(), (char*)NULL);
            
            // If execl fails
            _exit(127);
        }
        else if (pid > 0) {
            // Parent process
            close(in_pipe[0]);
            close(out_pipe[1]);
            close(err_pipe[1]);
            
            // Write input to child
            if (!input.empty()) {
                ssize_t written = write(in_pipe[1], input.c_str(), input.length());
                if (written < 0) {
                    // Handle write error
                }
            }
            close(in_pipe[1]);
            
            // Set non-blocking mode for reading
            fcntl(out_pipe[0], F_SETFL, O_NONBLOCK);
            fcntl(err_pipe[0], F_SETFL, O_NONBLOCK);
            
            std::string output;
            std::string error_output;
            char buffer[4096];
            
            // Use alarm for timeout
            time_t start_time = time(NULL);
            time_t current_time;
            bool timeout_occurred = false;
            
            while (true) {
                current_time = time(NULL);
                if (current_time - start_time > timeout_seconds) {
                    timeout_occurred = true;
                    break;
                }
                
                // Try to read from stdout
                ssize_t bytes = read(out_pipe[0], buffer, sizeof(buffer) - 1);
                if (bytes > 0) {
                    buffer[bytes] = '\0';
                    output += buffer;
                }
                
                // Try to read from stderr
                bytes = read(err_pipe[0], buffer, sizeof(buffer) - 1);
                if (bytes > 0) {
                    buffer[bytes] = '\0';
                    error_output += buffer;
                }
                
                // Check if child has exited
                int status;
                pid_t result = waitpid(pid, &status, WNOHANG);
                
                if (result == pid) {
                    // Child has exited, read remaining data
                    while ((bytes = read(out_pipe[0], buffer, sizeof(buffer) - 1)) > 0) {
                        buffer[bytes] = '\0';
                        output += buffer;
                    }
                    while ((bytes = read(err_pipe[0], buffer, sizeof(buffer) - 1)) > 0) {
                        buffer[bytes] = '\0';
                        error_output += buffer;
                    }
                    
                    close(out_pipe[0]);
                    close(err_pipe[0]);
                    
                    // Check exit status
                    if (WIFEXITED(status)) {
                        int exit_code = WEXITSTATUS(status);
                        if (exit_code != 0) {
                            if (!error_output.empty()) {
                                return "RUNTIME_ERROR:" + error_output;
                            }
                            return "RUNTIME_ERROR:Exit code " + std::to_string(exit_code);
                        }
                        return output;
                    }
                    else if (WIFSIGNALED(status)) {
                        int sig = WTERMSIG(status);
                        if (sig == SIGXCPU) {
                            return "TIMEOUT";
                        }
                        else if (sig == SIGSEGV) {
                            return "MEMORY_ERROR:Segmentation fault";
                        }
                        else if (sig == SIGABRT) {
                            return "MEMORY_ERROR:Abort signal";
                        }
                        else if (sig == SIGKILL) {
                            return "TIMEOUT";
                        }
                        return "RUNTIME_ERROR:Signal " + std::to_string(sig);
                    }
                    return output;
                }
                else if (result < 0) {
                    // Error in waitpid
                    break;
                }
                
                // Small sleep to avoid busy waiting
                usleep(10000); // 10ms
            }
            
            // If we get here, timeout occurred
            kill(pid, SIGKILL);
            waitpid(pid, NULL, 0);
            close(out_pipe[0]);
            close(err_pipe[0]);
            
            return "TIMEOUT";
        }
        else {
            // Fork failed
            close(in_pipe[0]);
            close(in_pipe[1]);
            close(out_pipe[0]);
            close(out_pipe[1]);
            close(err_pipe[0]);
            close(err_pipe[1]);
            return "ERROR:FORK_FAILED";
        }
    }
};

#endif