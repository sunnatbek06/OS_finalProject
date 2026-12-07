#include "app_internal.h"

static const char *phaseName(Phase phase) {
  static const char *const names[] = {"LAUNCH", "ASCENT", "ORBIT_INSERTION"};
  return names[phase];
}

void logEvent(Phase phase, const char *channel, const char *event,
              unsigned depth, unsigned latency, unsigned deadline) {
  Event row = {xTaskGetTickCount() - app.epoch, phase, channel, event, depth, latency, deadline};
  if (xQueueSend(app.eventQ, &row, 0) != pdTRUE) {
    taskENTER_CRITICAL();
    ++app.droppedEvents;
    taskEXIT_CRITICAL();
  }
}

void monitorQueues(void *arg) {
  (void)arg;
  static const char *const events[] = {"telemetry_depth", "command_depth", "emergency_depth"};
  do {
    Phase phase = currentPhase();
    for (unsigned i = 0; i < CHANNEL_COUNT; ++i)
      logEvent(phase, "monitor", events[i], (unsigned)uxQueueMessagesWaiting(app.queues[i]), 0, 0);
    if (ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(250))) break;
  } while (1);
  taskFinished();
}

void logToCsv(void *arg) {
  (void)arg;
  Event row;
  while (xQueueReceive(app.eventQ, &row, portMAX_DELAY) == pdTRUE && row.channel) {
    if (fprintf(app.output, "%s,%lu,%s,%s,%s,%u,%u,%u\n", app.config.runId,
                (unsigned long)row.tick, phaseName(row.phase), row.channel, row.event,
                row.depth, row.latency, row.deadline) < 0)
      app.outputError = 1;
  }
  if (fflush(app.output) == EOF) app.outputError = 1;
  taskFinished();
}
