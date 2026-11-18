#include <cpu_frequency.h>
#include "task_manager.h"
#include <stddef.h>

#define INITIAL_XPSR 0x01000000U

#define SCB_SHPR3  (*(volatile uint32_t *)0xE000ED20U)
#define SCB_ICSR   (*(volatile uint32_t *)0xE000ED04U)

#define PENDSV_PRIORITY_LOWEST 0xFF000000U
#define PENDSV_SET             (1U << 28)





Task tasks[MAX_TASKS];
uint32_t task_count = 0;

Task *current_task = NULL;
int current_task_index = -1;


volatile uint8_t rtos_running = 0;






void task_return_error(void)
{
    task_finish();
}





void TaskManager_Init(void)
{
    for (int i = 0; i < MAX_TASKS; i++)
    {
        tasks[i].stack_pointer_start = NULL;
        tasks[i].stack_size = 0;
        tasks[i].stack_position = NULL;
        tasks[i].is_running = 0;
        tasks[i].is_finished = 1;
    }

    current_task = NULL;
    current_task_index = -1;
}

void create_task(
    Task *task,
    uint32_t *stack,
    uint32_t stack_size,
    TaskFunction entry,
    void *argument
)
{
    if (task == NULL || stack == NULL || entry == NULL)
        return;

    if (stack_size < 17U)
        return;

    uint32_t *sp = stack + stack_size;

    sp = (uint32_t *)((uintptr_t)sp & ~(uintptr_t)0x7U);

    if (sp < stack + 16U)
        return;

    task->stack_pointer_start = stack;
    task->stack_size = stack_size;

    *(--sp) = INITIAL_XPSR;
    *(--sp) = (uint32_t)(uintptr_t)entry;
    *(--sp) = (uint32_t)(uintptr_t)task_return_error;
    *(--sp) = 0x12121212U;
    *(--sp) = 0x03030303U;
    *(--sp) = 0x02020202U;
    *(--sp) = 0x01010101U;
    *(--sp) = (uint32_t)(uintptr_t)argument;

    *(--sp) = 0x11111111U;
    *(--sp) = 0x10101010U;
    *(--sp) = 0x09090909U;
    *(--sp) = 0x08080808U;
    *(--sp) = 0x07070707U;
    *(--sp) = 0x06060606U;
    *(--sp) = 0x05050505U;
    *(--sp) = 0x04040404U;

    task->stack_position = sp;
    task->is_running = 0;
    task->is_finished = 0;
}


int RTOS_RegisterTask(
    uint32_t *stack,
    uint32_t stack_size,
    TaskFunction entry,
    void *argument
)
{
    if (task_count >= MAX_TASKS)
        return 0;

    if (stack == NULL || entry == NULL || stack_size < 17U)
        return 0;

    Task *task = &tasks[task_count];

    task->stack_position = NULL;

    create_task(
        task,
        stack,
        stack_size,
        entry,
        argument
    );

    if (task->stack_position == NULL)
        return 0;

    task_count++;

    return 1;
}



void TaskManager_update(void){
    // this uses a round-robin scheduling


    if (current_task != NULL)
        current_task->is_running = 0;

    if (task_count == 0)
    {
        current_task = NULL;
        current_task_index = -1;
        return;
    }

    for (uint32_t i = 0; i < task_count; i++)
    {
        current_task_index++;

        if (current_task_index >= (int)task_count)
            current_task_index = 0;

        Task *next_task = &tasks[current_task_index];

        if (next_task->stack_position != NULL &&
            !next_task->is_finished)
        {
            current_task = next_task;
            current_task->is_running = 1;
            return;
        }
    }

    current_task = NULL;
}



void task_finish(void)
{
    if (current_task != NULL)
    {
        current_task->is_finished = 1;
        current_task->is_running = 0;
    }

    SCB_ICSR = PENDSV_SET;

    while (1)
    {
        __asm volatile ("wfi");
    }
}



void RTOS_RequestContextSwitch(void){
    if (rtos_running){
        SCB->ICSR = SCB_ICSR_PENDSVSET_Msk; // triggere the pendsv
    }
}


void RTOS_Init(void)
{
    rtos_running = 0;

    NVIC_SetPriority(SysTick_IRQn, 15U);
    NVIC_SetPriority(PendSV_IRQn, 15U);
}

void RTOS_Start(void)
{
    TaskManager_update();

    if (current_task == NULL)
        return;

    __asm volatile (
        "svc 0"
        ::: "memory"
    );

    while (1)
    {
        __asm volatile ("wfi");
    }
}