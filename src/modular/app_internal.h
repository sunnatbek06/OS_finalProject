#ifndef SPACECRAFT_APP_INTERNAL_H
#define SPACECRAFT_APP_INTERNAL_H
#include "config.h"
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdatomic.h>
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"

typedef enum { LAUNCH, ASCENT, ORBIT_INSERTION } Phase;
/* Queues copy these records by value. Event strings are static literals. */
typedef struct { TickType_t created; unsigned id; Phase phase; } Message;
typedef struct {
  TickType_t tick;
  Phase phase;
  const char *channel, *event;
  unsigned depth, latency, deadline;
} Event;
/* One process-wide mission. Handles/config/epoch are initialized before tasks
 * run. Mutable cross-task values are atomic; FreeRTOS owns queue locking. */
typedef struct {
  AppConfig config;
  QueueHandle_t telemetryQ, commandQ, emergencyQ, eventQ;
  TaskHandle_t telemetryWorkerHandle, commandWorkerHandle;
  atomic_int phaseNow, stopProducers, stopWorkers, stopLogger;
  atomic_uint sentT, sentC, sentE, doneT, doneC, doneE;
  atomic_uint dropT, dropC, dropE, dropLog;
  TickType_t epoch;
} App;
extern App app;

void logEvent(Phase p, const char *channel, const char *event,
                     unsigned qdepth, unsigned latency, unsigned deadline);
void burn(unsigned units);
void service(unsigned multiplier);
void produceTelemetry(void *arg);
void produceCommand(void *arg);
void injectEmergency(void *arg);
void processTelemetry(void *arg);
void processCommand(void *arg);
void processEmergency(void *arg);
void managePhase(void *arg);
void monitorQueues(void *arg);
void logToCsv(void *arg);
void finishMission(void *arg);
void create(TaskFunction_t fn, const char *name, UBaseType_t priority, TaskHandle_t *handle);
int appRun(void);
#endif
