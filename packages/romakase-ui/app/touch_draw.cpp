#include "touch.hpp"
#include "font.hpp"
#include "gl_renderer.hpp"

#include <algorithm>

namespace rk {
namespace {
// Four stepped chevrons match the pixel art and avoid font-dependent arrows.
void arrow(GlRenderer& r, float x, float y, char label, float unit, Color ink) {
    const bool vertical = label == '^' || label == 'v';
    const float sign = label == '>' || label == 'v' ? 1.f : -1.f;
    for (int i = -3; i <= 3; ++i) {
        const float a = (1.5f - std::abs(i)) * sign * unit;
        const float b = i * unit;
        r.draw_rect(x + (vertical ? b : a) - unit * (vertical ? .5f : 1.f),
                    y + (vertical ? a : b) - unit * (vertical ? 1.f : .5f),
                    unit * (vertical ? 1.f : 2.f), unit * (vertical ? 2.f : 1.f), ink);
    }
}
}

void TouchPad::draw(GlRenderer& r, FontManager& fonts, const Scheme& sc) const {
    if (!enabled_) return;
    // The UI letterboxes portrait screens. Extend into the unused margins.
    const float ox = (r.vw() - width_) / 2, oy = (r.vh() - height_) / 2;
    const bool play = mode_ == Mode::Play;
    // Replace the controller hints on landscape displays. Portrait has room
    // for the strip below the letterboxed launcher.
    if (!play) {
        const float strip = height_ <= r.vh() ? 132.f : 100.f;
        r.draw_rect(ox, oy + height_ - strip, width_, strip, sc.bg);
    }
    const uint16_t bits = held();
    if (docked()) {
        const float cx = r.vw() / 2;
        r.draw_logo(cx, 825, 47, sc, .9f, true);
        // One continuous cross. Flat faces batch with the pixel chevrons.
        r.draw_rect(kPadX - 53, height_ - kPadBottom - 53, 106, 106, sc.selection);
    }
    for (const auto& b : buttons_) {
        const bool active = play ? (b.id < 16 && (bits & (1u << b.id))) :
            std::any_of(fingers_.begin(), fingers_.end(), [&](auto& f){ return f.active && f.button == b.id; });
        const float x = ox + b.x, y = oy + b.y;
        const bool direction = play && (b.label[0] == '<' || b.label[0] == '>' || b.label[0] == '^' || b.label[0] == 'v');
        const float radius = b.w == b.h ? b.h / 2 : (play ? b.h / 2 : 16.f);
        const bool accent = play ? (b.label[0] == 'A' && !b.label[1]) : b.id == 8;
        const auto ink = active ? sc.bg : (accent ? sc.accent : sc.bright_fg);
        const auto edge = active ? sc.accent : (accent ? sc.accent : sc.bright_fg).with_alpha(play ? .36f : .24f);
        const auto fill = active ? sc.accent : (play ? sc.bg.with_alpha(.48f) : sc.selection);
        if (docked() && direction) {
            r.draw_rect(x-53, y-53, 106, 106, active ? sc.accent : sc.selection);
        } else if (docked() || !play) {
            const bool primary = accent && !active;
            const Color face = primary ? sc.accent : (active ? sc.bright_fg : sc.selection);
            const float lift = active ? 0.f : 6.f;
            if (lift && play)
                r.draw_rect(x-b.w/2, y-b.h/2+lift, b.w, b.h, mix(face, Color{}, .48f), radius);
            r.draw_rect(x-b.w/2, y-b.h/2, b.w, b.h, face, radius);
        } else {
            r.draw_rect(x-b.w/2, y-b.h/2, b.w, b.h, edge, radius);
            r.draw_rect(x-b.w/2+3, y-b.h/2+3, b.w-6, b.h-6, fill, radius-3);
        }
        if (b.label[0] == '<' || b.label[0] == '>' || b.label[0] == '^' || b.label[0] == 'v') {
            arrow(r, x, y, b.label[0], play ? 6.f : 5.f, ink);
            continue;
        }
        const auto text = (docked() || !play) && (active || accent) ? sc.bg : ink;
        fonts.draw_text(r, FontWeight::Display, b.w == b.h ? 72.f : 42.f, b.label,
                        x, y, text, TextAlign::Center, b.w-10);
    }
}
} // namespace rk
