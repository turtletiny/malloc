#include <cstddef>
#include <cstdlib>
#include <pthread.h>
#include <unistd.h>

namespace mem {
struct alignas(16) Header {
    size_t size;
    bool is_free;
    Header *next;
};

pthread_mutex_t G_MALLOC_LOCK;
Header *head;
Header *tail;

Header *get_free_block(size_t size) {
    Header *cur = head;

    while (cur) {
        if (cur->is_free && cur->size >= size)
            return cur;

        cur = cur->next;
    }

    return nullptr;
}

void *malloc(size_t size) {
    size_t total_size = 0;
    void *block;
    Header *header;

    if (!size)
        return nullptr;

    pthread_mutex_lock(&G_MALLOC_LOCK);
    header = get_free_block(size);

    if (header) {
        header->is_free = false;
        pthread_mutex_unlock(&G_MALLOC_LOCK);
        return (void *)(header + 1);
    }

    total_size = sizeof(Header) + size;

    block = sbrk(total_size);
    if (block == (void *)(-1)) {
        pthread_mutex_unlock(&G_MALLOC_LOCK);
        return nullptr;
    }

    header = (Header *)block;
    header->size = size;
    header->is_free = false;
    header->next = nullptr;
    if (!head)
        head = header;

    if (tail)
        tail->next = header;
    tail = header;
    pthread_mutex_unlock(&G_MALLOC_LOCK);
    return (void *)(header + 1);
}

void free(void *) {
    // implement
}

} // namespace mem

int main() {
    auto a = mem::malloc(3);
    mem::free(a);
}
