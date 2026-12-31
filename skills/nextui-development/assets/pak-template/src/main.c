// MyTool: a list and a page, to build on. The D-pad moves (hold it to go on), L1/R1 go a page, A opens, SELECT saves, B goes back and leaves.
// On the page, X downloads a file: it goes on in the background, and B cancels.
//   mytool SETTINGS_FOLDER PAK_FOLDER      on the device, from launch.sh
//   mytool --shots FOLDER 1024x768         on a computer: every page as a PNG, no screen needed (see shots.sh)
// It draws only when something changes, and sizes everything from the screen.
#include "crash.h"
#include "download.h"
#include "png.h"
#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

enum { LIST, PAGE };
enum { REPEAT_FIRST = 350, REPEAT_NEXT = 70 };   // ms a held D-pad waits before it repeats, and between repeats
enum { SHORT_PRESS = 500 };          // ms: SELECT held longer is somebody changing the colour temperature with SELECT and volume
enum { MESSAGE = 2500 };             // ms a message stays
enum { REFRESH = 0 };                // ms between calls of refresh(), for values that change by themselves. 0: never
static int IDLE = 10 * 60 * 1000;    // ms without a button before it leaves: NextUI's menu can sleep, a pak can't. 0: never.
                                     // MYTOOL_IDLE (in seconds) changes it for a test
static const SDL_Color BG = {18, 20, 26, 255}, FG = {240, 240, 236, 255}, DIM = {160, 162, 170, 255}, ACCENT = {255, 140, 0, 255}, DARK = {18, 20, 26, 255};

static SDL_Renderer *ren;
static TTF_Font *big, *small;
static int W, H, pad, row_h, head_h, rows;   // from the screen's size, in layout()
static int page = LIST, cur, top, run = 1, dirty = 1;
static const char *data = ".";       // the pak's own data folder: launch.sh makes it and gives it as the first argument
static char message[96]; static Uint32 message_end;
static int loading; static long long got, total;   // a download that's going on

#define EXAMPLE_URL "https://raw.githubusercontent.com/LoveRetro/NextUI/main/README.md"

// The list. Replace with your own
static int count(void) { return 40; }
static const char *item(int i) { static char s[64]; snprintf(s, sizeof s, i == 3 ? "Thing %d with a name that is too long for the narrowest of the screens" : "Thing %d", i + 1); return s; }

static void fill(SDL_Color c, int x, int y, int w, int h) { SDL_SetRenderDrawColor(ren, c.r, c.g, c.b, 255); SDL_RenderFillRect(ren, &(SDL_Rect){x, y, w, h}); }

// Text with its left (align 0) or right (1) edge or its middle (2) at x, cut off at max pixels. Returns its width.
// It makes a texture each time: fine for a page that's drawn on a press, too slow for something that moves 60 times a second
static int text(TTF_Font *f, SDL_Color c, int x, int y, int max, int align, const char *s) {
  char cut[256]; int w = 0, n = snprintf(cut, sizeof cut, "%s", s); if (n >= (int)sizeof cut) n = sizeof cut - 1;
  TTF_SizeUTF8(f, cut, &w, NULL);
  while (w > max && n > 0) {   // one character less, not splitting a UTF-8 one, and "..."
    do n--; while (n > 0 && (cut[n] & 0xC0) == 0x80);
    snprintf(cut + n, sizeof cut - n, "%s", n < (int)sizeof cut - 4 ? "..." : ""); TTF_SizeUTF8(f, cut, &w, NULL);
  }
  SDL_Surface *p = *cut ? TTF_RenderUTF8_Blended(f, cut, c) : NULL; if (!p) return 0;
  SDL_Texture *t = SDL_CreateTextureFromSurface(ren, p); SDL_Rect r = {align == 1 ? x - p->w : align == 2 ? x - p->w / 2 : x, y, p->w, p->h};
  SDL_RenderCopy(ren, t, NULL, &r); SDL_DestroyTexture(t); w = p->w; SDL_FreeSurface(p); return w;
}

static int layout(void) {   // 1024x768, 1280x720, 640x480, 720x480 or 720x720
  const char *own = getenv("MYTOOL_FONT"), *card = getenv("SDCARD_PATH"); char path[512];
  snprintf(path, sizeof path, "%s/.system/res/font1.ttf", card ? card : "/mnt/SDCARD");   // NextUI's own font: no need to ship one
  int s = H < W * 3 / 4 ? H : W * 3 / 4;   // the square screen is as narrow as it is high
  big = TTF_OpenFont(own ? own : path, s / 20); small = TTF_OpenFont(own ? own : path, s / 27);
  if (!big || !small) { SDL_Log("font: %s", TTF_GetError()); return 1; }
  pad = s / 24; row_h = TTF_FontHeight(big) * 14 / 10; head_h = TTF_FontHeight(big) + pad * 2;
  rows = (H - head_h - TTF_FontHeight(small) - pad * 2) / row_h;
  return 0;
}

static void say(const char *s) { snprintf(message, sizeof message, "%s", s); message_end = SDL_GetTicks() + MESSAGE; dirty = 1; }

static void refresh(void) { dirty = 1; }   // read the values again

static void save(void) {   // adds a line to a file in the pak's data folder
  char path[512], when[32]; time_t t = time(NULL); strftime(when, sizeof when, "%Y-%m-%d %H:%M:%S", localtime(&t));
  snprintf(path, sizeof path, "%s/saved.txt", data);
  FILE *f = fopen(path, "a"); int bad = !f;
  if (f) { bad = fprintf(f, "%s\t%s\n", when, item(cur)) < 0; bad |= fclose(f) != 0; }   // a full card shows only here
  if (bad) SDL_Log("can't write %s", path);
  say(bad ? "Could not save: is the card full?" : "Saved");
}

static void get(void) {   // the file goes in the pak's data folder
  const char *url = getenv("MYTOOL_URL"); char path[512]; snprintf(path, sizeof path, "%s/example.md", data);
  if (loading) return;
  if (download_start(url ? url : EXAMPLE_URL, path)) say("Could not start the download"); else { loading = 1; got = total = 0; dirty = 1; }
}
static void cancel(void) { download_cancel(); loading = 0; say("Cancelled"); }
static void follow(void) {   // twice a second while one goes on
  long long g = got, t = total; int state = download_poll(&got, &total);
  if (state == DL_DONE) { loading = 0; say("Downloaded"); } else if (state == DL_FAILED) { loading = 0; say(download_error()); }
  if (g != got || t != total) dirty = 1;
}

static void draw(void) {
  int fh = TTF_FontHeight(big), foot = H - TTF_FontHeight(small) - pad; char s[64];
  fill(BG, 0, 0, W, H);
  if (page == LIST) {
    snprintf(s, sizeof s, "%d / %d", cur + 1, count());
    int w = text(small, DIM, W - pad, pad + (fh - TTF_FontHeight(small)) / 2, W / 3, 1, s);
    text(big, FG, pad, pad, W - pad * 3 - w, 0, "MyTool");
    for (int i = top; i < top + rows && i < count(); i++) {
      int y = head_h + (i - top) * row_h;
      if (i == cur) fill(ACCENT, pad / 2, y, W - pad, row_h);
      text(big, i == cur ? DARK : FG, pad, y + (row_h - fh) / 2, W - pad * 2, 0, item(i));
    }
    text(small, DIM, pad, foot, W - pad * 2, 0, "A  Open     SELECT  Save     B  Leave");
  } else {
    text(big, FG, pad, pad, W - pad * 2, 0, item(cur));
    text(small, FG, pad, head_h, W - pad * 2, 0, "What there is to say about it.");
    if (loading) {   // a bar when the size is known; the amount always, so that it's seen to move
      int y = head_h + row_h * 2, h = pad / 2;
      if (total) snprintf(s, sizeof s, "%.1f of %.1f MB", got / 1e6, total / 1e6); else snprintf(s, sizeof s, got ? "%.1f MB" : "Connecting...", got / 1e6);
      text(small, FG, pad, y, W - pad * 2, 0, s); y += TTF_FontHeight(small) + h;
      fill((SDL_Color){50, 53, 62, 255}, pad, y, W - pad * 2, h); if (total) fill(ACCENT, pad, y, (int)((W - pad * 2) * (got < total ? got : total) / total), h);
    }
    text(small, DIM, pad, foot, W - pad * 2, 0, loading ? "B  Cancel" : "X  Download     B  Back");
  }
  if (*message) { fill(ACCENT, 0, foot - pad / 2, W, H - foot + pad / 2); text(small, DARK, W / 2, foot, W - pad * 2, 2, message); }
  SDL_RenderPresent(ren);
}

static void move(int by, int wrap) {
  int n = count(); if (!n || page != LIST) return;
  cur += by;
  if (cur < 0) cur = wrap ? n - 1 : 0;
  if (cur >= n) cur = wrap ? 0 : n - 1;
  if (cur < top) top = cur;
  if (cur >= top + rows) top = cur - rows + 1;
  dirty = 1;
}

// SDL's names are Xbox positions: the button with A printed on it is SDL's B, and the other way round
static void press(int button) {
  switch (button) {
    case SDL_CONTROLLER_BUTTON_B: if (page == LIST && count()) { page = PAGE; dirty = 1; } break;   // printed A
    case SDL_CONTROLLER_BUTTON_A: if (loading) cancel(); else if (page == LIST) run = 0; else { page = LIST; dirty = 1; } break;  // printed B
    case SDL_CONTROLLER_BUTTON_Y: if (page == PAGE) get(); break;   // printed X
    case SDL_CONTROLLER_BUTTON_DPAD_UP: move(-1, 1); break;
    case SDL_CONTROLLER_BUTTON_DPAD_DOWN: move(1, 1); break;
    case SDL_CONTROLLER_BUTTON_LEFTSHOULDER: move(-rows, 0); break;
    case SDL_CONTROLLER_BUTTON_RIGHTSHOULDER: move(rows, 0); break;
  }
}

static int shot(const char *dir, const char *name) {
  char path[512]; snprintf(path, sizeof path, "%s/%s-%dx%d.png", dir, name, W, H);
  unsigned char *px = malloc(W * H * 3); draw();
  int bad = !px || SDL_RenderReadPixels(ren, NULL, SDL_PIXELFORMAT_RGB24, px, W * 3) || png_write(path, px, W, H);
  free(px); printf("%s%s\n", path, bad ? ": failed" : ""); return bad;
}

int main(int argc, char **argv) {
  int shots = argc == 4 && !strcmp(argv[1], "--shots") && sscanf(argv[3], "%dx%d", &W, &H) == 2;
  if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER) || TTF_Init()) { SDL_Log("SDL: %s", SDL_GetError()); return 1; }
  crash_init();
  if (!shots && argc > 1) data = argv[1];
  if (getenv("MYTOOL_IDLE")) IDLE = atoi(getenv("MYTOOL_IDLE")) * 1000;
  SDL_Window *win = SDL_CreateWindow("MyTool", 0, 0, W, H, shots ? 0 : SDL_WINDOW_FULLSCREEN_DESKTOP);
  if (win) ren = SDL_CreateRenderer(win, -1, shots ? SDL_RENDERER_SOFTWARE : SDL_RENDERER_PRESENTVSYNC);
  if (!ren) { SDL_Log("SDL: %s", SDL_GetError()); SDL_Quit(); return 1; }
  SDL_ShowCursor(SDL_DISABLE); SDL_GetRendererOutputSize(ren, &W, &H); SDL_Log("screen %dx%d", W, H);
  int bad = layout();
  if (shots && !bad) { bad = shot(argv[2], "list"); for (int i = 0; i < 12; i++) move(1, 1); bad |= shot(argv[2], "scrolled"); say("Saved"); bad |= shot(argv[2], "saved"); *message = 0; page = PAGE; cur = 3; bad |= shot(argv[2], "page"); loading = 1; got = 13400000; total = 52100000; bad |= shot(argv[2], "loading"); loading = 0; run = 0; }

  int held = -1; Uint32 repeat = 0;        // the D-pad direction held down, and when it repeats
  Uint32 select = 0, last = SDL_GetTicks(), tick = last + REFRESH;   // when SELECT went down, the last button, the next refresh
  while (run && !bad) {
    if (dirty) { dirty = 0; draw(); }
    // sleep until a button, or the first thing that's due
    Uint32 now = SDL_GetTicks(); Sint32 wait = IDLE ? (Sint32)(last + IDLE - now) : 3600000;
#define DUE(t) do { Sint32 d = (t) - now; if (d < wait) wait = d; } while (0)
    if (held >= 0) DUE(repeat);
    if (*message) DUE(message_end);
    if (REFRESH) DUE(tick);
    if (loading) DUE(now + 500);
    SDL_Event e; int got = SDL_WaitEventTimeout(&e, wait > 0 ? wait : 1);
    now = SDL_GetTicks();
    for (; got; got = SDL_PollEvent(&e)) switch (e.type) {
      case SDL_QUIT: run = 0; break;
      case SDL_WINDOWEVENT: dirty = 1; break;
      case SDL_CONTROLLERDEVICEADDED: SDL_GameControllerOpen(e.cdevice.which); break;   // the built-in buttons, or a Bluetooth pad later
      case SDL_CONTROLLERDEVICEREMOVED: held = -1; break;
      case SDL_CONTROLLERBUTTONDOWN: last = now; press(e.cbutton.button);
        if (e.cbutton.button == SDL_CONTROLLER_BUTTON_DPAD_UP || e.cbutton.button == SDL_CONTROLLER_BUTTON_DPAD_DOWN) { held = e.cbutton.button; repeat = now + REPEAT_FIRST; }
        if (e.cbutton.button == SDL_CONTROLLER_BUTTON_BACK) select = now;
        break;
      case SDL_CONTROLLERBUTTONUP:
        if (e.cbutton.button == held) held = -1;
        if (e.cbutton.button == SDL_CONTROLLER_BUTTON_BACK && now - select < SHORT_PRESS && page == LIST && count()) save();
        break;
    }
    if (held >= 0 && SDL_TICKS_PASSED(now, repeat)) { move(held == SDL_CONTROLLER_BUTTON_DPAD_UP ? -1 : 1, 0); repeat = now + REPEAT_NEXT; last = now; }   // held, it stops at the ends
    if (*message && SDL_TICKS_PASSED(now, message_end)) { *message = 0; dirty = 1; }
    if (REFRESH && SDL_TICKS_PASSED(now, tick)) { refresh(); tick = now + REFRESH; }
    if (loading) { follow(); last = now; }   // it doesn't leave in the middle of a download
    if (IDLE && SDL_TICKS_PASSED(now, last + IDLE)) { SDL_Log("no button for %d seconds: leaving", IDLE / 1000); run = 0; }
  }
  download_cancel();
  SDL_DestroyRenderer(ren); SDL_DestroyWindow(win); TTF_Quit(); SDL_Quit(); return bad;
}
