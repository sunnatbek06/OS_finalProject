/* Owns the single mission context, resource creation and fatal hooks.
 * Call appRun once, only after successful configuration parsing. */
#include "app_internal.h"

App app = { .phaseNow = ATOMIC_VAR_INIT(LAUNCH) };

void vProjectAssert(const char *file, int line) {
  fprintf(stderr, "ASSERT: %s:%d\n", file, line); abort();
}

void vApplicationStackOverflowHook(TaskHandle_t task, char *name) {
  (void)task; fprintf(stderr, "STACK OVERFLOW: %s\n", name); abort();
}

void vApplicationMallocFailedHook(void) {
  fputs("MALLOC FAILED\n", stderr); abort();
}

void create(TaskFunction_t fn, const char *name, UBaseType_t priority, TaskHandle_t *handle) {
  if(xTaskCreate(fn, name, 2048, NULL, priority, handle) != pdPASS) {
    fprintf(stderr, "Task creation failed: %s\n", name); exit(2);
  }
}

int appRun(void) {
  setvbuf(stdout, NULL, _IOLBF, 0);
  app.telemetryQ = xQueueCreate(app.config.depth, sizeof(Message));
  app.commandQ = xQueueCreate(16, sizeof(Message));
  app.emergencyQ = xQueueCreate(8, sizeof(Message));
  app.eventQ = xQueueCreate(1024, sizeof(Event));
  if(!app.telemetryQ || !app.commandQ || !app.emergencyQ || !app.eventQ) {
    fputs("Queue allocation failed\n", stderr); return 2;
  }
  puts("run_id,tick,phase,channel,event,queue_depth,latency_ticks,deadline_ticks");
  app.epoch = xTaskGetTickCount();
  create(processTelemetry, "TelemetryWorker", 3, &app.telemetryWorkerHandle);
  create(processCommand, "CommandWorker", 2, &app.commandWorkerHandle);
  create(processEmergency, "EmergencyWorker", 5, NULL);
  create(managePhase, "PhaseManager", 4, NULL);
  create(produceTelemetry, "TelemetrySource", 2, NULL);
  create(produceCommand, "GroundSource", 2, NULL);
  create(injectEmergency, "FaultSource", 2, NULL);
  create(monitorQueues, "QueueMonitor", 1, NULL);
  create(logToCsv, "Logger", 1, NULL);
  create(finishMission, "MissionEnd", 6, NULL);
  vTaskStartScheduler();
  fputs("Scheduler returned unexpectedly\n", stderr);
  return 3;
}
