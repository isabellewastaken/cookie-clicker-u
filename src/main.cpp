#define SDL_MAIN_HANDLED
#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include <SDL2/SDL_image.h>
#include <SDL2/SDL_mixer.h>
#include <padscore/kpad.h>
#include <algorithm>
#include "Game.hpp"
#include "GameRender.hpp"

int main(int argc, char* argv[]) {
    KPADInit();

    SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_GAMECONTROLLER);
    TTF_Init();
    IMG_Init(IMG_INIT_PNG | IMG_INIT_JPG);
    Mix_Init(MIX_INIT_MP3);

    // Opening the mixer takes over Wii U sndcore2 and stops the Home Menu loading music
    Mix_OpenAudio(48000, AUDIO_S16SYS, 2, 2048);
    Mix_Music* bgm = Mix_LoadMUS("fs:/vol/content/music.mp3");
    if (bgm) {
        Mix_VolumeMusic(96); // ~75% volume
        Mix_PlayMusic(bgm, -1); // Loop forever
    }

    SDL_Window* win = SDL_CreateWindow("Cookie Clicker Wii U", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 1280, 720, 0);
    SDL_Renderer* ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);

    SDL_GameController* pad = nullptr;
    for (int i = 0; i < SDL_NumJoysticks(); ++i) {
        if (SDL_IsGameController(i)) {
            pad = SDL_GameControllerOpen(i);
            break;
        }
    }

    Game::Init();
    GameRender::InitAssets(ren, ren);

    RenderState rs;
    const double fixedDt = 1.0 / (double)Game::fps;
    double accumulator = 0.0;
    Uint64 lastTicks = SDL_GetTicks64();

    bool running = true;
    SDL_Event e;

    while (running) {
        Uint64 now = SDL_GetTicks64();
        double frameDt = std::min(0.25, (now - lastTicks) / 1000.0);
        lastTicks = now;
        accumulator += frameDt;

        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT) {
                running = false;
            }
            else if (e.type == SDL_FINGERDOWN) {
                rs.tvCursorX = e.tfinger.x * 1280.0f;
                rs.tvCursorY = e.tfinger.y * 720.0f;
                GameRender::HandleTVClick(rs);
            }
            else if (e.type == SDL_FINGERUP) {
                Game::BigCookieState = 0;
            }
            else if (e.type == SDL_CONTROLLERBUTTONDOWN) {
                switch (e.cbutton.button) {
                    case SDL_CONTROLLER_BUTTON_START:
                        Game::SaveToSD();
                        running = false;
                        break;
                    case SDL_CONTROLLER_BUTTON_A:
                    case SDL_CONTROLLER_BUTTON_B:
                        GameRender::HandleTVClick(rs);
                        break;
                    case SDL_CONTROLLER_BUTTON_X:
                    case SDL_CONTROLLER_BUTTON_Y:
                        Game::BigCookieState = 1;
                        Game::ClickCookie(190.0, 316.0);
                        break;
                }
            }
            else if (e.type == SDL_CONTROLLERBUTTONUP) {
                Game::BigCookieState = 0;
            }
        }

        if (pad) {
            float lx = SDL_GameControllerGetAxis(pad, SDL_CONTROLLER_AXIS_LEFTX) / 32768.0f;
            float ly = SDL_GameControllerGetAxis(pad, SDL_CONTROLLER_AXIS_LEFTY) / 32768.0f;
            const float deadzone = 0.18f;
            const float cursorSpeed = 620.0f;

            if (std::abs(lx) > deadzone) rs.tvCursorX += lx * cursorSpeed * (float)frameDt;
            if (std::abs(ly) > deadzone) rs.tvCursorY += ly * cursorSpeed * (float)frameDt;

            float ry = SDL_GameControllerGetAxis(pad, SDL_CONTROLLER_AXIS_RIGHTY) / 32768.0f;
            if (std::abs(ry) > deadzone) {
                if (rs.tvCursorX >= 980.0f) {
                    rs.tvScrollRight = std::max(0.0f, std::min(120.0f, rs.tvScrollRight + ry * 350.0f * (float)frameDt));
                } else if (rs.tvCursorX >= 396.0f) {
                    rs.tvScrollMiddle = std::max(0.0f, std::min(400.0f, rs.tvScrollMiddle + ry * 350.0f * (float)frameDt));
                }
            }
        }

        KPADStatus kpad;
        KPADError kerr;
        if (KPADReadEx(WPAD_CHAN_0, &kpad, 1, &kerr) > 0 && kerr == KPAD_ERROR_OK) {
            if (kpad.posValid > 0) {
                rs.tvCursorX = (kpad.pos.x + 1.0f) * 0.5f * 1280.0f;
                rs.tvCursorY = (kpad.pos.y + 1.0f) * 0.5f * 720.0f;
            }
            if (kpad.trigger & WPAD_BUTTON_A) {
                GameRender::HandleTVClick(rs);
            }
            if (kpad.trigger & WPAD_BUTTON_B) {
                Game::BigCookieState = 1;
                Game::ClickCookie(190.0, 316.0);
            }
            if (kpad.release & (WPAD_BUTTON_A | WPAD_BUTTON_B)) {
                Game::BigCookieState = 0;
            }
        }

        rs.tvCursorX = std::max(0.0f, std::min(1279.0f, rs.tvCursorX));
        rs.tvCursorY = std::max(0.0f, std::min(719.0f, rs.tvCursorY));

        while (accumulator >= fixedDt) {
            Game::Logic(1280, 720, 854, 480);
            accumulator -= fixedDt;
        }

        GameRender::RenderTV(ren, rs);
        SDL_RenderPresent(ren);
    }

    Game::SaveToSD();
    GameRender::FreeAssets();
    if (bgm) {
        Mix_HaltMusic();
        Mix_FreeMusic(bgm);
    }
    Mix_CloseAudio();
    Mix_Quit();
    if (pad) SDL_GameControllerClose(pad);
    IMG_Quit();
    TTF_Quit();
    SDL_Quit();
    KPADShutdown();
    return 0;
}
