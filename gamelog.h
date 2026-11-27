#ifndef _GAMELOG_H_
#define _GAMELOG_H_

// Session log (Asciiverse, 2026).  Off unless C2_LOG is set: C2_LOG=1
// writes cataclysm2.log in the save folder, any other value is taken as
// the file to append to.  Lines start with the game turn.
void game_log(const char* fmt, ...);
bool game_log_on();

#endif
