#ifndef PROFILE_H
#define PROFILE_H
/* T17: enables per-module cycle counting in both vocal chains and logs
 * min-free / average / worst cycles per block every `period_s` seconds. */
void profile_start(int period_s);
#endif
