#pragma once

#include <SDL2/SDL.h>
#include <array>
#include <cstdint>
#include <string_view>
#include <vector>

namespace rk {
enum class Action;
class GlRenderer;
class FontManager;
struct Scheme;

// Virtual launcher coordinates after removing letterbox margins.
struct TouchGesture {
    enum Kind { None, Tap, SwipeLeft, SwipeRight, SwipeUp, SwipeDown } kind = None;
    float x = 0, y = 0;
};

// Normalised SDL finger coordinates, independent of Wayland's output scale.
// Launcher and pause menus use the same navigation strip.
class TouchPad {
public:
    enum class Mode { Library, Play, Pause };
    explicit TouchPad(Mode mode = Mode::Library);
    bool enabled() const { return enabled_; }
    bool visible() const { return visible_; }
    void configure(std::string_view system);
    void resize(int width, int height);
    void set_mode(Mode mode);
    void clear();
    bool handle(const SDL_Event& event, double now, std::vector<Action>& actions, bool& menu);
    void repeat(double now, std::vector<Action>& actions);
    uint16_t read_pad();
    TouchGesture take_gesture() { auto result = gesture_; gesture_ = {}; return result; }
    bool docked() const { return enabled_ && visible_ && mode_ == Mode::Play && width_ >= 1320 && width_ <= 2160; }
    void draw(GlRenderer& renderer, FontManager& fonts, const Scheme& scheme) const;

private:
    struct Button {
        float x, y, w, h;
        const char* label;
        int id;
    };
    struct Finger {
        SDL_TouchID device{};
        SDL_FingerID id{};
        int button = -1;
        uint16_t bits = 0;
        bool active = false;
        bool content = false, dragged = false;
        float start_x = 0, start_y = 0;
        double began = 0;
    };
    void layout();
    uint16_t held() const;
    uint16_t direction(float x, float y) const;
    int hit(float x, float y) const;

    TouchGesture gesture_;
    Mode mode_;
    bool enabled_ = false, visible_ = true, two_buttons_ = false, shoulders_ = true;
    float width_ = 1440, height_ = 1080;
    std::array<Finger, 16> fingers_{};
    std::vector<Button> buttons_;
    uint16_t pulse_ = 0;
    double next_repeat_ = 0;
    static constexpr int kToggle = 16, kMenu = 17;
    static constexpr float kPadX = 205, kPadBottom = 219;
};
} // namespace rk
