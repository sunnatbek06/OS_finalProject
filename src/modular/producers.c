/* Sources own local IDs. Each zero-wait queue send copies a Message;
 * rejected messages are counted and logged before the next relative delay. */
#include "app_internal.h"

static unsigned telemetryPeriod(Phase p) {
  return p == LAUNCH ? 50 : p == ASCENT ? 100 : 40;
}

static unsigned commandPeriod(Phase p) {
  return p == LAUNCH ? 160 : p == ASCENT ? 60 : 100;
}

void produceTelemetry(void *arg) {
  (void)arg;
  unsigned id = 0;
  while(!atomic_load(&app.stopProducers)) {
    Phase p = (Phase)atomic_load(&app.phaseNow);
    Message msg = {xTaskGetTickCount(), ++id, p};
    if(xQueueSend(app.telemetryQ, &msg, 0) == pdTRUE) atomic_fetch_add(&app.sentT, 1);
    else {
      atomic_fetch_add(&app.dropT, 1);
      logEvent(p, "telemetry", "dropped", uxQueueMessagesWaiting(app.telemetryQ), 0, 100);
    }
    vTaskDelay(pdMS_TO_TICKS(telemetryPeriod(p)));
  }
  vTaskDelete(NULL);
}

void produceCommand(void *arg) {
  (void)arg;
  unsigned id = 0;
  while(!atomic_load(&app.stopProducers)) {
    Phase p = (Phase)atomic_load(&app.phaseNow);
    Message msg = {xTaskGetTickCount(), ++id, p};
    if(xQueueSend(app.commandQ, &msg, 0) == pdTRUE) atomic_fetch_add(&app.sentC, 1);
    else {
      atomic_fetch_add(&app.dropC, 1);
      logEvent(p, "command", "dropped", uxQueueMessagesWaiting(app.commandQ), 0, 80);
    }
    vTaskDelay(pdMS_TO_TICKS(commandPeriod(p)));
  }
  vTaskDelete(NULL);
}

void injectEmergency(void *arg) {
  (void)arg;
  unsigned id = 0;
  while(!atomic_load(&app.stopProducers)) {
    vTaskDelay(pdMS_TO_TICKS(app.config.emergencyInterval));
    if(atomic_load(&app.stopProducers)) break;
    Phase p = (Phase)atomic_load(&app.phaseNow);
    Message msg = {xTaskGetTickCount(), ++id, p};
    if(xQueueSend(app.emergencyQ, &msg, 0) == pdTRUE) atomic_fetch_add(&app.sentE, 1);
    else {
      atomic_fetch_add(&app.dropE, 1);
      logEvent(p, "emergency", "dropped", uxQueueMessagesWaiting(app.emergencyQ), 0, 20);
    }
  }
  vTaskDelete(NULL);
}
