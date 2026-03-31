#include <cstring>
#include <iostream>
#include <cstdio>
#include <cstdlib>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

int main(int argc, char **argv) {

  // Parse command line arguments: find the pipe separator "|"
  // Format: ./pipe cmd1 [args...] | cmd2 [args...]
  char **cmd1 = nullptr;
  char **cmd2 = nullptr;

  if (argc < 4) {
      std::cout << "Censé avoir au moins 4 argc";
      return -1;
  }

  cmd1 = &argv[1];
  
  for (int i = 1; i < argc; ++i) {
      if (std::strcmp(argv[i], "|") == 0) {
          argv[i] = nullptr; // Terminate the argument list for cmd1
          cmd2 = &argv[i + 1]; // cmd2 starts right after "|"
          break;
      }
  }

  // Create a pipe for inter-process communication
  int pipefd[2];
  if (pipe(pipefd) == -1) {
      perror("pipe");
      return -1;
  }

  // Fork the first child process ; child redirects out to write end of pipe, then exec
  pid_t pid1 = fork();
  if (pid1 == -1) {
      perror("fork 1");
      return -1;
  }

  if (pid1 == 0) {
      // child 1: writer
      close(pipefd[0]); // close unused read end
      if (dup2(pipefd[1], STDOUT_FILENO) == -1) {
          perror("dup2 child 1");
          exit(1);
      }
      close(pipefd[1]); // Close write end after duplicating

      execvp(cmd1[0], cmd1);
      perror("execvp child 1, pas censé arrivé");
      exit(1);
  }

  // Fork the second child process ; child redirects in from read end of pipe, then exec
  pid_t pid2 = fork();
  if (pid2 == -1) {
      perror("fork 2");
      return 1;
  }

  if (pid2 == 0) {
          close(pipefd[1]); 
      if (dup2(pipefd[0], STDIN_FILENO) == -1) {
          perror("dup2 child 2");
          exit(1);
      }
      close(pipefd[0]); 

      execvp(cmd2[0], cmd2);
      perror("execvp child 2");
      exit(1);
  }

  // Wait for both children to finish
  // Parent must close pipe ends, otherwise reader will never get EOF
  close(pipefd[0]);
  close(pipefd[1]);

  wait(nullptr);
  wait(nullptr);

  return 0;
}