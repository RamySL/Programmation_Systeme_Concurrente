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
    
    // 1. Create shared memory
    // O_TRUNC permet d'écraser un segment existant mal nettoyé (plus robuste pour les tests)
    int fd = shm_open(shm_name, O_RDWR | O_CREAT | O_TRUNC, 0666);
    if (fd == -1) {
        perror("pipe_create: shm_open failed");
        return -1;
    }

    // 2. Set size of shared memory
    if (ftruncate(fd, sizeof(PipeShm)) == -1) {
        perror("pipe_create: ftruncate failed");
        close(fd);
        shm_unlink(shm_name); 
        return -1;
    }
    // 3. Map the shared memory to initialize it
    PipeShm *shm = (PipeShm *)mmap(NULL, sizeof(PipeShm), PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    if (shm == MAP_FAILED) {
        perror("pipe_create: mmap failed");
        close(fd);
        shm_unlink(shm_name);
        return -1;
    }

    // 4. Initialize the PipeShm structure
    // Met tout à 0 (head, tail, count, nbReaders, nbWriters)
    memset(shm, 0, sizeof(PipeShm));

    // 5. Initialize Semaphores
    // Attention : pshared (2ème arg) doit être à 1 pour le partage entre processus !
    
    // Mutex initialisé à 1 (déverrouillé)
    if (sem_init(&shm->mutex, 1, 1) == -1) {
        perror("sem_init mutex"); 
        return -1; 
    }
    
    // Sem filled init à 0 (rien à lire au début)
    if (sem_init(&shm->sem_filled, 1, 0) == -1) {
        perror("sem_init filled"); 
        return -1;
    }
    
    // Sem empty init à PIPE_BUF (tout est vide au début)
    if (sem_init(&shm->sem_empty, 1, PIPE_BUF) == -1) {
        perror("sem_init empty"); 
        return -1;
    }

    // 6. Unmap and close (setup persists in shared memory)
    // On a fini de créer l'usine, on ferme la porte. Les clients utiliseront pipe_open.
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
    if (fd == -1) {
        return nullptr; 
    }

    // Map the shared memory
    PipeShm *shm = (PipeShm *)mmap(NULL, sizeof(PipeShm), PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    if (shm == MAP_FAILED) {
        close(fd);
        return nullptr;
    }

    // Can close fd after mmap
    close(fd);

    if (sem_wait(&shm->mutex) == -1) {
        munmap(shm, sizeof(PipeShm));
        return nullptr;
    }

    // Increment nbReaders or nbWriters
    if (oflags == O_RDONLY) {
        shm->nbReaders++;
    } else if (oflags == O_WRONLY) {
        shm->nbWriters++;
    } else {
        // pas censé arrivé
        sem_post(&shm->mutex);
        munmap(shm, sizeof(PipeShm));
        errno = EINVAL;
        return nullptr;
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

    // wait until some data available or no writers
    while (true) {
        if (sem_wait(&shm->sem_filled) == -1) {
            perror("pipe_read: sem_wait filled");
            return -1;
        }
        if (sem_wait(&shm->mutex) == -1) {
            perror("pipe_read: sem_wait mutex");
            return -1;
        }

        // Check if pipe is empty and no writers : EOF
        if (shm->count > 0) {
            break; 
        }

        // pas de données
        if (shm->nbWriters == 0) {
            // Plus d'écrivains et buffer vide -> EOF
            // !!!! on reposte sem_filled pour réveiller les autres lecteurs potentiels
            sem_post(&shm->sem_filled);
            sem_post(&shm->mutex);
            return 0;
        }

        sem_post(&shm->mutex);
    }

    // a partir d'ici, on a le mutex et on sait que shm->count > 0 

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

    if (shm->count > 0) {
        sem_post(&shm->sem_filled);
    }
    
    sem_post(&shm->mutex);
    return to_read;
}


/*
Il faut vérifier après notre écriture si il reste de l'espace, pour notifier encore un autre ecrivain 
*/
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
    while (true) {
        if (sem_wait(&shm->sem_empty) == -1) {
            if (errno == EINTR) continue;
            return -1;
        }

        if (sem_wait(&shm->mutex) == -1) return -1;

        // Check if no readers => SIGPIPE
        if (shm->nbReaders == 0) {
            sem_post(&shm->mutex);
            sem_post(&shm->sem_empty); // Relâcher pour d'autres potentiels
            raise(SIGPIPE);
            errno = EPIPE;
            return -1;
        }

        // Check space
        if (PIPE_BUF - shm->count >= count) {
            break;
        }

        sem_post(&shm->mutex);
    }
    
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
    sem_post(&shm->sem_filled);

    // S'il reste de la place, signaler l'écrivain suivant
    if (PIPE_BUF - shm->count > 0) {
        sem_post(&shm->sem_empty);
    }
    
    sem_post(&shm->mutex);

    return count;
}

int pipe_close(Pipe *handle) {
    if (handle == nullptr) {
        errno = EBADF;
        return -1;
    }
    
    PipeShm *shm = handle->shm;
    
    if (sem_wait(&shm->mutex) == -1) {
        perror("pipe_close: sem_wait mutex");
        return -1;
    }
    
    // Decrement reader or writer count
    // Warn other process as needed (e.g. if last reader/writer)

    if (handle->oflags == O_RDONLY) {
        shm->nbReaders--;
        // si c'était le dernier lecteur, il faut réveiller les écrivains bloqués sur sem_empty
        // pour qu'ils s'aperçoivent qu'il n'y a plus de lecteurs (et prennent un SIGPIPE).
        if (shm->nbReaders == 0) {
            sem_post(&shm->sem_empty);
        }
    } else if (handle->oflags == O_WRONLY) {
        shm->nbWriters--;
        // si c'était le dernier écrivain, il faut réveiller les lecteurs bloqués sur sem_filled
        // pour qu'ils s'aperçoivent qu'il n'y a plus d'écrivains (et retournent EOF).
        if (shm->nbWriters == 0) {
            sem_post(&shm->sem_filled);
        }
    }
    sem_post(&shm->mutex);

    // Unmap memory
    if (munmap(shm, sizeof(PipeShm)) == -1) {
        perror("pipe_close: munmap");
    }

    // Free handle
    delete handle;
    
    return 0;
}

int pipe_unlink(const char *name) {
    // Construct shared memory name
    char shm_name[256];
    snprintf(shm_name, sizeof(shm_name), "/%s", name);

    // !! un autre map pcq sous linux c'est recommandé de faire destroy sur les semaphore
    int fd = shm_open(shm_name, O_RDWR, 0);
    if (fd != -1) {
        PipeShm *shm = (PipeShm *)mmap(NULL, sizeof(PipeShm), PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
        if (shm != MAP_FAILED) {
            // Destruction des sémaphores
            sem_destroy(&shm->mutex);
            sem_destroy(&shm->sem_filled);
            sem_destroy(&shm->sem_empty);
            
            munmap(shm, sizeof(PipeShm));
        }
        close(fd);
    }
    
    // Unlink shared memory (this also destroys the embedded semaphores)
    if (shm_unlink(shm_name) == -1) {
        return -1;
    }
    
    return 0;
}


} // namespace pr

