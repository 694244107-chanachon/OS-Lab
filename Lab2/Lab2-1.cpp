#include <iostream>
#include <fstream>
#include <string>
#include <unistd.h>      // fork(), getpid(), getppid(), sleep()
#include <sys/wait.h>    // wait()
#include <sys/types.h>   // pid_t

using namespace std;

// Global variable to demonstrate separate address spaces
int globalCounter = 0;

// Read process info from /proc/<pid>/status and print it
void printProcInfo(pid_t pid, const string &label) {
    ifstream file("/proc/" + to_string(pid) + "/status");
    if (!file) {
        cout << "[" << label << "] Cannot read info for PID " << pid
             << " (process no longer exists)" << endl;
        return;
    }

    cout << "--- " << label << " (PID " << pid << ") ---" << endl;
    string line;
    while (getline(file, line)) {
        if (line.rfind("Name:", 0) == 0 ||
            line.rfind("State:", 0) == 0 ||
            line.rfind("PPid:", 0) == 0 ||
            line.rfind("Threads:", 0) == 0 ||
            line.rfind("VmRSS:", 0) == 0) {
            cout << "  " << line << endl;
        }
    }
}

int main() {
    cout << "===== Process Info with fork() =====" << endl;
    printProcInfo(getpid(), "Original process (before fork)");
    cout << "Initial globalCounter: " << globalCounter << endl;

    // Create a new process
    pid_t pid = fork();

    // Error handling
    if (pid < 0) {
        cerr << "fork() failed" << endl;
        return 1;
    }

    // ---------- CHILD PROCESS (pid == 0) ----------
    if (pid == 0) {
        cout << "\n[CHILD] Started" << endl;
        printProcInfo(getpid(), "CHILD");

        // Modify the variable -> triggers Copy-on-Write
        globalCounter = 100;
        cout << "[CHILD] globalCounter = " << globalCounter << endl;

        sleep(3);   // Simulate work
        cout << "[CHILD] Terminating with exit code 42" << endl;
        return 42;
    }

    // ---------- PARENT PROCESS (pid > 0) ----------
    sleep(1);   // Give the child time to start so we can see it sleeping
    cout << "\n[PARENT] Inspecting the running child process" << endl;
    printProcInfo(getpid(), "PARENT");
    printProcInfo(pid, "CHILD (viewed from parent)");

    globalCounter = 50;
    cout << "[PARENT] globalCounter = " << globalCounter << endl;

    // Wait for the child and collect its exit status
    int status;
    pid_t done = wait(&status);
    cout << "\n[PARENT] Child PID " << done << " has terminated" << endl;

    if (WIFEXITED(status))
        cout << "Child exit code: " << WEXITSTATUS(status) << endl;
    else if (WIFSIGNALED(status))
        cout << "Child terminated by signal: " << WTERMSIG(status) << endl;

    // After wait(), the child's /proc entry is gone
    printProcInfo(done, "CHILD (after termination)");

    cout << "\nParent's final globalCounter: " << globalCounter
         << " (child's change did not affect the parent)" << endl;
    return 0;
}
