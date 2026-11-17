/* Workers own dequeued values until service and completion logging finish.
 * A deadline miss is still processed; counters reconcile independently of CSV. */
#include "app_internal.h"

void processTelemetry(void *arg) {
  (void)arg;
  Message msg;
  while(!atomic_load(&app.stopWorkers) || uxQueueMessagesWaiting(app.telemetryQ)) {
    if(xQueueReceive(app.telemetryQ, &msg, pdMS_TO_TICKS(20)) == pdTRUE) {
      burn(app.config.stress * (msg.phase == ORBIT_INSERTION ? 4u : 2u));
      service(msg.phase == ORBIT_INSERTION ? 2u : 1u);
      unsigned elapsed = (unsigned)(xTaskGetTickCount() - msg.created);
      atomic_fetch_add(&app.doneT, 1);
      logEvent(msg.phase, "telemetry", elapsed > 100 ? "deadline_miss" : "completed",
               uxQueueMessagesWaiting(app.telemetryQ), elapsed, 100);
    }
  }
  vTaskDelete(NULL);
}

void processCommand(void *arg) {
  (void)arg;
  Message msg;
  while(!atomic_load(&app.stopWorkers) || uxQueueMessagesWaiting(app.commandQ)) {
    if(xQueueReceive(app.commandQ, &msg, pdMS_TO_TICKS(20)) == pdTRUE) {
      burn(app.config.stress * 2u);
      service(1u);
      unsigned elapsed = (unsigned)(xTaskGetTickCount() - msg.created);
      atomic_fetch_add(&app.doneC, 1);
      logEvent(msg.phase, "command", elapsed > 80 ? "deadline_miss" : "completed",
               uxQueueMessagesWaiting(app.commandQ), elapsed, 80);
    }
  }
  vTaskDelete(NULL);
}

void processEmergency(void *arg) {
  (void)arg;
  Message msg;
  while(!atomic_load(&app.stopWorkers) || uxQueueMessagesWaiting(app.emergencyQ)) {
    if(xQueueReceive(app.emergencyQ, &msg, pdMS_TO_TICKS(20)) == pdTRUE) {
      unsigned elapsed = (unsigned)(xTaskGetTickCount() - msg.created);
      atomic_fetch_add(&app.doneE, 1);
      logEvent(msg.phase, "emergency", elapsed > 20 ? "deadline_miss" : "handled",
               uxQueueMessagesWaiting(app.emergencyQ), elapsed, 20);
    }
  }
  vTaskDelete(NULL);
}
