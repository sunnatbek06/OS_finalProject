#include "app_internal.h"

static void setPolicy(Phase phase) {
  UBaseType_t telemetry = 3, command = 2;
  if (app.config.policy == DYNAMIC && phase == ASCENT) {
    telemetry = 2;
    command = 3;
  } else if (app.config.policy == EQUAL) {
    telemetry = 2;
    command = 2;
  } else if (app.config.policy == INVERTED) {
    telemetry = 1;
    command = 4;
  }
  vTaskPrioritySet(app.workers[TELEMETRY], telemetry);
  vTaskPrioritySet(app.workers[COMMAND], command);
  logEvent(phase, "phase", "priority_update", 0, (unsigned)telemetry, (unsigned)command);
}

void managePhase(void *arg) {
  (void)arg;
  Phase previous = LAUNCH;
  unsigned third = app.config.duration * 1000u / 3u;
  setPolicy(LAUNCH);
  while (!ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(10))) {
    TickType_t elapsed = xTaskGetTickCount() - app.epoch;
    Phase phase = elapsed >= pdMS_TO_TICKS(third * 2u) ? ORBIT_INSERTION :
                  elapsed >= pdMS_TO_TICKS(third) ? ASCENT : LAUNCH;
    if (phase != previous) {
      taskENTER_CRITICAL();
      app.phase = phase;
      taskEXIT_CRITICAL();
      previous = phase;
      logEvent(phase, "phase", "transition", 0, 0, 0);
      setPolicy(phase);
    }
  }
  taskFinished();
}

static void awaitTasks(unsigned count) {
  for (unsigned i = 0; i < count; ++i)
    ulTaskNotifyTake(pdFALSE, portMAX_DELAY);
}

void finishMission(void *arg) {
  (void)arg;
  vTaskDelay(pdMS_TO_TICKS(app.config.duration * 1000u));

  for (unsigned i = 0; i < SOURCE_COUNT; ++i)
    xTaskNotifyGive(app.sources[i]);
  awaitTasks(SOURCE_COUNT);

  const Message stop = {.stop = 1};
  for (unsigned i = 0; i < CHANNEL_COUNT; ++i)
    xQueueSend(app.queues[i], &stop, portMAX_DELAY);
  awaitTasks(CHANNEL_COUNT);

  const Event completed = {xTaskGetTickCount() - app.epoch, app.phase, "mission", "finished", 0, 0, 0};
  const Event endOfLog = {0};
  xQueueSend(app.eventQ, &completed, portMAX_DELAY);
  xQueueSend(app.eventQ, &endOfLog, portMAX_DELAY);
  awaitTasks(1);

  static const char *const suffixes[] = {"tel", "cmd", "emg"};
  unsigned remaining[CHANNEL_COUNT];
  int failed = app.outputError || app.droppedEvents;
  fputs("COUNTS", stderr);
  for (unsigned i = 0; i < CHANNEL_COUNT; ++i) {
    const char *suffix = suffixes[i];
    ChannelCounts counts = app.counts[i];
    remaining[i] = (unsigned)uxQueueMessagesWaiting(app.queues[i]);
    fprintf(stderr, " sent_%s=%u processed_%s=%u dropped_%s=%u",
            suffix, counts.sent, suffix, counts.processed, suffix, counts.dropped);
    if (counts.sent != counts.processed || remaining[i]) failed = 1;
  }
  unsigned unread = (unsigned)uxQueueMessagesWaiting(app.eventQ);
  fprintf(stderr, " dropped_log=%u remaining=%u/%u/%u/%u\n", app.droppedEvents,
          remaining[TELEMETRY], remaining[COMMAND], remaining[EMERGENCY], unread);
  if (app.outputError) fputs("Event output failed\n", stderr);
  if (fflush(stderr) == EOF) failed = 1;
  /* Tasks and trace output have finished; the host process owns the port threads. */
  _Exit(failed || unread ? 3 : 0);
}
