#ifndef TASK_MANAGER_H
#define TASK_MANAGER_H

#include <stdint.h>
#include "constants.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct Task {
    uint32_t *stack_pointer_start;
    uint32_t stack_size;
    uint32_t *stack_position;
    uint8_t is_running;
    uint8_t is_finished;
} Task;

typedef void (*TaskFunction)(void *);

extern Task tasks[MAX_TASKS];
extern Task *current_task;
extern int current_task_index;

extern uint32_t task_count;
extern volatile uint8_t rtos_running;

void TaskManager_Init(void);

void create_task(
    Task *task,
    uint32_t *stack,
    uint32_t stack_size,
    TaskFunction entry,
    void *argument
);

int RTOS_RegisterTask(
    uint32_t *stack,
    uint32_t stack_size,
    TaskFunction entry,
    void *argument
);

void TaskManager_update(void);
void task_finish(void);

void RTOS_Init(void);
void RTOS_Start(void);
void RTOS_RequestContextSwitch(void);

#ifdef __cplusplus
}
#endif

#endif