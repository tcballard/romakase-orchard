// Check the native touch pass before swapping, while the back buffer is defined.
#ifdef RK_SDL3
#include <SDL3/SDL.h>
#else
#include <SDL2/SDL.h>
#endif
#include <GLES3/gl3.h>
#include "native_touch.hpp"
#include <cstdio>
#include <cstdlib>
#include <initializer_list>

static void pixel(int x, int y, int r, int g, int b) {
    unsigned char p[4]{};
    glReadPixels(x, y, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, p);
    if (p[0] != r || p[1] != g || p[2] != b || p[3] != 255) {
        std::fprintf(stderr, "Unexpected RGBA at (%d,%d): %d %d %d %d\n", x,y,p[0],p[1],p[2],p[3]);
        std::exit(1);
    }
}

int main() {
    const bool compact = std::getenv("ROMAKASE_A8") && *std::getenv("ROMAKASE_A8") == '1';
    if (rk::native::compact() != compact) return 1;
    const int width = compact ? 640 : 2048, height = compact ? 480 : 1536;
    SDL_Init(SDL_INIT_VIDEO);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_ALPHA_SIZE, 8);
#ifdef RK_SDL3
    auto* window = SDL_CreateWindow("deck", width, height, SDL_WINDOW_OPENGL);
#else
    auto* window = SDL_CreateWindow("deck", 0, 0, width, height, SDL_WINDOW_OPENGL);
#endif
    if (!window || !SDL_GL_CreateContext(window)) {
        std::fprintf(stderr, "Offscreen context: %s\n", SDL_GetError());
        return 1;
    }
    int w = width, h = height;
    rk::native::pixels(&w, &h);
    if (compact) {
#ifdef RK_SDL3
        if (w != 384 || h != 216) return 1;
#else
        if (w != 480 || h != 272) return 1;
#endif
    } else if (w != 960 || h != 540) return 1;
    // Alternate alpha on a finished RGB picture. The deck must overwrite
    // the green outside the game and restore the engine's scissor and blend.
    for (float alpha : {1.f, 0.f}) {
        glDisable(GL_BLEND);
        glDisable(GL_SCISSOR_TEST);
        glClearColor(0, 1, 0, 1);
        glClear(GL_COLOR_BUFFER_BIT);
        glEnable(GL_SCISSOR_TEST);
        glScissor(0, 0, w, h);
        glClearColor(1, 0, 0, alpha);
        glClear(GL_COLOR_BUFFER_BIT);
        rk::native::present(window);
        pixel(width/2, height*2/3, 255, 0, 0);
        pixel(width/8, height*2/3, 40, 46, 70);
        pixel(width/64, height*2/3, 18, 19, 30);
        if (!glIsEnabled(GL_SCISSOR_TEST) || glIsEnabled(GL_BLEND) || glGetError() != GL_NO_ERROR) return 1;
    }
    SDL_Quit();
}
