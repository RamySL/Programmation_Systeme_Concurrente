#include "pipe.h"

#include <fcntl.h>
#include <unistd.h>
#include <limits.h> // For PIPE_BUF
#include <semaphore.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <cstring>
#include <cerrno>
#include <cstdio>
#include <signal.h>
#include <algorithm>

namespace pr {

// Place this in shared memory !    
struct PipeShm {
    char buffer[PIPE_BUF];
    size_t head; // write position
    size_t tail; // read position
    size_t count; // number of bytes in the pipe
    size_t nbReaders; // number of readers
    size_t nbWriters; // number of writers
    // TODO : semaphores
    sem_t mutex;
    sem_t sem_filled;
    sem_t sem_empty;

};

// This is per-process handle, not in shared memory
struct Pipe {
    PipeShm *shm; // pointer to shared memory
    int oflags; // O_RDONLY or O_WRONLY
};

int pipe_create(const char *name) {
    // Construct shared memory name
    char shm_name[256];
    // add a '/' at the beginning for shm_open
    snprintf(shm_name, sizeof(shm_name), "/%s", name);

    // Try to create shared memory with O_CREAT|O_EXCL
    int fd = shm_open(shm_name,O_CREAT | O_EXCL, 0666);
    if (fd == -1) {
        perror("pipe_create: shm_open failed");
    }
    // Set size of shared memory
    ftruncate(fd, sizeof(PipeShm));
    
    // Map the shared memory 
    // !! On a besoin du map pour pouvoir init la struct pour le system dans le fichier partagé 
    PipeShm *shm = (PipeShm *)mmap(NULL, sizeof(PipeShm), PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    
    // Initialize the PipeShm structure
    memset(shm, 0, sizeof(PipeShm));

    // Including semaphores
    sem_init(&shm->mutex, 1, 1);
    sem_init(&shm->sem_filled, 1, 0);
    sem_init(&shm->sem_empty, 1, 1);

    // Unmap and close (setup persists in shared memory)
    munmap(shm, sizeof(PipeShm));
    close(fd);
    
    return 0;
}



Pipe * pipe_open(const char *name, int oflags) {
    // Construct shared memory name
    char shm_name[256];
    snprintf(shm_name, sizeof(shm_name), "/%s", name);
    
    // Open shared memory (without O_CREAT)
    int fd = shm_open(shm_name, O_RDWR, 0);
    // Map the shared memory
    PipeShm *shm = (PipeShm *)mmap(NULL, sizeof(PipeShm), PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);

    // Can close fd after mmap
    close(fd);
    // Increment nbReaders or nbWriters
    sem_wait(&shm->mutex);

    if (oflags == O_RDONLY) {
        shm->nbReaders++;
    } else if (oflags == O_WRONLY) {
        shm->nbWriters++;
    }

    sem_post(&shm->mutex);
    
    // Create and return Pipe handle
    Pipe *handle = new Pipe();
    handle->shm = shm;
    handle->oflags = oflags;
    return handle;

}

ssize_t pipe_read(Pipe *handle, void *buf, size_t count) {
    if (handle == nullptr || handle->oflags != O_RDONLY) {
        errno = EBADF;
        return -1;
    } else if (count > PIPE_BUF) {
        errno = EINVAL;
        return -1;
    }
    PipeShm *shm = handle->shm;


    // Check if pipe is empty and no writers : EOF
    while(true){
            // wait until some data available or no writers
        sem_wait(&shm->sem_filled);
        sem_wait(&shm->mutex);
        if (shm->count > 0) {
            break;
        }else if (shm->nbWriters == 0) {
            // LA c'ets EOF
            sem_post(&shm->sem_filled);
            sem_post(&shm->mutex);
            return 0;
        }else{
            sem_post(&shm->mutex);
        }
    }
    
        // Read min(count, shm->count) bytes
    size_t to_read = std::min(count, shm->count);
    char *output = (char *)buf;
    
    // Handle circular buffer: may need to copy in two parts
    size_t first_chunk = std::min(to_read, PIPE_BUF - shm->tail);
    memcpy(output, &shm->buffer[shm->tail], first_chunk);

    if (first_chunk < to_read) {
        // Wrap around to beginning of buffer
        memcpy(output + first_chunk, &shm->buffer[0], to_read - first_chunk);
    }
    
    shm->tail = (shm->tail + to_read) % PIPE_BUF;
    shm->count -= to_read;

    // warn other readers/writers if needed
    sem_post(&shm->sem_empty);
    sem_post(&shm->mutex);

    return to_read;
    
}

ssize_t pipe_write(Pipe *handle, const void *buf, size_t count) {
    if (handle == nullptr || handle->oflags != O_WRONLY) {
        errno = EBADF;
        return -1;
    } else if (count > PIPE_BUF) {
        errno = EINVAL;
        return -1;
    }
    
    PipeShm *shm = handle->shm;
    
    // wait until *enough* space available or no readers
    
    // Check if no readers => SIGPIPE
    
    // Write count bytes
    const char *input = (const char *)buf;
    
    // Handle circular buffer: may need to copy in two parts
    size_t first_chunk = std::min(count, PIPE_BUF - shm->head);
    memcpy(&shm->buffer[shm->head], input, first_chunk);
    
    if (first_chunk < count) {
        // Wrap around to beginning of buffer
        memcpy(&shm->buffer[0], input + first_chunk, count - first_chunk);
    }
    
    shm->head = (shm->head + count) % PIPE_BUF;
    shm->count += count;
    
    // warn other readers/writers if needed
    
    return count;
}

int pipe_close(Pipe *handle) {
    if (handle == nullptr) {
        errno = EBADF;
        return -1;
    }
    
    PipeShm *shm = handle->shm;
    
    // Decrement reader or writer count
    // Warn other process as needed (e.g. if last reader/writer)
    
    // Unmap memory
    // Free handle
    delete handle;
    
    return 0;
}

int pipe_unlink(const char *name) {
    // Construct shared memory name
    char shm_name[256];
    snprintf(shm_name, sizeof(shm_name), "/%s", name);
    
    // Unlink shared memory (this also destroys the embedded semaphores)
    
    return 0;
}

} // namespace pr

