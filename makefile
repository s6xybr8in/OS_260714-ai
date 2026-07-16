# 1. 프로그램 및 경로 설정 (64비트 크로스 컴파일러로 변경)
AS      := nasm
CC      := x86_64-linux-gnu-gcc
LD      := x86_64-linux-gnu-ld
QEMU    := qemu-system-x86_64

SRC_DIR := src
OBJ_DIR := build
BIN_DIR := bin
SCRIPT_DIR := scripts

# 최종 결과물 경로
DST     := $(BIN_DIR)/myos.bin
ISO     := $(BIN_DIR)/myos.iso
ISODIR  := $(OBJ_DIR)/isodir
LINKER  := $(SCRIPT_DIR)/linker.ld

# 2. 모든 소스 파일 찾기
C_SRCS   := $(shell find $(SRC_DIR) -name "*.c")
ASM_SRCS := $(shell find $(SRC_DIR) -name "*.asm")

OBJS     := $(C_SRCS:$(SRC_DIR)/%.c=$(OBJ_DIR)/%.o)
OBJS     += $(ASM_SRCS:$(SRC_DIR)/%.asm=$(OBJ_DIR)/%.o)

# 3. 컴파일 및 링크 옵션
ASFLAGS  := -f elf64

# 커널은 FPU/SSE 상태를 저장하지 않으므로 관련 명령어 생성을 막고,
# 인터럽트 중 스택 손상을 막기 위해 red zone도 비활성화한다.
# -mcmodel=kernel: 커널이 higher-half(상위 -2GB) 가상주소에 링크된다는 것을
# gcc에게 알려줘서 그 범위에 맞는 주소 계산 코드를 생성하게 한다.
CFLAGS   := -std=gnu99 -ffreestanding -O2 -Wall -Wextra \
            -m64 -mcmodel=kernel -mno-red-zone -mno-mmx -mno-sse -mno-sse2 \
            -fno-stack-protector -fno-pie -fno-stack-check \
            -I$(SRC_DIR)/include

LDFLAGS  := -T $(LINKER) -nostdlib

# ---------------------------------------------------------

.PHONY: all clean run debug prepare iso

all: prepare $(DST)

# 빌드 및 출력 디렉터리 생성
prepare:
	@mkdir -p $(BIN_DIR)
	@mkdir -p $(OBJ_DIR)
	@find $(SRC_DIR) -type d | sed 's|^$(SRC_DIR)|$(OBJ_DIR)|' | xargs mkdir -p

# 최종 커널 바이너리 링크
$(DST): $(OBJS)
	$(LD) $(LDFLAGS) $(OBJS) -o $(DST)
	@echo "Build Complete: $(DST)"

# C 파일 컴파일 규칙
$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c
	@echo "Compiling C: $<"
	$(CC) $(CFLAGS) -c $< -o $@

# ASM 파일 컴파일 규칙
$(OBJ_DIR)/%.o: $(SRC_DIR)/%.asm
	@echo "Assembling: $<"
	$(AS) $(ASFLAGS) $< -o $@

# ---------------------------------------------------------

# QEMU의 -kernel 멀티부트 로더는 ELF64 커널을 읽지 못하므로
# (Multiboot2 + GRUB2 부트로더가 든) ISO를 만들어 -cdrom으로 부팅한다.
iso: prepare $(DST)
	@mkdir -p $(ISODIR)/boot/grub
	@cp $(DST) $(ISODIR)/boot/myos.bin
	@printf 'set timeout=0\nset default=0\nmenuentry "myos" {\n\tmultiboot2 /boot/myos.bin\n}\n' > $(ISODIR)/boot/grub/grub.cfg
	grub-mkrescue -o $(ISO) $(ISODIR) 2>/dev/null
	@echo "ISO Complete: $(ISO)"

# 실행 및 디버그
run: iso
	$(QEMU) -cdrom $(ISO) -nographic -serial mon:stdio

debug: iso
	$(QEMU) -cdrom $(ISO) -nographic -serial mon:stdio -s -S

clean:
	rm -rf $(OBJ_DIR) $(BIN_DIR)
	@echo "Cleaned up."