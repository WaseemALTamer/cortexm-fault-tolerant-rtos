// tests the time speed of urat and if it can keep up with the time quantum









#include <cpu_frequency.h>
#include <stm32f411xe.h>
#include <gpio.h>
#include <uart.h>

#include <tick_controller.h>
#include "task_manager.h"

#include <stdio.h>
#include <stdint.h>

#include "main.h"

UART_Handle uart2;

#define TASK_STACK_SIZE 256U
#define BUFFER_SIZE     2000U

// Task stacks
uint32_t task1_stack[TASK_STACK_SIZE];
uint32_t task2_stack[TASK_STACK_SIZE];
uint32_t task3_stack[TASK_STACK_SIZE];

// Shared buffer
char shared_buffer[BUFFER_SIZE + 1] = {0};

volatile uint32_t buffer_index = 0;
volatile uint8_t buffer_full = 0;



void Task1(void *argument)
{
    while (1)
    {
        if (buffer_full)
        {
            // Buffer is full: continuously print it
            UART_Println(&uart2, shared_buffer);
        }
        else
        {
            __disable_irq();

            if (buffer_index < BUFFER_SIZE)
            {
                shared_buffer[buffer_index++] = '1';

                if (buffer_index == BUFFER_SIZE)
                {
                    shared_buffer[BUFFER_SIZE] = '\0';
                    buffer_full = 1;
                }

                UART_Println(&uart2, "1");
            }

            __enable_irq();
        }
    }
}


void Task2(void *argument)
{
    while (1)
    {
        if (buffer_full)
        {
            // Buffer full: Task2 does nothing
            while (1)
            {
                // Idle forever
            }
        }

        __disable_irq();

        if (buffer_index < BUFFER_SIZE)
        {
            shared_buffer[buffer_index++] = '2';

            if (buffer_index == BUFFER_SIZE)
            {
                shared_buffer[BUFFER_SIZE] = '\0';
                buffer_full = 1;
            }
            UART_Println(&uart2, "2");
        }

        __enable_irq();
    }
}

void Task3(void *argument)
{
    while (1)
    {
        TickController_delay_us(1000000);

        GPIO_Toggle(GPIOA, 5);
    }
}


void init(void)
{
    UART_Init(&uart2,
              USART2,
              115200,
              CPU_Frequency_GetAPB1(),
              GPIOA, 2,
              GPIOA, 3,
              7);

    UART_Println(&uart2, "STM32 UART ready!");

    GPIO_Init(GPIOA, 5, GPIO_MODE_OUTPUT, GPIO_LOW);

    TaskManager_Init();
    RTOS_Init();

    RTOS_RegisterTask(task1_stack,
                      TASK_STACK_SIZE,
                      Task1,
                      NULL);

    RTOS_RegisterTask(task2_stack,
                      TASK_STACK_SIZE,
                      Task2,
                      NULL);

    RTOS_RegisterTask(task3_stack,
                      TASK_STACK_SIZE,
                      Task3,
                      NULL);

    RTOS_Start();
}



void loop(void)
{
    TickController_delay_us(1000000);

    GPIO_Toggle(GPIOA, 5);
}
