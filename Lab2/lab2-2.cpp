#include <iostream>
#include <unistd.h>
#include <sys/wait.h>

using namespace std;

int main() {
    cout << "====================================" << endl;
    cout << "OS PROCESS CREATION DEMONSTRATION" << endl;
    cout << "====================================" << endl;
    cout << "\nConcepts Demonstrated:" << endl;
    cout << "1. Process Creation (fork + exec)" << endl;
    cout << "2. Parent-Child Relationship" << endl;
    cout << "3. Concurrent Execution" << endl;
    cout << "4. Process Synchronization (waitpid)" << endl;
    cout << "5. Exit Status Communication" << endl;
    cout << "====================================" << endl;

    cout << "\nParent: About to create child process..." << endl;
    cout << "Parent PID: " << getpid() << endl;

    pid_t pid = fork();   // สร้าง Process ใหม่

    if (pid < 0) {
        cout << "fork failed" << endl;
        return 1;
    }

    if (pid == 0) {
        // ===== CHILD =====
        cout << "\n=== CHILD PROCESS ===" << endl;
        cout << "Child PID: " << getpid() << endl;
        cout << "Child PPID: " << getppid() << endl;
        cout << "Child is executing..." << endl;

        for (int i = 1; i <= 3; i++) {
            cout << "Child: Working... " << i << "/3" << endl;
            usleep(500000);   // 500 ms
        }

        cout << "Child: Completed execution" << endl;
        cout << "Child: Exiting with status 0" << endl;
        return 0;
    }

    // ===== PARENT =====
    cout << "\n=== PARENT PROCESS ===" << endl;
    cout << "Parent PID: " << getpid() << endl;
    cout << "Created child with PID: " << pid << endl;

    cout << "\nParent: Continuing execution while child runs..." << endl;
    for (int i = 1; i <= 3; i++) {
        cout << "Parent: Doing work... " << i << "/3" << endl;
        usleep(700000);   // 700 ms
    }

    cout << "\nParent: Waiting for child process to finish..." << endl;

    int status;
    waitpid(pid, &status, 0);   // รอ Child จบ

    if (WIFEXITED(status)) {
        cout << "Parent: Child exited with status " << WEXITSTATUS(status) << endl;
    }

    cout << "Parent: All done!" << endl;

    cout << "\n====================================" << endl;
    cout << "DEMONSTRATION COMPLETE" << endl;
    cout << "====================================" << endl;

    return 0;
}
