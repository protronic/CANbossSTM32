/**
 * Minimale Systemaufrufe fuer newlib-nano: Heap fuer CANopenNode (CO_new),
 * Ausgaben von printf werden verworfen.
 */
#include <errno.h>
#include <stddef.h>
#include <stdint.h>
#include <sys/stat.h>

extern uint8_t _end;        /* Anfang des Heaps, aus dem Linker-Skript */
extern uint8_t _heap_limit; /* Ende des Heaps */

void *_sbrk(ptrdiff_t increment)
{
    static uint8_t *heap_end = &_end;
    uint8_t *previous = heap_end;

    if ((heap_end + increment) > &_heap_limit) {
        errno = ENOMEM;
        return (void *)-1;
    }
    heap_end += increment;
    return previous;
}

int _write(int file, const char *data, int length)
{
    (void)file;
    (void)data;
    return length;
}

int _read(int file, char *data, int length)
{
    (void)file;
    (void)data;
    (void)length;
    return 0;
}

int _close(int file)
{
    (void)file;
    return -1;
}

int _fstat(int file, struct stat *status)
{
    (void)file;
    status->st_mode = S_IFCHR;
    return 0;
}

int _isatty(int file)
{
    (void)file;
    return 1;
}

int _lseek(int file, int offset, int whence)
{
    (void)file;
    (void)offset;
    (void)whence;
    return 0;
}

int _getpid(void)
{
    return 1;
}

int _kill(int pid, int signal)
{
    (void)pid;
    (void)signal;
    errno = EINVAL;
    return -1;
}

void _exit(int status)
{
    (void)status;
    while (1) {
    }
}
