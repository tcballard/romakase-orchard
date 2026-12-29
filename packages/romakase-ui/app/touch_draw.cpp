#include "touch.hpp"
#include "font.hpp"
#include "gl_renderer.hpp"

#include <algorithm>
#include <cmath>

namespace rk {
namespace {
// One small, tintable relief map per renderer. The highlights and shadows are
// generated once, without adding a shader or a screen-sized intermediate pass.
constexpr int atlas_w = 576, atlas_h = 384;
struct Sprite { int x, y, w, h; };
constexpr Sprite cross{0,0,384,384}, face{384,0,192,192}, key{384,192,192,112};

float rounded(float x, float y, float w, float h, float radius) {
    x = std::abs(x) - w + radius;
    y = std::abs(y) - h + radius;
    const float a = std::max(0.f,x), b = std::max(0.f,y);
    return std::min(0.f,std::max(x,y)) + std::sqrt(a*a+b*b) - radius;
}

void upload_relief() {
    std::vector<uint8_t> rgba(atlas_w*atlas_h*4);
    for (const auto s : {cross, face, key}) {
        const auto distance = [s](float x, float y) {
            if (s.x == 0) return std::min(rounded(x,y,156,51,14),rounded(x,y,51,156,14));
            return s.y ? rounded(x,y,79,38,36) : std::sqrt(x*x+y*y)-74;
        };
        for (int j = 0; j < s.h; ++j) for (int i = 0; i < s.w; ++i) {
            const float x = i+.5f-s.w/2, y = j+.5f-s.h/2;
            const float d = distance(x,y);
            const float normal = distance(x,y-1)-d;
            float light = .83f-.28f*y/s.h;
            if (d > -4) light = .68f+.32f*normal;
            if (d > 0) light = distance(x,y-6) < 0 ? .38f : .09f;
            if (d > 9) light = .32f-.22f*normal;
            const float opacity = std::clamp(12.f-d,0.f,1.f);
            auto* p = &rgba[4*((s.y+j)*atlas_w+s.x+i)];
            p[0] = p[1] = p[2] = uint8_t(255*std::clamp(light,0.f,1.f));
            p[3] = uint8_t(255*opacity);
        }
    }
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,atlas_w,atlas_h,0,GL_RGBA,GL_UNSIGNED_BYTE,rgba.data());
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
}

void arrow(GlRenderer& r, float x, float y, char label, Color ink) {
    const bool vertical = label == '^' || label == 'v';
    const float sign = label == '>' || label == 'v' ? 1.f : -1.f;
    for (int i = -3; i <= 3; ++i) {
        const float a = (1.5f-std::abs(i))*sign*6, b = i*6.f;
        r.draw_rect(x+(vertical ? b-3 : a-6),y+(vertical ? a-6 : b-3),
                    vertical ? 6 : 12,vertical ? 12 : 6,ink);
    }
}
}

void TouchPad::draw(GlRenderer& r, FontManager& fonts, const Scheme& sc) const {
    if (!enabled_ || mode_ != Mode::Play) return;
    const float ox = (r.vw()-width_)/2, oy = (r.vh()-height_)/2;
    const uint16_t bits = held();
    const auto pressed = [bits](int id) { return id < 16 && (bits & (1u<<id)); };
    const auto direction_key = [](char c) { return c=='<' || c=='>' || c=='^' || c=='v'; };
    const auto relief = [&](Sprite s, float x, float y, float scale, Color tint) {
        r.draw_texture(r.pad_tex_,x-s.w*scale/2,y-s.h*scale/2,s.w*scale,s.h*scale,tint,
            float(s.x)/atlas_w,float(s.y)/atlas_h,float(s.x+s.w)/atlas_w,float(s.y+s.h)/atlas_h);
    };
    if (docked()) {
        if (!r.pad_tex_) {
            r.flush_batch();
            glGenTextures(1,&r.pad_tex_);
            r.bind_tex0(r.pad_tex_);
            upload_relief();
        }
        const float cx = width_/2, cy = height_-kPadBottom;
        const Color graphite = mix(sc.selection,sc.bright_fg,.18f);
        relief(cross,kPadX,cy,1,graphite);
        for (const auto& b : buttons_) {
            if (direction_key(*b.label)) continue;
            const bool circle = b.w == b.h, held = pressed(b.id);
            const auto tint = held ? sc.bright_fg : circle ? (*b.label == 'A' ? sc.accent :
                mix(sc.accent,sc.bright_fg,.56f)) : graphite;
            relief(circle ? face : key,b.x,b.y+(held ? 5 : 0),
                   b.w/(circle ? 148.f : 158.f)*(held ? .94f : 1.f),tint);
        }
        r.draw_logo(cx,824,60,sc,.9f,true);
        // Paired speaker perforations stay outside the thumb zones.
        for (float side : {-1.f,1.f}) for (int i = 0; i < 6; ++i) {
            const float x = cx+side*(212+13*i);
            for (int j = 0; j < 4; ++j) {
                const float y = 801+13*j;
                r.draw_rect(x,y+2,6,6,sc.fg.with_alpha(.22f));
                r.draw_rect(x,y,6,6,mix(sc.bg,Color{},.72f));
            }
        }
    }
    for (const auto& b : buttons_) {
        const bool active = pressed(b.id), dir = direction_key(*b.label);
        const float x = ox+b.x, y = oy+b.y;
        const bool circle = b.w == b.h;
        Color ink = sc.bright_fg;
        if (!docked()) {
            const auto edge = active ? sc.accent : sc.bright_fg.with_alpha(.36f);
            r.draw_rect(x-b.w/2,y-b.h/2,b.w,b.h,edge,b.h/2);
            r.draw_rect(x-b.w/2+3,y-b.h/2+3,b.w-6,b.h-6,active ? sc.accent : sc.bg.with_alpha(.58f),b.h/2-3);
            if (active) ink = sc.bg;
        } else if (active || (circle && !dir)) {
            if (dir) r.draw_rect(x-44,y-44,88,88,sc.accent,12);
            ink = sc.bg;
        }
        if (dir) arrow(r,x,y,*b.label,ink);
        else if (r.dpi_scale()<.6f && std::string_view(b.label).size()>4)
            fonts.draw_text(r,FontWeight::Bold,24,b.label,x,y+(active && docked() ? 5 : 0),
                            ink,TextAlign::Center,b.w-10);
        else fonts.draw_text(r,FontWeight::Display,circle ? 86.f : 40.f,b.label,x,
                             y+(active && docked() ? 5 : 0),ink,TextAlign::Center,b.w-18);
    }
}
} // namespace rk
