#include "app_internal.h"

static void process(unsigned channel, const char *name, unsigned deadline, const char *success) {
  QueueHandle_t queue = app.queues[channel];
  Message message;
  while (xQueueReceive(queue, &message, portMAX_DELAY) == pdTRUE && !message.stop) {
    if (channel == TELEMETRY) {
      burn(app.config.stress * (message.phase == ORBIT_INSERTION ? 4u : 2u));
      service(message.phase == ORBIT_INSERTION ? 2u : 1u);
    } else if (channel == COMMAND) {
      burn(app.config.stress * 2u);
      service(1);
    }
    unsigned elapsed = (unsigned)(xTaskGetTickCount() - message.created);
    ++app.counts[channel].processed;
    logEvent(message.phase, name, elapsed > deadline ? "deadline_miss" : success,
             (unsigned)uxQueueMessagesWaiting(queue), elapsed, deadline);
  }
  taskFinished();
}

void processTelemetry(void *arg) {
  (void)arg;
  process(TELEMETRY, "telemetry", 100, "completed");
}

void processCommand(void *arg) {
  (void)arg;
  process(COMMAND, "command", 80, "completed");
}

void processEmergency(void *arg) {
  (void)arg;
  process(EMERGENCY, "emergency", 20, "handled");
}
