#pragma once
#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include <string>

struct RenderState {
    // TV virtual cursor (controlled by Left Stick / Wiimote IR)
    float tvCursorX = 640.0f;
    float tvCursorY = 360.0f;
    float tvScrollMiddle = 0.0f;
    float tvScrollRight = 0.0f;

    // GamePad (DRC) mobile tab scroll
    float drcScroll = 0.0f;

    // Hover tooltip on TV
    std::string hoverTitle = "";
    std::string hoverPrice = "";
    std::string hoverDesc = "";
    bool showTooltip = false;
};

namespace GameRender {
    bool InitAssets(SDL_Renderer* tvRen, SDL_Renderer* drcRen);
    void FreeAssets();

    void RenderTV(SDL_Renderer* ren, RenderState& rs);
    void RenderDRC(SDL_Renderer* ren, RenderState& rs);

    // Input dispatchers separated per screen
    void HandleTVClick(RenderState& rs);
    void HandleDRCTouch(float normX, float normY, RenderState& rs);
}
