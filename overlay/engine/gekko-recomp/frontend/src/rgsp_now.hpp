#pragma once
#include <SDL.h>
#include "rgsp_connect.hpp"
#include "ui_draw.hpp"

namespace rgsp {
inline void now_playing(SDL_Window* window, gcrt::ui::Canvas& canvas) {
    using namespace gcrt::ui;
    static std::string title;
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
        if (title != next) { title = next; changed = now; }
    }
    if (seen != toggles.load()) { seen = toggles.load(); notice = now; }
    const bool flash = notice && now-notice < 1800;
    if (!flash && title.empty()) return;
    int w=0,h=0;
    SDL_GL_GetDrawableSize(window,&w,&h);
    if (w < 240 || h < 160 || !canvas.ensure([](const char*){})) return;
    const int s = (w >= 620 && h >= 400) ? 2 : 1;
    const auto label = flash ? std::string(quiet.load() ? "KART MUSIC OFF" : "KART MUSIC ON")
                             : marquee(title,now-changed,std::min(24,w/(s*13)));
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
