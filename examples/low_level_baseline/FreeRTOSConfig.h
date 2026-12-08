#ifndef SPACECRAFT_BASELINE_FREERTOS_CONFIG_H
#define SPACECRAFT_BASELINE_FREERTOS_CONFIG_H

#include "pico/platform.h"

#define configNUMBER_OF_CORES 1
#define configUSE_PREEMPTION 1
#define configCPU_CLOCK_HZ 125000000UL
#define configTICK_RATE_HZ 1000
#define configMAX_PRIORITIES 7
#define configMINIMAL_STACK_SIZE 256
#define configMAX_TASK_NAME_LEN 16
#define configTICK_TYPE_WIDTH_IN_BITS TICK_TYPE_WIDTH_32_BITS
#define configIDLE_SHOULD_YIELD 1
#define configUSE_IDLE_HOOK 0
#define configUSE_TICK_HOOK 0

#define configSUPPORT_DYNAMIC_ALLOCATION 1
#define configTOTAL_HEAP_SIZE (24 * 1024)

/* The Pico SDK synchronization adapter uses deferred callbacks. */
#define configUSE_TIMERS 1
#define configTIMER_TASK_PRIORITY 1
#define configTIMER_QUEUE_LENGTH 8
#define configTIMER_TASK_STACK_DEPTH 256
#define INCLUDE_xTimerPendFunctionCall 1

#define INCLUDE_vTaskDelay 1
#define INCLUDE_vTaskSuspend 1
#define INCLUDE_vTaskPrioritySet 1
#define INCLUDE_uxTaskPriorityGet 1

#define configASSERT(condition) ((condition) ? (void)0 : panic("FreeRTOS assertion at %s:%d", __FILE__, __LINE__))

#endif
