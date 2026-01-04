#include <SDL2/SDL.h>
#include <SDL2/SDL_opengl.h>

#include "utilities.h"
#include "audio.h"

const char fsQuestion[] = "Run Fullscreen ?";
#ifndef TITLE
const char fsTitle[] = "Chicken up";
#else
const char fsTitle[] = TITLE;
#endif

SDL_MessageBoxButtonData question_fs_buttonData[] = {
    { .buttonid = 1, .flags = SDL_MESSAGEBOX_BUTTON_RETURNKEY_DEFAULT, .text = "Yes" },
    { .buttonid = 0, .flags = SDL_MESSAGEBOX_BUTTON_ESCAPEKEY_DEFAULT, .text = "No" }
};
SDL_MessageBoxData question_fs_msgBoxData = { .flags = SDL_MESSAGEBOX_INFORMATION, .numbuttons = 2, .colorScheme = NULL, .buttons = &question_fs_buttonData[0],
                                              .title = &fsTitle[0], .message = &fsQuestion[0] } ;
SDL_Window *window = NULL;

#ifdef USE_MOUSE
void (*intro_mouse_moved)(ivec2) = NULL;
void (*intro_mouse_clicked)(bool) = NULL;
#endif

int main() {
    uint64_t    timepassed, timedelta;

    Uint32 winFlags = SDL_WINDOW_OPENGL | SDL_WINDOW_SHOWN;

    if (SDL_Init(SDL_INIT_EVERYTHING) != 0)
        return 1;
  
    // GL3.3 is kinda old.. 
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);

#ifdef NDEBUG
#ifndef FIXED_RESOLUTION
    int clickedButtonID;
    if (SDL_ShowMessageBox(&question_fs_msgBoxData, &clickedButtonID) == 0) {
        if (clickedButtonID)
            winFlags |= SDL_WINDOW_BORDERLESS | SDL_WINDOW_FULLSCREEN_DESKTOP;
    }
#endif 
#endif

    // Create window (works on both X11 & Wayland)
    window = SDL_CreateWindow(fsTitle, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, intro_resolution.width, intro_resolution.height, winFlags);
    SDL_GLContext glContext = SDL_GL_CreateContext(window);
    SDL_GetWindowSizeInPixels(window, &intro_resolution.width, &intro_resolution.height);
    intro_screen_ratio = (float)intro_resolution.width / (float)intro_resolution.height;
    
    if (!initUtilities()) {
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Error at initUtilities():", &shaderErrorString[0], window);
        return 1;
    }

    if (!initIntro()) {
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Error at initIntro():", &shaderErrorString[0], window);
    }

    // sleep (5);   

    SDL_ShowWindow(window);

    // Main loop
    bool running = true;
    SDL_Event event;
    timepassed = SDL_GetTicks64();
    while (running) {
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) 
                running = false;
            if (event.type == SDL_KEYUP) {
                if (event.key.keysym.scancode == SDL_SCANCODE_ESCAPE)
                    running = false;
            }
#ifdef USE_MOUSE
            if (event.type == SDL_MOUSEMOTION) {
                ivec2 mousePos = { .x = event.motion.x, .y = event.motion.y };
                intro_mouse_moved(mousePos);
            }
            if (event.type == SDL_MOUSEBUTTONUP) {
                intro_mouse_clicked( event.button.button == SDL_BUTTON_LEFT );
            }
#endif
        }
      
        intro_seconds = (double)SDL_GetTicks64() / 1000.0;
        timedelta = SDL_GetTicks64() - timepassed;
        if (timedelta < 16) {
            SDL_Delay(timedelta >> 1);
            continue;
        }

        timepassed = SDL_GetTicks64();

        // Clear screen
        glClearColor(0.f, 0.f, 0.f, 0.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        renderIntro();
        // Swap buffers
        SDL_GL_SwapWindow(window);
    }

    audio_pt_runthread = false;
    SDL_WaitThread(audio_pt_handle, NULL);
    // Cleanup
    SDL_GL_DeleteContext(glContext);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
