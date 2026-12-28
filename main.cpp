#include <cstddef>
#include <cstdlib>
#include <cstring>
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

Header *search_free_block(size_t size) {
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
    header = search_free_block(size);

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

void free(void *block) {
    Header *header;
    Header *tmp;
    void *prog_break;

    if (!block)
        return;

    pthread_mutex_lock(&G_MALLOC_LOCK);
    header = (Header *)block - 1;

    prog_break = sbrk(0);
    if ((char *)block + header->size == prog_break) {
        if (head == tail) {
            head = nullptr;
            tail = nullptr;
        } else {
            tmp = head;
            while (tmp) {
                if (tmp->next == tail) {
                    tmp->next = nullptr;
                    tail = tmp;
                }
                tmp = tmp->next;
            }
        }
        sbrk(0 - sizeof(Header) - header->size);
        pthread_mutex_unlock(&G_MALLOC_LOCK);
        return;
    }
    header->is_free = true;
    pthread_mutex_unlock(&G_MALLOC_LOCK);
}

void *calloc(size_t num, size_t nsize) {
    if (!num || !nsize)
        return nullptr;

    size_t size = num * nsize;

    // overflow check
    if (nsize != size / num)
        return nullptr;

    void *block = mem::malloc(size);
    if (!block)
        return nullptr;

    memset(block, 0, size);
    return block;
}

void *realloc(void *block, size_t size) {
    if (!block || !size)
        return mem::malloc(size);

    Header *header = (Header *)block - 1;
    if (header->size >= size)
        return block;
    void* ret = mem::malloc(size);
    if (ret) {
        memcpy(ret, block, header->size);
        mem::free(block);
    }
    return ret;
}

} // namespace mem

int main() {
    auto a = mem::malloc(3);
    mem::free(a);
}
