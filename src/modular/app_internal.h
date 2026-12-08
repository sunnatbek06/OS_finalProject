#ifndef SPACECRAFT_APP_INTERNAL_H
#define SPACECRAFT_APP_INTERNAL_H

#include "config.h"
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"

typedef enum { LAUNCH, ASCENT, ORBIT_INSERTION } Phase;
enum { TELEMETRY, COMMAND, EMERGENCY, CHANNEL_COUNT };
enum { TELEMETRY_SOURCE, COMMAND_SOURCE, FAULT_SOURCE, PHASE_MANAGER, MONITOR, SOURCE_COUNT };

typedef struct {
  TickType_t created;
  Phase phase;
  int stop;
} Message;

typedef struct {
  TickType_t tick;
  Phase phase;
  const char *channel, *event;
  unsigned depth, latency, deadline;
} Event;

typedef struct {
  unsigned sent, processed, dropped;
} ChannelCounts;

typedef struct {
  AppConfig config;
  FILE *output;
  QueueHandle_t queues[CHANNEL_COUNT], eventQ;
  TaskHandle_t workers[CHANNEL_COUNT], sources[SOURCE_COUNT], mission;
  ChannelCounts counts[CHANNEL_COUNT];
  Phase phase;
  unsigned droppedEvents;
  int outputError;
  TickType_t epoch;
} App;

extern App app;

Phase currentPhase(void);
void logEvent(Phase phase, const char *channel, const char *event,
              unsigned depth, unsigned latency, unsigned deadline);
void taskFinished(void);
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
int appRun(void);
#endif
