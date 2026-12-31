// MyTool: a square the D-pad moves. B leaves. Draws only when something changes.
#include <SDL2/SDL.h>

static void draw(SDL_Renderer *r, int w, int h, int x, int y) {
  int s = h / 6; SDL_Rect box = {w / 2 - s / 2 + x * s, h / 2 - s / 2 + y * s, s, s};
  SDL_SetRenderDrawColor(r, 24, 26, 32, 255); SDL_RenderClear(r);
  SDL_SetRenderDrawColor(r, 255, 140, 0, 255); SDL_RenderFillRect(r, &box);
  SDL_RenderPresent(r);
}

int main(void) {
  if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER)) { SDL_Log("SDL: %s", SDL_GetError()); return 1; }
  SDL_Window *win = SDL_CreateWindow("MyTool", 0, 0, 0, 0, SDL_WINDOW_FULLSCREEN_DESKTOP);
  SDL_Renderer *r = win ? SDL_CreateRenderer(win, -1, SDL_RENDERER_PRESENTVSYNC) : NULL;
  if (win && !r) r = SDL_CreateRenderer(win, -1, 0);   // no GPU: SDL's own drawing, for tests on a computer
  if (!r) { SDL_Log("SDL: %s", SDL_GetError()); SDL_Quit(); return 1; }
  SDL_ShowCursor(SDL_DISABLE);
  int w, h, x = 0, y = 0, run = 1, changed = 1;
  SDL_GetRendererOutputSize(r, &w, &h); SDL_Log("screen %dx%d", w, h);   // 1024x768, 1280x720, 640x480, 720x480 or 720x720
  while (run) {
    if (changed) draw(r, w, h, x, y);
    changed = 0;
    SDL_Event e; if (!SDL_WaitEvent(&e)) continue;
    do switch (e.type) {
      case SDL_QUIT: run = 0; break;
      case SDL_CONTROLLERDEVICEADDED: SDL_GameControllerOpen(e.cdevice.which); break;   // also a Bluetooth pad, later
      case SDL_WINDOWEVENT: changed = 1; break;
      case SDL_CONTROLLERBUTTONDOWN: changed = 1;
        switch (e.cbutton.button) {   // SDL's names are Xbox positions: the button with B printed on it is SDL's A
          case SDL_CONTROLLER_BUTTON_A: run = 0; break;
          case SDL_CONTROLLER_BUTTON_DPAD_LEFT: x--; break;
          case SDL_CONTROLLER_BUTTON_DPAD_RIGHT: x++; break;
          case SDL_CONTROLLER_BUTTON_DPAD_UP: y--; break;
          case SDL_CONTROLLER_BUTTON_DPAD_DOWN: y++; break;
        }
    } while (SDL_PollEvent(&e));
  }
  SDL_DestroyRenderer(r); SDL_DestroyWindow(win); SDL_Quit(); return 0;
}
