/* All application CSV rows pass through a copied Event queue. String
 * pointers must refer to static literals; publication never blocks a producer. */
#include "app_internal.h"

static const char *phaseName(Phase p) {
  return p == LAUNCH ? "LAUNCH" : p == ASCENT ? "ASCENT" : "ORBIT_INSERTION";
}

void logEvent(Phase p, const char *channel, const char *event,
                     unsigned qdepth, unsigned latency, unsigned deadline) {
  Event e = {xTaskGetTickCount() - app.epoch, p, channel, event, qdepth, latency, deadline};
  if(xQueueSend(app.eventQ, &e, 0) != pdTRUE) atomic_fetch_add(&app.dropLog, 1);
}

void monitorQueues(void *arg) {
  (void)arg;
  while(!atomic_load(&app.stopWorkers)) {
    Phase p = (Phase)atomic_load(&app.phaseNow);
    logEvent(p, "monitor", "telemetry_depth", uxQueueMessagesWaiting(app.telemetryQ), 0, 0);
    logEvent(p, "monitor", "command_depth", uxQueueMessagesWaiting(app.commandQ), 0, 0);
    logEvent(p, "monitor", "emergency_depth", uxQueueMessagesWaiting(app.emergencyQ), 0, 0);
    vTaskDelay(pdMS_TO_TICKS(250));
  }
  vTaskDelete(NULL);
}

void logToCsv(void *arg) {
  (void)arg;
  Event e;
  while(!atomic_load(&app.stopLogger) || uxQueueMessagesWaiting(app.eventQ)) {
    if(xQueueReceive(app.eventQ, &e, pdMS_TO_TICKS(20)) == pdTRUE)
      printf("%s,%lu,%s,%s,%s,%u,%u,%u\n", app.config.runId, (unsigned long)e.tick,
             phaseName(e.phase), e.channel, e.event, e.depth, e.latency, e.deadline);
  }
  fflush(stdout);
  vTaskDelete(NULL);
}
