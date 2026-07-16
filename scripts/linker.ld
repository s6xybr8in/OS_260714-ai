/* linker.ld */
OUTPUT_FORMAT(elf64-x86-64)
OUTPUT_ARCH(i386:x86-64)
ENTRY(_start)

SECTIONS
{
    /* 1MB 지점에서 시작 */
    . = 1M;
    _kernel_start = .;

    .text BLOCK(4K) : ALIGN(4K)
    {
        *(.multiboot)
        *(.text)
    }

    .rodata BLOCK(4K) : ALIGN(4K)
    {
        *(.rodata)
    }

    .data BLOCK(4K) : ALIGN(4K)
    {
        *(.data)
    }

    .bss BLOCK(4K) : ALIGN(4K)
    {
        *(COMMON)
        *(.bss)
    }
    /* [중요] 리눅스 컴파일러가 넣는 불필요한 섹션들 제거 */
    /DISCARD/ :
    {
        *(.comment)
        *(.eh_frame)
        
        *(.note.gnu.build-id)
    }
    _kernel_end = .;   
}