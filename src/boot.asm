; boot.asm
; Multiboot2(32비트 프로텍티드 모드)로 진입한 뒤, long mode(64비트)로 전환해서
; 64비트 kmain을 호출하는 트램폴린.
;
; 참고: QEMU의 내장 -kernel 멀티부트 로더는 ELF64 커널을 못 읽는다
; ("Cannot load x86-64 image, give a 32bit one.") 그래서 Multiboot1 대신
; Multiboot2 헤더를 쓰고, GRUB2로 부팅 가능한 ISO를 만들어 -cdrom으로 띄운다.
section .multiboot
align 8
mb2_header_start:
    dd 0xE85250D6                                   ; multiboot2 magic
    dd 0                                             ; architecture: 0 = i386
    dd mb2_header_end - mb2_header_start             ; header length
    dd -(0xE85250D6 + 0 + (mb2_header_end - mb2_header_start)) ; checksum

    ; end tag
    align 8
    dw 0
    dw 0
    dd 8
mb2_header_end:

section .text
bits 32
global _start
global _memory_info
extern kmain

_start:
    ; 스택 설정 (esp 레지스터에 스택 끝 주소 할당)
    mov esp, stack_top
    ; _memory_info는 64비트 포인터 슬롯(8byte)이므로 상위 32비트도 0으로 채운다
    ; (ebx는 Multiboot 스펙상 항상 32비트 값이라 4GB 미만 주소만 온다)
    mov [_memory_info], ebx
    mov dword [_memory_info + 4], 0

    call check_cpuid
    call check_long_mode

    call setup_page_tables
    call enable_paging

    lgdt [gdt64.pointer]
    jmp gdt64.code_seg:long_mode_start

; EFLAGS의 ID 비트(21)를 뒤집어 봐서 CPUID 명령어 지원 여부를 확인한다.
check_cpuid:
    pushfd
    pop eax
    mov ecx, eax
    xor eax, 1 << 21
    push eax
    popfd
    pushfd
    pop eax
    push ecx
    popfd
    cmp eax, ecx
    je no_long_mode
    ret

; CPUID extended function과 long mode 지원(EDX bit 29) 여부를 확인한다.
check_long_mode:
    mov eax, 0x80000000
    cpuid
    cmp eax, 0x80000001
    jb no_long_mode

    mov eax, 0x80000001
    cpuid
    test edx, 1 << 29
    jz no_long_mode
    ret

; PML4 -> PDPT -> PD (2MB page) 로 물리 메모리 0~1GB를 identity mapping 한다.
; (실제 감지된 메모리 크기에 맞춘 재구성은 커널의 C 코드(paging)에서 수행한다.)
setup_page_tables:
    mov eax, pdpt_table
    or eax, 0x3 ; present + writable
    mov [pml4_table], eax

    mov eax, pd_table
    or eax, 0x3
    mov [pdpt_table], eax

    xor ecx, ecx
.fill_pd:
    mov eax, 0x200000
    mul ecx
    or eax, 0x83 ; present + writable + PS(2MB page)
    mov [pd_table + ecx * 8], eax
    inc ecx
    cmp ecx, 512
    jne .fill_pd
    ret

enable_paging:
    ; PAE 활성화
    mov eax, cr4
    or eax, 1 << 5
    mov cr4, eax

    ; PML4 물리 주소를 CR3에 로드
    mov eax, pml4_table
    mov cr3, eax

    ; EFER.LME 설정
    mov ecx, 0xC0000080
    rdmsr
    or eax, 1 << 8
    wrmsr

    ; CR0.PG 활성화 -> IA-32e(compatibility) 모드 진입
    mov eax, cr0
    or eax, 1 << 31
    mov cr0, eax
    ret

no_long_mode:
    mov dx, 0x3f8
    mov al, 'E'
    out dx, al
.hang:
    hlt
    jmp .hang

bits 64
long_mode_start:
    mov ax, gdt64.data_seg
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    mov ss, ax

    mov rsp, stack_top
    call kmain

.halt:
    hlt
    jmp .halt

section .rodata
align 16
gdt64:
    dq 0 ; null descriptor
.code_seg: equ $ - gdt64
    dq (1<<44) | (1<<47) | (1<<41) | (1<<43) | (1<<53) ; 64비트 코드 세그먼트
.data_seg: equ $ - gdt64
    dq (1<<44) | (1<<47) | (1<<41) ; 데이터 세그먼트
.pointer:
    dw $ - gdt64 - 1
    dq gdt64

section .bss
align 4096
pml4_table:
    resb 4096
pdpt_table:
    resb 4096
pd_table:
    resb 4096

align 16
_memory_info: resb 8
stack_bottom:
    resb 16384 ; 16KB 스택 예약
stack_top:
