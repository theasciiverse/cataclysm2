// gamelog.cpp: the session log (Asciiverse, 2026); see gamelog.h.

#include "gamelog.h"
#include "files.h"
#include "game.h"
#include "globals.h"
#include <cstdio>
#include <cstdlib>
#include <cstdarg>
#include <string>

static FILE* log_file = NULL;
static bool log_tried = false;

static FILE* open_log()
{
  if (log_tried) {
    return log_file;
  }
  log_tried = true;
  const char* env = getenv("C2_LOG");
  if (!env || !env[0] || std::string(env) == "0") {
    return NULL;
  }
  std::string path = env;
  if (path == "1") {
    path = SAVE_DIR + "/cataclysm2.log";
  }
  log_file = fopen(path.c_str(), "a");
  return log_file;
}

bool game_log_on()
{
  return open_log() != NULL;
}

void game_log(const char* fmt, ...)
{
  FILE* f = open_log();
  if (!f) {
    return;
  }
  fprintf(f, "[turn %d] ", GAME.time.get_turn());
  va_list ap;
  va_start(ap, fmt);
  vfprintf(f, fmt, ap);
  va_end(ap);
  fputc('\n', f);
  fflush(f);
}
