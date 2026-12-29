#include "touch.hpp"
#include "libretro.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>

namespace rk {
namespace {
constexpr uint16_t bit(int id) { return static_cast<uint16_t>(1u << id); }
constexpr int up = RETRO_DEVICE_ID_JOYPAD_UP, down = RETRO_DEVICE_ID_JOYPAD_DOWN;
constexpr int left = RETRO_DEVICE_ID_JOYPAD_LEFT, right = RETRO_DEVICE_ID_JOYPAD_RIGHT;

}

TouchPad::TouchPad(Mode mode) : mode_(mode) {
    const char* env = std::getenv("ROMAKASE_TOUCH");
    const std::string_view value = env ? env : "";
    enabled_ = value == "1" || value == "hidden";
    visible_ = value != "hidden";
    if (enabled_) layout();
}

void TouchPad::configure(std::string_view system) {
    two_buttons_ = system == "gb" || system == "gbc" || system == "gba" ||
                   system == "nes" || system == "famicom" || system == "fds";
    shoulders_ = !two_buttons_ || system == "gba";
    if (enabled_) layout();
}

void TouchPad::resize(int w, int h) {
    if (!enabled_ || w <= 0 || h <= 0) return;
    const float unit = 1080.f / std::min(w, h);
    if (width_ == unit * w && height_ == unit * h) return;
    width_ = unit * w;
    height_ = unit * h;
    layout();
}

void TouchPad::set_mode(Mode mode) {
    mode_ = mode;
    if (enabled_) layout();
}

void TouchPad::clear() {
    gesture_ = {};
    fingers_ = {};
    pulse_ = 0;
}

void TouchPad::layout() {
    clear();
    buttons_.clear();
    const float mid = width_ / 2;
    if (mode_ != Mode::Play) return;
    const float inset = docked() ? 96 : mid - 84;
    buttons_.push_back({inset, 64, 150, 82, visible_ ? "Hide" : "Pad", kToggle});
    buttons_.push_back({width_ - inset, 64, 150, 82,
#ifdef RK_NATIVE_TOUCH
        "Exit",
#else
        "Menu",
#endif
        kMenu});
    if (!visible_) return;
    const float y = height_ - kPadBottom;
    buttons_.push_back({kPadX - 104, y, 110, 110, "<", left});
    buttons_.push_back({kPadX + 104, y, 110, 110, ">", right});
    buttons_.push_back({kPadX, y - 104, 110, 110, "^", up});
    buttons_.push_back({kPadX, y + 104, 110, 110, "v", down});
    const float x = width_ - kPadX;
    if (two_buttons_) {
        buttons_.push_back({x + 83, y - 40, 148, 148, "A", RETRO_DEVICE_ID_JOYPAD_A});
        buttons_.push_back({x - 83, y + 40, 148, 148, "B", RETRO_DEVICE_ID_JOYPAD_B});
    } else {
        buttons_.push_back({x + 109, y, 122, 122, "A", RETRO_DEVICE_ID_JOYPAD_A});
        buttons_.push_back({x, y + 109, 122, 122, "B", RETRO_DEVICE_ID_JOYPAD_B});
        buttons_.push_back({x, y - 109, 122, 122, "X", RETRO_DEVICE_ID_JOYPAD_X});
        buttons_.push_back({x - 109, y, 122, 122, "Y", RETRO_DEVICE_ID_JOYPAD_Y});
    }
    if (shoulders_) {
        const float sx = docked() ? 96 : 138, sw = docked() ? 150 : 190;
        buttons_.push_back({sx, y - 239, sw, 92, "L", RETRO_DEVICE_ID_JOYPAD_L});
        buttons_.push_back({width_ - sx, y - 239, sw, 92, "R", RETRO_DEVICE_ID_JOYPAD_R});
    }
    buttons_.push_back({mid - 88, height_ - 76, 158, 82, "Select", RETRO_DEVICE_ID_JOYPAD_SELECT});
    buttons_.push_back({mid + 88, height_ - 76, 158, 82, "Start", RETRO_DEVICE_ID_JOYPAD_START});
}

uint16_t TouchPad::direction(float x, float y) const {
    const float dx = x - kPadX, dy = y - (height_ - kPadBottom);
    const float ax = std::abs(dx), ay = std::abs(dy);
    if (std::max(ax, ay) > 172 || std::max(ax, ay) < 30) return 0;
    uint16_t bits = 0;
    if (ax > ay * 0.45f) bits |= bit(dx < 0 ? left : right);
    if (ay > ax * 0.45f) bits |= bit(dy < 0 ? up : down);
    return bits;
}

int TouchPad::hit(float x, float y) const {
    for (const auto& b : buttons_) {
        const float dx = (x - b.x) * 2 / b.w, dy = (y - b.y) * 2 / b.h;
        if (b.w == b.h ? dx*dx + dy*dy <= 1 : std::max(std::abs(dx), std::abs(dy)) <= 1)
            return b.id;
    }
    return -1;
}

uint16_t TouchPad::held() const {
    uint16_t mask = 0;
    for (const auto& f : fingers_) mask |= f.bits;
    return mask;
}

uint16_t TouchPad::read_pad() {
    // Preserve even a down/up pair delivered between two core polls.
    const uint16_t result = held() | pulse_;
    pulse_ = 0;
    return result;
}

TouchGesture TouchPad::take_gesture() {
    const auto released = gesture_;
    gesture_ = {};
    if (released.kind || mode_ != Mode::Library) return released;
    for (const auto& f : fingers_) {
        if (f.active && f.content && f.dragged && f.began >= 0)
            return {TouchGesture::Drag, f.start_x-std::max(0.f,width_-2560.f)/2,
                    f.start_y-(height_-1080.f)/2, f.dx, f.dy};
    }
    return {};
}

bool TouchPad::handle(const SDL_Event& e, double now, bool& menu) {
    if (!enabled_) return false;
#ifdef RK_SDL3
    if (e.type == SDL_EVENT_WILL_ENTER_BACKGROUND || e.type == SDL_EVENT_DID_ENTER_BACKGROUND ||
        e.type == SDL_EVENT_WINDOW_FOCUS_LOST || e.type == SDL_EVENT_WINDOW_HIDDEN ||
        e.type == SDL_EVENT_WINDOW_MINIMIZED || e.type == SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED ||
        e.type == SDL_EVENT_FINGER_CANCELED) clear();
    constexpr auto press_type = SDL_EVENT_FINGER_DOWN, release_type = SDL_EVENT_FINGER_UP;
    constexpr auto motion_type = SDL_EVENT_FINGER_MOTION;
#else
    if (e.type == SDL_APP_WILLENTERBACKGROUND || e.type == SDL_APP_DIDENTERBACKGROUND ||
        (e.type == SDL_WINDOWEVENT && (e.window.event == SDL_WINDOWEVENT_FOCUS_LOST ||
         e.window.event == SDL_WINDOWEVENT_HIDDEN || e.window.event == SDL_WINDOWEVENT_MINIMIZED ||
         e.window.event == SDL_WINDOWEVENT_SIZE_CHANGED))) clear();
    constexpr auto press_type = SDL_FINGERDOWN, release_type = SDL_FINGERUP, motion_type = SDL_FINGERMOTION;
#endif
    if (e.type != press_type && e.type != motion_type && e.type != release_type) return false;
    const auto& p = e.tfinger;
#ifdef RK_SDL3
    const auto device = p.touchID, finger = p.fingerID;
#else
    const auto device = p.touchId, finger = p.fingerId;
#endif
    auto f = std::find_if(fingers_.begin(), fingers_.end(), [&](const Finger& a) {
        return a.active && a.device == device && a.id == finger;
    });
    const bool press = e.type == press_type;
    if (f == fingers_.end()) {
        if (!press) return true; // Ignore stale motions after focus, mode or layout changes.
        f = std::find_if(fingers_.begin(), fingers_.end(), [](const Finger& a) { return !a.active; });
        if (f == fingers_.end()) return true;
    }
    const float x = p.x * width_, y = p.y * height_;
    if (mode_ != Mode::Play && press) {
        // A second finger must never confirm the first one's choice.
        const bool busy = std::any_of(fingers_.begin(), fingers_.end(), [](auto& a){ return a.active; });
        *f = {device, finger, 0, true, true, false, x, y, now};
        if (busy) {
            for (auto& a : fingers_) if (a.content) a.began = -100;
        }
        return true;
    }
    if (f->content && !press) {
        const float dx = x - f->start_x, dy = y - f->start_y;
        const float ax = std::abs(dx), ay = std::abs(dy);
        f->dx = dx;
        f->dy = dy;
        f->dragged |= std::max(ax, ay) > 24;
        if (e.type != release_type) return true;
        if (f->began >= 0 && !gesture_.kind &&
            (now-f->began < .65 || (mode_ == Mode::Library && f->dragged))) {
            using G = TouchGesture;
            if (!f->dragged) {
                gesture_ = {G::Tap, x - std::max(0.f, width_ - 2560.f) / 2, y - (height_ - 1080.f) / 2};
            } else if (ax >= 96 && ax > ay * 1.6f) {
                gesture_ = {dx < 0 ? G::SwipeLeft : G::SwipeRight,
                            f->start_x-std::max(0.f,width_-2560.f)/2, f->start_y-(height_-1080.f)/2, dx, dy};
            } else if (ay >= 96 && ay > ax * 1.6f) {
                gesture_ = {dy < 0 ? G::SwipeUp : G::SwipeDown,
                            f->start_x-std::max(0.f,width_-2560.f)/2, f->start_y-(height_-1080.f)/2, dx, dy};
            }
        }
        *f = {};
        return true;
    }
    if (e.type == release_type) { *f = {}; return true; }
    const int id = hit(x, y);
    *f = {device, finger, 0, true};
    if (press && id == kToggle) { visible_ = !visible_; layout(); return true; }
    if (press && id == kMenu) { menu = true; clear(); return true; }
    if (!visible_) return true;
    f->bits = direction(x, y);
    if (!f->bits && id >= 0 && id < 16) f->bits = bit(id);
    if (press) pulse_ |= f->bits;
    return true;
}

} // namespace rk
