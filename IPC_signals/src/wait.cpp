#include <fcntl.h>
#include <sys/wait.h>
#include <cerrno>
#include <signal.h>
#include <iostream>
#include <string>
#include <vector>
#include <sstream>
#include <unistd.h>
#include <sys/wait.h>
#include <signal.h>
#include <cstring>
#include <cstdlib>
#include <cerrno>
#include <cstdio>


int wait_till_pid(pid_t pid) {
    int status;
    pid_t w;
    while ((w = wait(&status)) > 0) {
        if (w == pid) {
            return pid; // Trouvé 
        }
    }
    return -1; 
}

// handler vide juste pour interrompre le wait
void handler_alarm(int sig) { /* rien */ }

int wait_till_pid_timeout(pid_t pid, int sec) {
    struct sigaction sa;
    sa.sa_handler = handler_alarm;
    sa.sa_flags = 0;
    sigemptyset(&sa.sa_mask);
    sigaction(SIGALRM, &sa, NULL);

    alarm(sec); 

    int status;
    pid_t w;
    while ((w = wait(&status)) != pid) {
        if (w == -1) {
            // s interrompu par un signal SIGALRM
            if (errno == EINTR) {
                return 0; // 
            }
            return -1; 
        }
    }

    alarm(0); // désarmer l'alarme si le fils est mort avant le timeout 
    return pid;
}