#include "sched.h"
#include "arch/usermode.h"
#include "mem/paging.h"
#include <string.h>

// interupt.asm: 저장된 register_t*를 스택인 것처럼 여기고 pop+iretq한다.
// 냉시작/재개 구분 없이 이 함수 하나로 통일한다.
extern void restore_context(register_t *ctx) __attribute__((noreturn));

static task_t tasks[MAX_TASKS];
static int task_count = 0;
static int current = 0;

// 정적 스케줄 테이블: 인덱스=tick%SCHEDULE_TABLE_LEN, 값=그 슬롯에 돌아야
// 할 task_id. 지금(Phase 3)은 손으로 짠 값 - task0(period=200)이 task1
// (period=300)보다 더 자주 돌아야 하므로 실행 빈도 비율(3:2, 주기의
// 역수 비율 300:200)을 그대로 슬롯 배분에 반영했다. Phase 5에서 이
// 배열을 SAT 플래너가 실제로 계산한 값으로 채우게 된다 - 디스패치
// 쪽(schedule())은 안 바뀜.
#define SCHEDULE_TABLE_LEN 5
static const uint8_t schedule_table[SCHEDULE_TABLE_LEN] = {0, 0, 0, 1, 1};

void sched_init(void)
{
    // sched_add_task() 호출 순간부터 task_count>0이 되어 schedule()이 진짜
    // 전환을 시도한다 - 그 시점부터 sched_start()가 첫 태스크로 iretq할
    // 때까지 타이머가 끼어들면, "아직 어느 태스크도 안 도는 kmain 자신의
    // 커널 컨텍스트"를 태스크 상태인 것처럼 tasks[0]에 저장해버린다. 이
    // 구간 내내 인터럽트를 꺼서 막는다 (다시 켜지는 건 sched_start()의
    // restore_context가 iretq로 태스크의 저장된 rflags를 복원할 때 뿐).
    cli();
    task_count = 0;
    current = 0;
}

void sched_add_task(uint64_t pml4_phys, uint64_t entry, uint64_t user_stack,
                     uint32_t period_ticks, uint32_t wcet_ticks,
                     uint32_t deadline_ticks)
{
    task_t *t = &tasks[task_count++];
    memset(&t->ctx, 0, sizeof(register_t));
    t->ctx.ds = USER_DATA_SEL;
    t->ctx.rip = entry;
    t->ctx.cs = USER_CODE_SEL;
    t->ctx.rflags = 0x202; // IF=1, 예약된 비트1
    t->ctx.rsp = user_stack;
    t->ctx.ss = USER_DATA_SEL;
    t->pml4_phys = pml4_phys;
    t->state = TASK_READY;
    t->period_ticks = period_ticks;
    t->wcet_ticks = wcet_ticks;
    t->deadline_ticks = deadline_ticks;
}

void sched_print_tasks(void)
{
    for (int i = 0; i < task_count; i++) {
        printf("task%d: period=%d wcet=%d deadline=%d (ticks)\n", i,
               (int)tasks[i].period_ticks, (int)tasks[i].wcet_ticks,
               (int)tasks[i].deadline_ticks);
    }
}

void schedule(register_t *reg)
{
    if (task_count == 0) {
        // sti()는 init_paging()에서 이미 켜지지만 sched_start()는 kmain
        // 끝에서야 호출되므로, 그 사이의 타이머 tick은 아직 전환할 태스크가
        // 없다 - task_count로 나누면(모듈로) 0-division이 나므로 여기서
        // 막는다.
        return;
    }

    tasks[current].ctx = *reg;
    tasks[current].state = TASK_READY;

    // tick마다 로그를 남기면 시리얼이 넘치므로, 대략 1초(PIT 1000Hz)에
    // 한 번만 남겨서 전환이 계속 반복되고 있는지만 확인한다.
    static uint32_t tick = 0;
    // 라운드로빈((current+1)%task_count) 대신 정적 스케줄 테이블에서
    // 이번 슬롯에 돌아야 할 task_id를 그대로 읽는다. 같은 태스크가
    // 연속 슬롯을 차지하면(next==current) paging_flush+restore_context가
    // 그냥 같은 곳으로 돌아가는 셈이라 문제 없다.
    int next = schedule_table[++tick % SCHEDULE_TABLE_LEN];
    if (tick % 1000 == 0) {
        printf("sched: switch task%d -> task%d (tick=%d)\n", current, next,
               (int)tick);
    }

    current = next;
    tasks[current].state = TASK_RUNNING;

    paging_flush(tasks[current].pml4_phys);
    // restore_context는 rsp를 tasks[current].ctx 안으로 재지정한 뒤
    // pop+iretq한다 - iretq 전에 인터럽트가 또 끼어들면 그 하드웨어 프레임이
    // 바로 이 ctx 메모리 위에 덮어써진다. cli()로 그 창구를 막는다 (iretq가
    // ctx.rflags에 저장된 IF 값을 그대로 복원하므로 대상 태스크에서는
    // 정상적으로 다시 켜짐).
    cli();
    restore_context(&tasks[current].ctx);
}

void sched_start(void)
{
    current = 0;
    tasks[current].state = TASK_RUNNING;
    paging_flush(tasks[current].pml4_phys);
    // kmain에서 직접 호출되므로(인터럽트 게이트 안이 아님) IF가 이미 켜져
    // 있다 - schedule()과 동일한 이유로 cli() 필요.
    cli();
    restore_context(&tasks[current].ctx);
}
