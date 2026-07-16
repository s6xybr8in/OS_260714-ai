bits 64

global paging_flush
paging_flush:
    ; x86_64 SysV: 첫 번째 인자(PML4 물리주소)는 rdi. PG/LME는 boot.asm의
    ; long mode 트램폴린에서 이미 켜져 있으므로 CR3만 다시 로드하면 된다.
    mov cr3, rdi
    ret
