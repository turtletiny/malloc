#include <cstddef>
#include <unistd.h>

struct header {
    size_t size;
    bool is_free;
};

void *malloc(size_t size) {
    void *block = sbrk(size);
    return (block == (void *)-1) ? nullptr : block;
}
