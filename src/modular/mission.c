/* Phase/policy control and bounded host-only shutdown. Grace periods are
 * not task joins: validate accepted/completed counts after every mission. */
#include "app_internal.h"

static void setPolicy(Phase p) {
  UBaseType_t t = 3, c = 2;
  if(app.config.policy == DYNAMIC && p == ASCENT) { t = 2; c = 3; }
  else if(app.config.policy == EQUAL) { t = 2; c = 2; }
  else if(app.config.policy == INVERTED) { t = 1; c = 4; }
  vTaskPrioritySet(app.telemetryWorkerHandle, t);
  vTaskPrioritySet(app.commandWorkerHandle, c);
  logEvent(p, "phase", "priority_update", 0, (unsigned)t, (unsigned)c);
}

void managePhase(void *arg) {
  (void)arg;
  Phase old = LAUNCH;
  setPolicy(old);
  while(!atomic_load(&app.stopProducers)) {
    TickType_t elapsed = xTaskGetTickCount() - app.epoch;
    unsigned third = app.config.duration * 1000u / 3u;
    Phase p = elapsed >= pdMS_TO_TICKS(third * 2u) ? ORBIT_INSERTION :
              elapsed >= pdMS_TO_TICKS(third) ? ASCENT : LAUNCH;
    if(p != old) {
      atomic_store(&app.phaseNow, p);
      old = p;
      logEvent(p, "phase", "transition", 0, 0, 0);
      setPolicy(p);
    }
    vTaskDelay(pdMS_TO_TICKS(10));
  }
  vTaskDelete(NULL);
}

void finishMission(void *arg) {
  (void)arg;
  vTaskDelay(pdMS_TO_TICKS(app.config.duration * 1000u));
  atomic_store(&app.stopProducers, 1);
  /* Give sources one complete wakeup cycle, including emergency producer. */
  vTaskDelay(pdMS_TO_TICKS(app.config.emergencyInterval + 100u));
  TickType_t cutoff = xTaskGetTickCount() + pdMS_TO_TICKS(1500);
  while((uxQueueMessagesWaiting(app.telemetryQ) || uxQueueMessagesWaiting(app.commandQ) ||
         uxQueueMessagesWaiting(app.emergencyQ)) && xTaskGetTickCount() < cutoff)
    vTaskDelay(pdMS_TO_TICKS(20));
  atomic_store(&app.stopWorkers, 1);
  vTaskDelay(pdMS_TO_TICKS(200));
  logEvent((Phase)atomic_load(&app.phaseNow), "mission", "finished", 0, 0, 0);
  cutoff = xTaskGetTickCount() + pdMS_TO_TICKS(2000);
  while(uxQueueMessagesWaiting(app.eventQ) && xTaskGetTickCount() < cutoff)
    vTaskDelay(pdMS_TO_TICKS(20));
  atomic_store(&app.stopLogger, 1);
  vTaskDelay(pdMS_TO_TICKS(100));
  fprintf(stderr, "COUNTS sent_tel=%u processed_tel=%u dropped_tel=%u sent_cmd=%u processed_cmd=%u dropped_cmd=%u sent_emg=%u processed_emg=%u dropped_emg=%u dropped_log=%u remaining=%u/%u/%u/%u\n",
          atomic_load(&app.sentT), atomic_load(&app.doneT), atomic_load(&app.dropT),
          atomic_load(&app.sentC), atomic_load(&app.doneC), atomic_load(&app.dropC),
          atomic_load(&app.sentE), atomic_load(&app.doneE), atomic_load(&app.dropE),
          atomic_load(&app.dropLog), (unsigned)uxQueueMessagesWaiting(app.telemetryQ),
          (unsigned)uxQueueMessagesWaiting(app.commandQ), (unsigned)uxQueueMessagesWaiting(app.emergencyQ),
          (unsigned)uxQueueMessagesWaiting(app.eventQ));
  fflush(stderr);
  /* POSIX-only process termination: not a hardware-safe shutdown strategy. */
  exit(0);
}
