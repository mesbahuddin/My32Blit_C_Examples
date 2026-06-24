#include <sys/stat.h>
#include <sys/types.h>
#include <errno.h>
void _init(void) {}
void _fini(void) {}
int _close(int f) { (void)f; return -1; }
int _fstat(int f, struct stat *st) { (void)f; st->st_mode = S_IFCHR; return 0; }
int _isatty(int f) { (void)f; return 1; }
int _lseek(int f, int p, int d) { (void)f;(void)p;(void)d; return 0; }
int _read(int f, char *p, int l) { (void)f;(void)p;(void)l; return 0; }
int _write(int f, char *p, int l) { (void)f;(void)p;(void)l; return 0; }
int _getpid(void) { return 1; }
int _kill(int p, int s) { (void)p;(void)s; errno = EINVAL; return -1; }
extern char _ebss;
caddr_t _sbrk(int incr) {
    static char *heap_end;
    char *prev_heap_end;
    if (heap_end == 0) heap_end = &_ebss;
    prev_heap_end = heap_end;
    heap_end += incr;
    return (caddr_t)prev_heap_end;
}
