/* linker.ld */
OUTPUT_FORMAT(elf64-x86-64)
OUTPUT_ARCH(i386:x86-64)
ENTRY(_start)

/* higher-half 커널 가상주소 베이스 ("top -2GB" 관례).
   boot.asm / mem/paging.c에도 같은 값이 나오는데, 링커 스크립트는 C 헤더를
   include 할 수 없어서 상수를 그대로 복사해 둔다. 값을 바꾸면 세 군데 다 맞춰야 함. */
KERNEL_VMA = 0xFFFFFFFF80000000;

SECTIONS
{
    /* 물리 1MB: GRUB가 실제로 커널을 올려놓는 위치.
       .boot 섹션은 paging이 켜지기 전에 실행/참조되므로 물리 주소 그대로
       (=identity) 링크해야 한다. */
    . = 1M;
    _kernel_phys_start = .;

    .boot ALIGN(4K) :
    {
        *(.multiboot)
        *(.boot.text)
        *(.boot.data)
        *(.boot.bss)
    }

    /* 여기서부터 higher-half로 링크: 가상주소는 KERNEL_VMA + 물리주소이고,
       실제 로드는 AT()로 지정한 물리 위치(=바로 위 .boot 다음)에 이어서 한다. */
    . += KERNEL_VMA;

    .text ALIGN(4K) : AT(ADDR(.text) - KERNEL_VMA)
    {
        *(.text)
        *(.text.*)
    }

    .rodata ALIGN(4K) : AT(ADDR(.rodata) - KERNEL_VMA)
    {
        *(.rodata)
        *(.rodata.*)
    }

    .data ALIGN(4K) : AT(ADDR(.data) - KERNEL_VMA)
    {
        *(.data)
        *(.data.*)
    }

    .bss ALIGN(4K) : AT(ADDR(.bss) - KERNEL_VMA)
    {
        *(COMMON)
        *(.bss)
        *(.bss.*)
    }

    /* [중요] 리눅스 컴파일러가 넣는 불필요한 섹션들 제거 */
    /DISCARD/ :
    {
        *(.comment)
        *(.eh_frame)
        *(.note.gnu.build-id)
    }

    _kernel_start = KERNEL_VMA + _kernel_phys_start; /* 커널 가상주소 시작 */
    _kernel_end = .;                                 /* 커널 가상주소 끝 */
    _kernel_phys_end = _kernel_end - KERNEL_VMA;      /* 커널 물리주소 끝 */
}
