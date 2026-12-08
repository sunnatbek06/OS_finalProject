#include "app_internal.h"

#ifdef _WIN32
#include <io.h>
#endif

App app;

void vProjectAssert(const char *file, int line) {
  fprintf(stderr, "ASSERT: %s:%d\n", file, line);
  abort();
}

void vApplicationStackOverflowHook(TaskHandle_t task, char *name) {
  (void)task;
  fprintf(stderr, "STACK OVERFLOW: %s\n", name);
  abort();
}

void vApplicationMallocFailedHook(void) {
  fputs("MALLOC FAILED\n", stderr);
  abort();
}

static void create(TaskFunction_t function, const char *name, UBaseType_t priority,
                   TaskHandle_t *handle) {
  if (xTaskCreate(function, name, 4096, NULL, priority, handle) != pdPASS) {
    fprintf(stderr, "Task creation failed: %s\n", name);
    exit(2);
  }
}

static FILE *openEvents(void) {
#ifdef _WIN32
  /* The Windows port writes startup diagnostics to stdout. Keep CSV separate. */
  int output = _dup(_fileno(stdout));
  if (output < 0) return NULL;
  if (_dup2(_fileno(stderr), _fileno(stdout)) < 0) {
    _close(output);
    return NULL;
  }
  if (app.config.eventsPath) {
    _close(output);
    return fopen(app.config.eventsPath, "w");
  }
  FILE *stream = _fdopen(output, "w");
  if (!stream) _close(output);
  return stream;
#else
  return app.config.eventsPath ? fopen(app.config.eventsPath, "w") : stdout;
#endif
}

int appRun(void) {
  app.output = openEvents();
  if (!app.output) {
    perror("Cannot open event output");
    return 2;
  }
  if (fputs("run_id,tick,phase,channel,event,queue_depth,latency_ticks,deadline_ticks\n",
            app.output) == EOF || fflush(app.output) == EOF) {
    perror("Cannot write event header");
    return 2;
  }
  app.queues[TELEMETRY] = xQueueCreate(app.config.depth, sizeof(Message));
  app.queues[COMMAND] = xQueueCreate(16, sizeof(Message));
  app.queues[EMERGENCY] = xQueueCreate(8, sizeof(Message));
  app.eventQ = xQueueCreate(1024, sizeof(Event));
  if (!app.queues[TELEMETRY] || !app.queues[COMMAND] || !app.queues[EMERGENCY] || !app.eventQ) {
    fputs("Queue allocation failed\n", stderr);
    return 2;
  }

  app.epoch = xTaskGetTickCount();
  create(processTelemetry, "TelemetryWorker", 3, &app.workers[TELEMETRY]);
  create(processCommand, "CommandWorker", 2, &app.workers[COMMAND]);
  create(processEmergency, "EmergencyWorker", 5, &app.workers[EMERGENCY]);
  create(managePhase, "PhaseManager", 4, &app.sources[PHASE_MANAGER]);
  create(produceTelemetry, "TelemetrySource", 2, &app.sources[TELEMETRY_SOURCE]);
  create(produceCommand, "GroundSource", 2, &app.sources[COMMAND_SOURCE]);
  create(injectEmergency, "FaultSource", 2, &app.sources[FAULT_SOURCE]);
  create(monitorQueues, "QueueMonitor", 1, &app.sources[MONITOR]);
  create(logToCsv, "Logger", 1, NULL);
  create(finishMission, "MissionEnd", 7, &app.mission);
  vTaskStartScheduler();
  fflush(stdout);
  fputs("Scheduler returned unexpectedly\n", stderr);
  return 3;
}

Phase currentPhase(void) {
  taskENTER_CRITICAL();
  Phase phase = app.phase;
  taskEXIT_CRITICAL();
  return phase;
}

void taskFinished(void) {
  xTaskNotifyGive(app.mission);
  vTaskDelete(NULL);
}
