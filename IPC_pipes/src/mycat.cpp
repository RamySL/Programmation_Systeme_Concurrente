#include <fcntl.h>
#include <unistd.h>
#include <iostream>
#include <cstring>
#include <cstdio>
#include <cerrno>

int main(int argc, char *argv[]) {
    const int BUFFER_SIZE = 4096;
    char buffer[BUFFER_SIZE];

    if (argc == 1) {
        ssize_t bytes_read;
        while ((bytes_read = read(STDIN_FILENO, buffer, BUFFER_SIZE)) > 0) {
            write(STDOUT_FILENO, buffer, bytes_read);
        }
    } else {
        for (int i = 1; i < argc; ++i) {
            int fd = open(argv[i], O_RDONLY);
            if (fd == -1) {
                std::cerr << argv[i] << ": " << std::strerror(errno) << std::endl;
                continue;
            }

            ssize_t bytes_read;
            while ((bytes_read = read(fd, buffer, BUFFER_SIZE)) > 0) {
                write(STDOUT_FILENO, buffer, bytes_read);
            }

            close(fd);
        }
    }
    return 0;
}