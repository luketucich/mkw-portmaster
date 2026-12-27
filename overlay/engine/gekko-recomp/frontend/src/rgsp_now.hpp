#pragma once
#include <SDL.h>
#include "rgsp_connect.hpp"
#include "ui_draw.hpp"

namespace rgsp {
inline void now_playing(SDL_Window* window) {
    using namespace gcrt::ui;
    // A dedicated buffer keeps an FPS update from invalidating the track strip.
    static Canvas canvas;
    static std::string title;
    static bool dirty = true;
    static unsigned check = 0, changed = 0, notice = 0, seen = 0;
    static bool playing = false, paused = false;
    const unsigned now = SDL_GetTicks();
    if (!check || now-check >= 500) {
        check = now;
        const bool live = std::getenv("RGSP_MIXER") && !access(socket_path,F_OK);
        playing = live && !access("/tmp/rgsp-connect/playing",F_OK);
        paused = live && !access("/tmp/rgsp-connect/paused",F_OK);
        if (preference.load() < 0) quiet.store(playing);
        std::string next;
        if (playing || paused) {
            std::ifstream file("/tmp/rgsp-connect/now");
            std::getline(file,next);
        }
        if (title != next) { title = next; changed = now; dirty = true; }
    }
    if (seen != toggles.load()) { seen = toggles.load(); notice = now; }
    const bool flash = notice && now-notice < 1800;
    if (!flash && title.empty()) return;
    int w=0,h=0;
    SDL_GL_GetDrawableSize(window,&w,&h);
    if (w < 240 || h < 160 || !canvas.ensure([](const char*){})) return;
    const int s = (w >= 620 && h >= 400) ? 2 : 1;
    const unsigned limit = std::min(24,w/(s*13));
    const unsigned offset = !flash && title.size() > limit ? (now-changed)/340 : 0;
    const unsigned phase = paused ? 5u : (now/135)%5;
    const unsigned mode = flash ? (quiet.load() ? 1u : 2u) : 0u;
    static unsigned prev_offset = 0, prev_phase = 0, prev_mode = 0;
    static int prev_w = 0, prev_h = 0;
    if (!dirty && prev_w == w && prev_h == h && prev_offset == offset &&
        prev_phase == phase && prev_mode == mode) {
        canvas.replay(w,h);
        return;
    }
    dirty = false;
    prev_w = w; prev_h = h; prev_offset = offset; prev_phase = phase; prev_mode = mode;
    const auto label = flash ? std::string(mode == 1 ? "KART MUSIC OFF" : "KART MUSIC ON")
                             : marquee(title,now-changed,limit);
    const float width = float((label.size()*6+19)*s);
    const float x = (float(w)-width)/2, y = 4*s;
    static std::vector<Vertex> v;
    v.clear();
    const Color bg{.02f,.035f,.048f,.84f}, mint{.34f,.95f,.64f,1};
    push_quad(v,x,y,width,13*s,bg);
    for(int i=0;i<3;++i) {
        int bars = paused ? 2 : 3 + ((int(now/135) + i*2)%5);
        push_quad(v,x+(3+i*3)*s,y+(10-bars)*s,2*s,bars*s,mint);
    }
    push_text(v,x+14*s,y+3*s,s,label,{.97f,.98f,1,1});
    canvas.flush(w,h,v,false);
}
}
