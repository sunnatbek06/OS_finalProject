#include <stdio.h>

#include "FreeRTOS.h"
#include "queue.h"
#include "task.h"

#include "hardware/gpio.h"
#include "hardware/uart.h"
#include "pico/stdio_uart.h"

typedef enum { LAUNCH, ASCENT, ORBIT_INSERTION, PHASE_COUNT } Phase;
typedef enum { TELEMETRY, COMMAND, EMERGENCY, CHANNEL_COUNT } ChannelId;

typedef struct {
    unsigned sequence;
    Phase phase;
    TickType_t queuedAt;
} Message;

typedef struct {
    const char *name;
    const char *action;
    UBaseType_t capacity;
    QueueHandle_t queue;
    TaskHandle_t worker;
} Channel;

typedef struct {
    const char *name;
    UBaseType_t telemetryPriority;
    UBaseType_t commandPriority;
} PhasePolicy;

static const PhasePolicy policy[PHASE_COUNT] = {
    [LAUNCH] = {"launch", 3, 2},
    [ASCENT] = {"ascent", 2, 3},
    [ORBIT_INSERTION] = {"orbit_insertion", 3, 2},
};

static Channel channels[CHANNEL_COUNT] = {
    [TELEMETRY] = {.name = "telemetry", .action = "report_status", .capacity = 16},
    [COMMAND] = {.name = "command", .action = "acknowledge_ping", .capacity = 16},
    [EMERGENCY] = {.name = "emergency", .action = "pulse_led", .capacity = 8},
};

enum { EMERGENCY_PRIORITY = 5, CONTROLLER_PRIORITY = 6, TASK_STACK_WORDS = 512 };

static void enqueue(ChannelId id, Phase phase)
{
    /* Only the controller generates sequence numbers. */
    static unsigned sequence;
    Channel *channel = &channels[id];
    const Message message = {++sequence, phase, xTaskGetTickCount()};

    if (xQueueSend(channel->queue, &message, 0) != pdPASS) {
        printf("drop phase=%s channel=%s seq=%u\n",
               policy[phase].name, channel->name, message.sequence);
    }
}

static void worker(void *context)
{
    const Channel *channel = context;
    Message message;

    for (;;) {
        if (xQueueReceive(channel->queue, &message, portMAX_DELAY) != pdPASS) {
            continue;
        }

        const unsigned delay = (unsigned)(xTaskGetTickCount() - message.queuedAt);
        printf("handle phase=%s channel=%s seq=%u priority=%u wait_ticks=%u action=%s\n",
               policy[message.phase].name, channel->name, message.sequence,
               (unsigned)uxTaskPriorityGet(NULL), delay, channel->action);

        if (channel == &channels[EMERGENCY]) {
            gpio_put(PICO_DEFAULT_LED_PIN, 1);
            vTaskDelay(pdMS_TO_TICKS(150));
            gpio_put(PICO_DEFAULT_LED_PIN, 0);
        }
    }
}

static void enqueueBatch(Phase phase)
{
    /* The controller outranks all workers, so all three queues become ready
       before the controller blocks and the scheduler selects a worker. */
    enqueue(TELEMETRY, phase);
    enqueue(COMMAND, phase);
    enqueue(EMERGENCY, phase);
}

static void applyPhase(Phase phase)
{
    const PhasePolicy *current = &policy[phase];
    vTaskPrioritySet(channels[TELEMETRY].worker, current->telemetryPriority);
    vTaskPrioritySet(channels[COMMAND].worker, current->commandPriority);
    printf("phase=%s telemetry=%u command=%u emergency=%u\n",
           current->name, (unsigned)current->telemetryPriority,
           (unsigned)current->commandPriority, (unsigned)EMERGENCY_PRIORITY);
    enqueueBatch(phase);
}

static void missionController(void *unused)
{
    (void)unused;
    for (Phase phase = LAUNCH; phase < PHASE_COUNT; ++phase) {
        applyPhase(phase);
        vTaskDelay(pdMS_TO_TICKS(1000));
    }

    Phase phase = ORBIT_INSERTION;
    puts("keys: 1 launch, 2 ascent, 3 orbit, b batch, t telemetry, c command, e emergency");
    for (;;) {
        if (uart_is_readable(uart0)) {
            const char key = uart_getc(uart0);
            switch (key) {
                case '1':
                    phase = LAUNCH;
                    applyPhase(phase);
                    break;
                case '2':
                    phase = ASCENT;
                    applyPhase(phase);
                    break;
                case '3':
                    phase = ORBIT_INSERTION;
                    applyPhase(phase);
                    break;
                case 'b':
                    enqueueBatch(phase);
                    break;
                case 't':
                    enqueue(TELEMETRY, phase);
                    break;
                case 'c':
                    enqueue(COMMAND, phase);
                    break;
                case 'e':
                    enqueue(EMERGENCY, phase);
                    break;
                default:
                    break;
            }
        }
        vTaskDelay(pdMS_TO_TICKS(20));
    }
}

static BaseType_t createWorker(ChannelId id, UBaseType_t priority)
{
    Channel *channel = &channels[id];
    channel->queue = xQueueCreate(channel->capacity, sizeof(Message));
    if (channel->queue == NULL) {
        return pdFAIL;
    }
    return xTaskCreate(worker, channel->name, TASK_STACK_WORDS, channel,
                       priority, &channel->worker);
}

int main(void)
{
    stdio_uart_init_full(uart0, 115200, PICO_DEFAULT_UART_TX_PIN, PICO_DEFAULT_UART_RX_PIN);
    gpio_init(PICO_DEFAULT_LED_PIN);
    gpio_set_dir(PICO_DEFAULT_LED_PIN, GPIO_OUT);
    gpio_put(PICO_DEFAULT_LED_PIN, 0);

    if (createWorker(TELEMETRY, policy[LAUNCH].telemetryPriority) != pdPASS ||
        createWorker(COMMAND, policy[LAUNCH].commandPriority) != pdPASS ||
        createWorker(EMERGENCY, EMERGENCY_PRIORITY) != pdPASS ||
        xTaskCreate(missionController, "mission", TASK_STACK_WORDS, NULL,
                    CONTROLLER_PRIORITY, NULL) != pdPASS) {
        panic("Cannot allocate baseline tasks or queues");
    }

    vTaskStartScheduler();
    panic("FreeRTOS scheduler returned");
}
