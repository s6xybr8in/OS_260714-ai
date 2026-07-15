#include "paging.h"

// 페이지 테이블 1개 = 4MB. 감지된 물리 메모리 전체를 identity mapping 하기 위한
// 정적 배열. (kmalloc이 아직 없는 시점에 호출되므로 동적 할당 불가)
#define MAX_PAGE_TABLES 32 // 32 * 4MB = 128MB (PMM_MAX_MEM과 동일)

struct page_directory page_dir __attribute__((aligned(4096)));
static struct page_table page_tables[MAX_PAGE_TABLES] __attribute__((aligned(4096)));

void set_pte(pte_t *pte, int i, uint32_t addr)
{
    pte->frame_addr = (addr >> 12) + i;
    pte->present = 1;
    pte->read_write = 1;
    pte->user_priv = 0;
    pte->reserved = 0;
}

static void set_pde(int i, uint32_t table_addr)
{
    page_dir.entry[i] = (table_addr & 0xFFFFF000) | 3; // present + read/write
}

void init_paging(uint32_t mem_upper_kb)
{
    cli();

    uint32_t total_mem = 0x100000 + mem_upper_kb * 1024;
    uint32_t num_tables = total_mem / 0x400000 + 1; // 4MB 단위로 올림
    if (num_tables > MAX_PAGE_TABLES) {
        num_tables = MAX_PAGE_TABLES;
    }

    for (int i = 0; i < 1024; i++) {
        page_dir.entry[i] = 0;
    }

    for (uint32_t t = 0; t < num_tables; t++) {
        for (int i = 0; i < 1024; i++) {
            set_pte(page_tables[t].entry + i, i, t * 0x400000);
        }
        set_pde(t, (uint32_t)&page_tables[t]);
    }

    paging_flush((uint32_t)&page_dir);
    sti();
}
