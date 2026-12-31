// Downloads a file in the background with the device's own curl, which is on tg5040 and h700. One at a time, no threads.
enum { DL_NONE, DL_RUNNING, DL_DONE, DL_FAILED };
int download_start(const char *url, const char *path);   // 0 when it started. The file appears at path only when all of it is there
int download_poll(long long *got, long long *total);     // call it a few times a second. total is 0 while it isn't known. DONE and FAILED come once
const char *download_error(void);                        // after DL_FAILED, for the screen
void download_cancel(void);                              // also before the program ends
