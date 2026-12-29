#include "core_input.hpp"
#include "cover_shelf.hpp"
#include <cstdio>
#include <cstdlib>

using namespace rk;
#define CHECK(expr) do { if (!(expr)) { std::fprintf(stderr, "line %d: %s\n", __LINE__, #expr); std::exit(1); } } while (0)

static void finger(Uint32 type, SDL_FingerID id, float x, float y, float w = 1440, float h = 1080) {
    SDL_Event e{};
    e.type = type;
    e.tfinger.fingerId = id;
    e.tfinger.touchId = 7;
    e.tfinger.x = x / w;
    e.tfinger.y = y / h;
    CHECK(SDL_PushEvent(&e) == 1);
}

int main() {
    CHECK(SDL_Init(SDL_INIT_EVENTS | SDL_INIT_GAMECONTROLLER) == 0);
    std::vector<Action> actions;
    SDL_setenv("ROMAKASE_TOUCH", "hidden", 1);
    TouchPad hidden(TouchPad::Mode::Play);
    CHECK(hidden.enabled() && !hidden.visible());
    SDL_setenv("ROMAKASE_TOUCH", "0", 1);
    InputManager off;
    finger(SDL_FINGERDOWN, 0, 1368, 1030);
    off.poll(0, actions);
    CHECK(actions.empty() && !off.touch.enabled());

    SDL_setenv("ROMAKASE_TOUCH", "1", 1);
    InputManager library;
    library.touch.resize(2048, 1536);
    finger(SDL_FINGERDOWN, 0, 1360, 1030);
    finger(SDL_FINGERUP, 0, 1360, 1030);
    CHECK(library.poll(1, actions) && actions.empty());
    auto bottom = library.touch.take_gesture();
    CHECK(bottom.kind == TouchGesture::Tap && bottom.y == 1030);
    finger(SDL_FINGERDOWN, 1, 400, 1030);
    library.poll(2, actions);
    library.poll(2.8, actions);
    CHECK(actions.empty());
    finger(SDL_FINGERUP, 1, 400, 1030);
    library.poll(2.9, actions);
    CHECK(!library.touch.take_gesture().kind);
    library.flush();
    library.poll(3, actions);
    CHECK(actions.empty());

    // Content activates only on release. A drag back to its start is not a tap.
    finger(SDL_FINGERDOWN, 2, 210, 320);
    library.poll(3.1, actions);
    CHECK(!library.touch.take_gesture().kind);
    finger(SDL_FINGERUP, 2, 210, 320);
    library.poll(3.2, actions);
    auto tap = library.touch.take_gesture();
    CHECK(tap.kind == TouchGesture::Tap && tap.x == 210 && tap.y == 320);
    CHECK(!library.touch.take_gesture().kind);
    finger(SDL_FINGERDOWN, 3, 300, 400);
    finger(SDL_FINGERMOTION, 3, 100, 400);
    finger(SDL_FINGERUP, 3, 300, 400);
    library.poll(3.3, actions);
    CHECK(!library.touch.take_gesture().kind);
    finger(SDL_FINGERDOWN, 4, 350, 400);
    finger(SDL_FINGERUP, 4, 120, 410);
    library.poll(3.4, actions);
    CHECK(library.touch.take_gesture().kind == TouchGesture::SwipeLeft);
    library.touch.resize(1536, 2048);
    finger(SDL_FINGERDOWN, 5, 300, 380, 1080, 1440);
    finger(SDL_FINGERUP, 5, 300, 380, 1080, 1440);
    library.poll(3.5, actions);
    tap = library.touch.take_gesture();
    CHECK(tap.kind == TouchGesture::Tap && std::abs(tap.y - 200) < .01);
    finger(SDL_FINGERDOWN, 6, 300, 400);
    finger(SDL_FINGERDOWN, 7, 300, 400);
    finger(SDL_FINGERUP, 6, 300, 400);
    finger(SDL_FINGERUP, 7, 300, 400);
    library.poll(3.6, actions);
    CHECK(!library.touch.take_gesture().kind);

    // Drag tracks the held contact even when there is no new motion this frame.
    library.touch.resize(2048,1536);
    finger(SDL_FINGERDOWN, 8, 920, 800);
    finger(SDL_FINGERMOTION, 8, 610, 800);
    library.poll(4, actions);
    auto drag = library.touch.take_gesture();
    CHECK(drag.kind == TouchGesture::Drag && std::abs(drag.dx+310) < .1f);
    CHECK(library.touch.take_gesture().kind == TouchGesture::Drag);
    finger(SDL_FINGERUP, 8, 490, 800);
    library.poll(5, actions);
    auto released = library.touch.take_gesture();
    CHECK(released.kind == TouchGesture::SwipeLeft && std::abs(released.dx+430) < .1f);
    CHECK(!library.touch.take_gesture().kind);
    CoverShelf shelf;
    auto g = shelf.layout(1440,26,0);
    CHECK(g.columns == 4 && g.rows == 1 && g.destination(0,430) == 0);
    CHECK(g.destination(0,released.dx) == 1 && g.destination(0,-700) == 2);
    CHECK(g.drag(-g.pitch) == 1 && g.drag(g.pitch) == 0);
    shelf.grid = true;
    g = shelf.layout(1440,26,8);
    CHECK(g.first == 4 && g.item(4,0) == 8 && g.item(7,1) == 15);
    CHECK(g.destination(8,-180) == 16 && g.destination(23,-180) == 25);
    for (bool grid : {false,true}) {
        shelf.grid = grid;
        for (float w : {1080.f,1440.f,1920.f,2560.f}) {
            for (int n=1; n<=50; ++n) for (int i=0; i<n; ++i) {
                auto layout = shelf.layout(w,n,i);
                int occurrences = 0;
                for (int c=layout.first; c<layout.first+layout.columns; ++c)
                    for (int r=0; r<layout.rows; ++r) occurrences += layout.item(c,r) == i;
                CHECK(occurrences == 1);
            }
        }
    }

    PlayerConfig cfg;
    cfg.system_id = "gba";
    CoreInput pad;
    pad.init(cfg, true);
    pad.touch.resize(2048, 1536);
    HotkeyState hot;
    double now = 3;
    auto poll = [&] {
        pad.poll(now += .02, hot, actions);
        return pad.query_state(0, RETRO_DEVICE_JOYPAD, 0, RETRO_DEVICE_ID_JOYPAD_MASK);
    };
    constexpr int a = 1 << RETRO_DEVICE_ID_JOYPAD_A, b = 1 << RETRO_DEVICE_ID_JOYPAD_B;
    constexpr int right = 1 << RETRO_DEVICE_ID_JOYPAD_RIGHT, up = 1 << RETRO_DEVICE_ID_JOYPAD_UP;
    finger(SDL_FINGERDOWN, 0, 309, 861);
    finger(SDL_FINGERDOWN, 1, 1318, 821);
    finger(SDL_FINGERDOWN, 2, 1152, 901);
    CHECK(poll() == (right | a | b));
    CHECK(pad.query_state(1, RETRO_DEVICE_JOYPAD, 0, RETRO_DEVICE_ID_JOYPAD_A) == 0);
    finger(SDL_FINGERMOTION, 0, 300, 760);
    finger(SDL_FINGERUP, 2, 1152, 901);
    CHECK(poll() == (right | up | a));
    finger(SDL_FINGERDOWN, 3, 1318, 821);
    finger(SDL_FINGERUP, 1, 1318, 821);
    finger(SDL_FINGERMOTION, 0, 205, 861);
    CHECK(poll() == a && poll() == a);
    SDL_Event focus{};
    focus.type = SDL_WINDOWEVENT;
    focus.window.event = SDL_WINDOWEVENT_FOCUS_LOST;
    CHECK(SDL_PushEvent(&focus) == 1);
    finger(SDL_FINGERMOTION, 3, 1318, 821);
    CHECK(poll() == 0);
    finger(SDL_FINGERDOWN, 0, 1152, 901);
    finger(SDL_FINGERUP, 0, 1152, 901);
    CHECK(poll() == b && poll() == 0);
    finger(SDL_FINGERDOWN, 1, 632, 1004);
    finger(SDL_FINGERDOWN, 2, 808, 1004);
    CHECK(poll() == 12 && !hot.quit);
    CHECK(pad.touch.docked());
    finger(SDL_FINGERDOWN, 3, 96, 64);
    CHECK(poll() == 0 && !pad.touch.visible());
    finger(SDL_FINGERDOWN, 4, 1318, 821);
    CHECK(poll() == 0);
    finger(SDL_FINGERDOWN, 5, 804, 64);
    CHECK(poll() == 0 && hot.menu_toggle);
    pad.set_menu_open(true);
    finger(SDL_FINGERDOWN, 6, 1360, 1030);
    CHECK(poll() == 0 && actions.empty());
    finger(SDL_FINGERUP, 6, 1360, 1030);
    CHECK(poll() == 0 && actions.empty() && !hot.menu_toggle);
    CHECK(pad.touch.take_gesture().kind == TouchGesture::Tap);
    finger(SDL_FINGERDOWN, 7, 1040, 1030);
    finger(SDL_FINGERUP, 7, 720, 1030);
    CHECK(poll() == 0 && actions.empty() && !hot.menu_toggle);
    CHECK(pad.touch.take_gesture().kind == TouchGesture::SwipeLeft);
    pad.set_menu_open(false);
    finger(SDL_FINGERDOWN, 7, 636, 64);
    CHECK(poll() == 0 && pad.touch.visible());
    finger(SDL_FINGERDOWN, 8, 138, 622);
    finger(SDL_FINGERDOWN, 9, 1302, 622);
    CHECK(poll() == 3072);
    pad.touch.resize(1536, 2048);
    CHECK(poll() == 0);
    finger(SDL_FINGERDOWN, 5, 958, 1181, 1080, 1440);
    CHECK(poll() == a);
    pad.touch.configure("snes");
    finger(SDL_FINGERDOWN, 6, 875, 1112, 1080, 1440);
    CHECK(poll() == (1 << RETRO_DEVICE_ID_JOYPAD_X));
    pad.shutdown();
    SDL_Quit();
    std::puts("Touch input OK");
}
