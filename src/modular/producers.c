#include "app_internal.h"

static void enqueue(unsigned channel, Phase phase, const char *name, unsigned deadline) {
  Message message = {.created = xTaskGetTickCount(), .phase = phase};
  QueueHandle_t queue = app.queues[channel];
  if (xQueueSend(queue, &message, 0) == pdTRUE) {
    ++app.counts[channel].sent;
  } else {
    ++app.counts[channel].dropped;
    logEvent(phase, name, "dropped", (unsigned)uxQueueMessagesWaiting(queue), 0, deadline);
  }
}

void produceTelemetry(void *arg) {
  (void)arg;
  static const unsigned periods[] = {50, 100, 40};
  do {
    Phase phase = currentPhase();
    enqueue(TELEMETRY, phase, "telemetry", 100);
    if (ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(periods[phase]))) break;
  } while (1);
  taskFinished();
}

void produceCommand(void *arg) {
  (void)arg;
  static const unsigned periods[] = {160, 60, 100};
  do {
    Phase phase = currentPhase();
    enqueue(COMMAND, phase, "command", 80);
    if (ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(periods[phase]))) break;
  } while (1);
  taskFinished();
}

void injectEmergency(void *arg) {
  (void)arg;
  while (!ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(app.config.emergencyInterval)))
    enqueue(EMERGENCY, currentPhase(), "emergency", 20);
  taskFinished();
}
