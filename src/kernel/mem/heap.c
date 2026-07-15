#include "heap.h"

/*
커널 힙 (kmalloc/kfree)

- 커널 이미지 안에 정적으로 예약한 arena 위에서 동작하는 first-fit free-list
  할당자. (arena는 _kernel_start ~ _kernel_end 범위에 포함되므로 PMM이 이미
  "사용 중"으로 표시해 둔 영역이고, paging도 identity mapping 되어 있어
  바로 사용 가능하다.)
- block_header가 각 블록 앞에 붙는 형태이며, free 시 다음 블록이 free 상태면
  합친다 (단방향 리스트라 이전 블록과의 병합은 하지 않음).
*/

#define HEAP_SIZE (1 * 1024 * 1024) // 1MB
#define HEAP_ALIGN 8

typedef struct block_header {
    uint32_t size; // 이 블록이 사용 가능한 크기 (header 제외)
    int free;
    struct block_header *next;
} block_header_t;

static uint8_t heap_arena[HEAP_SIZE] __attribute__((aligned(4096)));
static block_header_t *heap_head = 0;

static uint32_t align_up(uint32_t size, uint32_t align)
{
    return (size + align - 1) & ~(align - 1);
}

void init_heap()
{
    heap_head = (block_header_t *)heap_arena;
    heap_head->size = HEAP_SIZE - sizeof(block_header_t);
    heap_head->free = 1;
    heap_head->next = 0;
}

void *kmalloc(uint32_t size)
{
    size = align_up(size, HEAP_ALIGN);

    block_header_t *cur = heap_head;
    while (cur) {
        if (cur->free && cur->size >= size) {
            // 남는 공간이 header + 최소 크기보다 크면 뒤쪽을 새 블록으로 분리
            if (cur->size >= size + sizeof(block_header_t) + HEAP_ALIGN) {
                block_header_t *new_block =
                    (block_header_t *)((uint8_t *)cur + sizeof(block_header_t) + size);
                new_block->size = cur->size - size - sizeof(block_header_t);
                new_block->free = 1;
                new_block->next = cur->next;

                cur->size = size;
                cur->next = new_block;
            }
            cur->free = 0;
            return (void *)((uint8_t *)cur + sizeof(block_header_t));
        }
        cur = cur->next;
    }
    return 0; // 할당 가능한 공간 없음
}

void kfree(void *ptr)
{
    if (!ptr) {
        return;
    }

    block_header_t *block = (block_header_t *)((uint8_t *)ptr - sizeof(block_header_t));
    block->free = 1;

    if (block->next && block->next->free) {
        block->size += sizeof(block_header_t) + block->next->size;
        block->next = block->next->next;
    }
}
