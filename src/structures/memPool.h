#include <cstddef> 
#include <vector>

#ifndef MEMPOOL_H
#define MEMPOOL_H

/*
    Memory pool implemented as a intrusive free list. Instrusive due to blocks of memory
    containing a next pointer when not allocated. When a block of memory is requested we issue the block
    and the requestor can cast the bytes to the appropiate type.

    Went with std::byte as I liked the approach of no type information through templates and keeping it 
    stricly as a memory container. 
*/

class MemoryPool {
    public: 
        MemoryPool(std::size_t blockSize, std::size_t blockCount, std::size_t alignment);

        ~MemoryPool();
        
        std::byte* allocate();

        void deallocate(std::byte* p);
        
        struct Node {
            Node* next;
        };

    private:
        std::size_t blockSize_;
        std::size_t blockCount_;
        std::size_t alignment_;
        std::byte* mBlock;
        Node* head_;
    //    std::vector<std::byte*> freeList_;
};

#endif