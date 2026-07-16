#ifndef SCHED_H
#define SCHED_H
#include "kernel.h"
#include "arch/isr.h"

// 지금은 데모용으로 고정 2개. 나중 단계(Phase 2+)에서 늘어날 수 있음.
#define MAX_TASKS 2

typedef enum {
    TASK_READY,
    TASK_RUNNING,
} task_state_t;

typedef struct task {
    register_t ctx; // 이 태스크가 마지막으로 멈춘 시점의 전체 레지스터 상태
    uint64_t pml4_phys;
    task_state_t state;

    // 주기적 실시간 태스크 모델 (전부 PIT tick 단위, PIT는 pit.c 기준
    // ~1000Hz라 1 tick ≈ 1ms). 지금(Phase 2)은 저장만 해두고 스케줄링
    // 결정에는 아직 안 쓴다 - 라운드로빈은 그대로. Phase 5에서 SAT
    // 플래너가 이 값들로 "period 안에 wcet만큼 실행해서 deadline을
    // 지킬 수 있는가"를 실제로 따진다.
    uint32_t period_ticks;   // 이 태스크가 반복되는 주기
    uint32_t wcet_ticks;     // 한 주기 안에서 실제로 필요한 최대 실행 시간
    uint32_t deadline_ticks; // 주기 시작으로부터 이 시점까지는 끝나야 함 (<= period)
} task_t;

void sched_init(void);

// 새 태스크를 등록하고, entry/user_stack/pml4_phys로 초기 register_t를
// 만들어둔다 (아직 한 번도 안 돈 태스크라도 restore_context로 바로 냉시작
// 가능하게). period/wcet/deadline은 tick 단위 (Phase 2: 저장만, Phase 5:
// SAT 스케줄 가능성 판단에 사용 예정).
void sched_add_task(uint64_t pml4_phys, uint64_t entry, uint64_t user_stack,
                     uint32_t period_ticks, uint32_t wcet_ticks,
                     uint32_t deadline_ticks);

// 등록된 태스크들의 period/wcet/deadline을 로그로 남긴다 (Phase 2 확인용).
void sched_print_tasks(void);

// 타이머 인터럽트(IRQ0)에서 호출한다: 인터럽트당한 시점의 reg를 현재
// 태스크에 저장하고, 다음 태스크로 CR3을 바꿔 restore_context로 넘어간다.
// 아직 sched_start() 전이라 등록된 태스크가 없으면(부팅 초반, sti()가
// 이미 켜진 뒤부터 sched_start() 전까지 타이머가 계속 tick하는 구간) 아무
// 것도 안 하고 그냥 리턴한다 - 그래야 인터럽트당한 커널 초기화 코드로 정상
// 복귀한다. 태스크가 있으면 리턴하지 않는다.
void schedule(register_t *reg);

// 등록된 태스크 중 첫 번째를 시작한다. kmain에서 마지막에 한 번만 호출.
// 리턴하지 않는다.
void sched_start(void) __attribute__((noreturn));

#endif
