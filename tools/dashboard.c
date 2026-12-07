#include "tools.h"
#include <errno.h>
#include <string.h>

static void pageHeader(FILE *file) {
  fputs(
    "<!doctype html><html lang='en'><head><meta charset='utf-8'>"
    "<meta name='viewport' content='width=device-width, initial-scale=1'>"
    "<title>Spacecraft Communications | Mission Simulator</title>"
    "<style>"
    ":root{color-scheme:dark;--bg:#081321;--card:#101f31;--line:#263b50;--ink:#eef5fb;"
    "--muted:#a8bbcd;--blue:#7ed9ff;--green:#75ebba;--amber:#ffce88}"
    "*{box-sizing:border-box}html{scroll-behavior:smooth}body{margin:0;color:var(--ink);"
    "background:radial-gradient(ellipse at 82% 0,#19364c 0,transparent 50%),var(--bg);"
    "font:16px/1.55 system-ui,sans-serif}main{max-width:1200px;margin:auto;padding:46px 42px}"
    "header{border-bottom:1px solid var(--line);padding-bottom:24px;margin-bottom:24px}"
    "nav{display:flex;gap:22px;flex-wrap:wrap;margin:0 0 26px}a{color:var(--blue);text-underline-offset:4px}"
    "h1{font-size:clamp(2rem,6vw,4rem);line-height:1.02;max-width:860px;margin:14px 0;letter-spacing:-.035em}"
    "h2{font-size:clamp(1.35rem,4vw,2rem);margin:0 0 12px;letter-spacing:-.02em}"
    "h3{margin:0 0 5px;font-size:1.26rem}p{margin:0 0 14px;color:var(--muted)}"
    ".status{color:var(--green);font-weight:700}.grid{display:grid;grid-template-columns:1fr 1fr;gap:16px}"
    "section{margin-bottom:28px}.card{padding:20px;background:var(--card);border:1px solid var(--line);"
    "border-radius:14px;min-width:0}.timeline{display:flex;gap:3px;margin:14px 0 10px}"
    ".segment{background:#193b51;padding:7px 8px;border-radius:4px;min-width:0;overflow-wrap:anywhere}"
    ".segment:nth-child(2){background:#224d50}.segment:nth-child(3){background:#293c62}"
    ".segment b,.segment span{display:block;font-size:.77rem}.segment span{color:var(--muted)}"
    ".score{margin:12px 0 8px;font-size:1.5rem;font-weight:740;line-height:1.25;color:var(--ink)}"
    ".score small{font-weight:500;font-size:.82rem;color:var(--muted);display:block}.miss{color:var(--amber)}"
    ".scroll{overflow:auto}table{width:100%;border-collapse:collapse;font-variant-numeric:tabular-nums}"
    "th,td{text-align:right;padding:8px 7px;border-bottom:1px solid var(--line);white-space:nowrap}"
    "th:first-child,td:first-child{text-align:left}th{color:var(--muted);font-size:.8rem}td{font-size:.91rem}"
    "details{padding:13px 0;border-bottom:1px solid var(--line)}summary{cursor:pointer;font-weight:650}"
    "details p{margin:8px 0}.links{display:flex;gap:16px;flex-wrap:wrap;margin-top:12px}"
    "a:focus-visible,summary:focus-visible{outline:2px solid var(--green);outline-offset:4px}"
    "@media(max-width:820px){main{padding:26px 16px}.grid{grid-template-columns:1fr}.card{padding:15px}}"
    "@media print{:root{color-scheme:light;--bg:#fff;--card:#fff;--line:#c9d1dc;--ink:#172638;"
    "--muted:#33485c;--blue:#084f74;--green:#165b41;--amber:#794900}body{background:#fff}"
    "main{padding:0}.card{break-inside:avoid}.segment{background:#e9f1f7!important}}"
    "</style></head><body><main><header>"
    "<nav aria-label='Report sections'><a href='#mission'>Mission comparison</a>"
    "<a href='#measurements'>Measurements</a><a href='#interpretation'>How to read the results</a></nav>"
    "<h1>Spacecraft Communications</h1>"
    "<p>FreeRTOS mission simulator &middot; Synthetic telemetry, ground commands and emergency traffic</p>"
    "<p class='status'>Both runs passed trace validation and drained all queues.</p></header>", file);
}

static int renderScenario(FILE *file, const Scenario *scenario, const ScenarioRun *run) {
  Metrics metrics[TRACE_CHANNELS] = {{0}};
  int good = 1;
  for (size_t i = 0; good && i < run->trace.count; ++i) {
    const TraceRow *row = &run->trace.rows[i];
    int channel = traceChannel(row);
    if (channel >= 0) good = metricsAdd(&metrics[channel], row);
  }

  if (good) {
    static const char *const phases[] = {"Launch", "Ascent", "Orbit insertion"};
    fprintf(file, "<article class='card'><h3>%s priorities</h3><p>%s</p>",
            scenario->policy == DYNAMIC ? "Dynamic" : "Static",
            scenario->policy == DYNAMIC ? "Ground commands get priority during ascent." :
                                          "Telemetry keeps priority throughout the mission.");
    unsigned finish = run->result.finishTick;
    fputs("<div class='timeline' aria-label='Measured phase entry ticks'>", file);
    for (unsigned i = 0; i < TRACE_PHASES; ++i) {
      unsigned start = run->result.transition[i];
      unsigned end = i + 1 == TRACE_PHASES ? finish : run->result.transition[i + 1];
      fprintf(file, "<div class='segment' style='flex:%.3f'><b>%s</b><span>%.2f s</span></div>",
              (double)(end - start) / (double)finish, phases[i], start / 1000.0);
    }
    size_t handled = metrics[TRACE_EMERGENCY].processed;
    fprintf(file, "</div><p class='score'>%zu/%zu <small>Emergency messages within 20 ticks</small></p>",
            handled - metrics[TRACE_EMERGENCY].misses, handled);
    fputs("<div class='scroll' tabindex='0'><table aria-label='Measured channels'><thead><tr>"
          "<th scope='col'>Channel</th><th scope='col'>Processed</th><th scope='col'>P95 ticks</th>"
          "<th scope='col'>Misses</th><th scope='col'>Drops</th><th scope='col'>Peak queue</th>"
          "</tr></thead><tbody>", file);
    static const char *const channels[] = {"Telemetry", "Commands", "Emergency"};
    for (unsigned i = 0; i < TRACE_CHANNELS; ++i) {
      double p95 = metricsPercentile(&metrics[i], 0.95);
      fprintf(file, "<tr><th scope='row'>%s</th><td>%zu</td><td>%.1f</td>"
                    "<td%s>%zu</td><td>%zu</td><td>%u</td></tr>",
              channels[i], metrics[i].processed, p95, metrics[i].misses ? " class='miss'" : "",
              metrics[i].misses, metrics[i].drops, metrics[i].depth);
    }
    fprintf(file, "</tbody></table></div><div class='links'><a href='%s.csv'>Event log (CSV)</a>"
                  "<a href='%s.txt'>Final counters</a></div></article>", run->id, run->id);
    good = !ferror(file);
  }

  for (unsigned i = 0; i < TRACE_CHANNELS; ++i) metricsFree(&metrics[i]);
  return good;
}

int writeDashboard(const char *directory, const Scenario scenarios[2], const ScenarioRun runs[2]) {
  char path[PATH_CAP], temporary[PATH_CAP];
  if (!pathJoin(path, directory, "index.html") ||
      !pathJoin(temporary, directory, "index.html.tmp")) return 0;
  FILE *file = fopen(temporary, "w");
  if (!file) {
    perror(temporary);
    return 0;
  }
  pageHeader(file);
#if defined(_WIN32)
  const char *platform = "Windows";
#elif defined(__linux__)
  const char *platform = "Linux";
#else
  const char *platform = "External simulator";
#endif
  fprintf(file, "<section id='mission'><h2>Mission comparison</h2><p id='measurements'>"
                "%s host &middot; 9 simulated seconds per run &middot; %u ms requested CPU time per command"
                " &middot; %u-slot telemetry queue</p><div class='grid'>",
          platform, scenarios[0].service / 1000, scenarios[0].depth);
  int good = renderScenario(file, &scenarios[0], &runs[0]) &&
             renderScenario(file, &scenarios[1], &runs[1]);
  fputs("</div></section><section id='interpretation'><h2>How to read the results</h2>"
        "<details open><summary>Deadlines and queues</summary>"
        "<p>Telemetry, commands and emergency messages have deadlines of 100, 80 and 20 ticks. "
        "P95 is the time within which roughly 95% of processed messages finished. "
        "A drop means a message arrived when its queue had no room. Peak queue is the highest observed depth.</p>"
        "</details><details><summary>What these runs measure</summary>"
        "<p>Time is reported in FreeRTOS ticks at a nominal rate of 1,000 ticks per second. "
        "The host, scheduler and workload affect the readings. Emergency latency starts when the "
        "simulator releases a fault message. The readings describe these two runs with synthetic traffic.</p>"
        "</details></section></main></body></html>\n", file);
  if (ferror(file)) good = 0;
  if (fclose(file) == EOF) good = 0;
  if (good && !rename(temporary, path)) return 1;
  if (good) perror(path);
  remove(temporary);
  return 0;
}
