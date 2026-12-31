// Writes a crash to the log: the signal and the calls that led to it. Call it after SDL_Init:
// SDL has a handler of its own for these signals, and one that's there before SDL's sees only what SDL's sends on, not the crash.
// The devices have no gdb. crash.sh turns the lines into file names and line numbers on the computer.
void crash_init(void);
