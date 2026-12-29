// Both engines run in their own processes and own their GL state. Use SDL's
// in-process virtual joystick so the games see their normal controller API.
#include "touch.hpp"
#include "native_touch.hpp"
#include "font.hpp"
#include "gl_renderer.hpp"
#include <cstdlib>
#include <cstring>
#include <dlfcn.h>

namespace rk::native {
namespace {
// This hook is loaded only in the game process, before SDL opens a
// display. Keep the launcher and the desktop on their existing renderer.
const bool a8 = [] {
    const char* value = std::getenv("ROMAKASE_A8");
    if (!value || std::strcmp(value,"1") != 0) return false;
#ifdef RK_SDL3
    // b2d needs gradient sampling that the J96 PowerVR driver rejects.
    // Request Mesa's existing CPU path for b2d only. Forcing Zink here
    // would require a software Vulkan device as well.
    unsetenv("MESA_LOADER_DRIVER_OVERRIDE");
    setenv("LIBGL_ALWAYS_SOFTWARE","1",1);
#endif
    return true;
}();
TouchPad pad(TouchPad::Mode::Play);
SDL_Joystick* stick = nullptr;
bool attach = true;
uint16_t last = 0, latched = 0;
Uint64 confirm = 0;
int frame_w = 0, frame_h = 0;

void connect() {
    SDL_VirtualJoystickDesc d{};
    d.name = "Romakase Touch";
    d.nbuttons = 15;
    d.naxes = 6;
    d.button_mask = (1u << d.nbuttons) - 1;
    d.axis_mask = (1u << d.naxes) - 1;
#ifdef RK_SDL3
    d.version = sizeof d;
    d.type = SDL_JOYSTICK_TYPE_GAMEPAD;
    if (auto id = SDL_AttachVirtualJoystick(&d)) stick = SDL_OpenJoystick(id);
#else
    d.version = SDL_VIRTUAL_JOYSTICK_DESC_VERSION;
    d.type = SDL_JOYSTICK_TYPE_GAMECONTROLLER;
    int index = SDL_JoystickAttachVirtualEx(&d);
    if (index >= 0) stick = SDL_JoystickOpen(index);
#endif
    if (!stick) std::fprintf(stderr,"Romakase virtual controller: %s\n",SDL_GetError());
}

// RetroPad B Y Select Start Up Down Left Right A X L R -> SDL controller indices.
// Both SDL versions have the same first 15 standard buttons. Preserve labels.
void send(uint16_t held) {
    if (!stick || last == held) return;
    constexpr int keys[] = {1,2,4,6,11,12,13,14,0,3,9,10};
    for (int i=0; i<12; ++i) {
        if (!((last^held) & (1<<i))) continue;
#ifdef RK_SDL3
        SDL_SetJoystickVirtualButton(stick,keys[i],held & (1<<i));
#else
        SDL_JoystickSetVirtualButton(stick,keys[i],(held >> i)&1);
#endif
    }
    last = held;
#ifdef RK_SDL3
    SDL_UpdateJoysticks();
#else
    SDL_JoystickUpdate();
#endif
}

// The game may cache bindings even between frames. Restore its state after
// drawing our own quads, including both texture units touched by begin_overlay.
struct State {
    GLint viewport[4], program, vao, vbo, active, tex, sampler[2], draw, read, align, row;
    GLint src, dst, src_a, dst_a, rgb, alpha;
    static constexpr GLenum caps[] = {GL_SCISSOR_TEST, GL_BLEND, GL_CULL_FACE, GL_DEPTH_TEST, GL_STENCIL_TEST};
    bool enabled[5];
    State() {
        for (int i=0;i<5;++i) enabled[i]=glIsEnabled(caps[i]);
        glGetIntegerv(GL_VIEWPORT,viewport);
        glGetIntegerv(GL_CURRENT_PROGRAM,&program);
        glGetIntegerv(GL_VERTEX_ARRAY_BINDING,&vao);
        glGetIntegerv(GL_ARRAY_BUFFER_BINDING,&vbo);
        glGetIntegerv(GL_ACTIVE_TEXTURE,&active);
        glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&draw);
        glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING,&read);
        glGetIntegerv(GL_UNPACK_ALIGNMENT,&align);
        glGetIntegerv(GL_UNPACK_ROW_LENGTH,&row);
        glGetIntegerv(GL_BLEND_SRC_RGB,&src);
        glGetIntegerv(GL_BLEND_DST_RGB,&dst);
        glGetIntegerv(GL_BLEND_SRC_ALPHA,&src_a);
        glGetIntegerv(GL_BLEND_DST_ALPHA,&dst_a);
        glGetIntegerv(GL_BLEND_EQUATION_RGB,&rgb);
        glGetIntegerv(GL_BLEND_EQUATION_ALPHA,&alpha);
        glActiveTexture(GL_TEXTURE1);
        glGetIntegerv(GL_SAMPLER_BINDING,&sampler[1]);
        glActiveTexture(GL_TEXTURE0);
        glGetIntegerv(GL_SAMPLER_BINDING,&sampler[0]);
        glGetIntegerv(GL_TEXTURE_BINDING_2D,&tex);
        glPixelStorei(GL_UNPACK_ROW_LENGTH,0);
        glPixelStorei(GL_UNPACK_ALIGNMENT,1);
    }
    ~State() {
        for (int i=0;i<5;++i) (enabled[i] ? glEnable : glDisable)(caps[i]);
        glViewport(viewport[0],viewport[1],viewport[2],viewport[3]);
        glUseProgram(program);
        glBindVertexArray(vao);
        glBindBuffer(GL_ARRAY_BUFFER,vbo);
        glBindFramebuffer(GL_DRAW_FRAMEBUFFER,draw);
        glBindFramebuffer(GL_READ_FRAMEBUFFER,read);
        glBindTexture(GL_TEXTURE_2D,tex);
        glBindSampler(0,sampler[0]);
        glBindSampler(1,sampler[1]);
        glActiveTexture(active);
        glPixelStorei(GL_UNPACK_ALIGNMENT,align);
        glPixelStorei(GL_UNPACK_ROW_LENGTH,row);
        glBlendFuncSeparate(src,dst,src_a,dst_a);
        static auto eq = reinterpret_cast<PFNGLBLENDEQUATIONSEPARATEPROC>(SDL_GL_GetProcAddress("glBlendEquationSeparate"));
        eq(rgb,alpha);
    }
};

struct Overlay {
    GlRenderer r;
    FontManager fonts;
    GLuint screen = 0;
    int tw = 0, th = 0;
    const Scheme sc{"tokyo","Tokyo Night",Color::from_hex(0x12131e),Color::from_hex(0xa9b1d6),
        Color::from_hex(0xe4e9ff),Color{},Color{},Color::from_hex(0x7aa2f7),Color::from_hex(0x282e46)};
    void draw(int w,int h) {
        r.begin_overlay(w,h);
        fonts.set_dpi_scale(r.dpi_scale());
        int sw = frame_w ? std::min(w,frame_w) : w, sh = frame_h ? std::min(h,frame_h) : h;
        if (pad.docked() || sw != w || sh != h) {
            // One GPU copy. Never read pixels back to the CPU.
            if (!screen) glGenTextures(1,&screen);
            glBindTexture(GL_TEXTURE_2D,screen);
            if (sw!=tw || sh!=th) {
                tw=sw; th=sh;
                glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,tw,th,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);
                // The game's back buffer is a finished picture. Its alpha may
                // be zero, even where its RGB is valid.
                glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_SWIZZLE_A,GL_ONE);
                glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
                glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
                glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
                glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
            }
            static auto copy = reinterpret_cast<PFNGLCOPYTEXSUBIMAGE2DPROC>(SDL_GL_GetProcAddress("glCopyTexSubImage2D"));
            copy(GL_TEXTURE_2D,0,0,0,0,0,sw,sh);
            const float vw = w/r.dpi_scale(), vh = h/r.dpi_scale();
            const float k = pad.docked() ? std::min((vw-368)/sw,662.f/sh) : std::min(vw/sw,vh/sh);
            const float x=(r.vw()-sw*k)/2, y=(pad.docked()?694.f:r.vh())/2-sh*k/2;
            // Batch the margins and the bezel as solid strips. Avoid shading
            // the game area twice before covering it with the opaque picture.
            const float left=(r.vw()-vw)/2, top=(r.vh()-vh)/2;
            const float width=sw*k, height=sh*k;
            const float right=x+width, bottom=y+height;
            glDisable(GL_BLEND);
            if (y>top) r.draw_rect(left,top,vw,y-top,sc.bg);
            if (bottom<top+vh) r.draw_rect(left,bottom,vw,top+vh-bottom,sc.bg);
            if (x>left) r.draw_rect(left,y,x-left,height,sc.bg);
            if (right<left+vw) r.draw_rect(right,y,left+vw-right,height,sc.bg);
            r.draw_rect_outline(x-7,y-7,width+14,height+14,7,sc.selection);
            r.draw_texture(screen,x,y,width,height,{1,1,1,1},0,1,1,0);
            r.flush_batch();
            glEnable(GL_BLEND);
        }
        pad.draw(r,fonts,sc);
        if (const char* text=std::getenv("ROMAKASE_GAME_HINT"); text && pad.docked()) {
            const float room=r.vw()-760;
            const bool small = r.dpi_scale() < .6f;
            const auto face = small ? FontWeight::Medium : FontWeight::Display;
            const float available = small ? r.vw()-580 : room;
            float size = small ? 26.f : fonts.fit_display(38,27,text,room);
            while (small && size>18 && fonts.measure_width(face,size,text)>available) size-=1;
            fonts.draw_text(r,face,size,text,r.vw()/2,733,sc.fg,TextAlign::Center,available);
        }
        if (confirm > SDL_GetTicks()) {
            r.draw_rect(r.vw()/2-218,130,436,80,sc.bg,18);
            fonts.draw_text(r,FontWeight::Display,42,r.dpi_scale()<.6f ? "Tap Exit again" : "Tap Exit again to quit",r.vw()/2,170,
                            sc.bright_fg,TextAlign::Center,410);
        }
        r.end_frame();
    }
};
} // namespace

bool compact() { return a8; }

void pump() {
    if (!pad.enabled() || !attach || !SDL_WasInit(SDL_INIT_JOYSTICK)) return;
    attach=false;
    connect();
}

void event(const SDL_Event& e) {
    if (!pad.enabled()) return;
    bool exit=false;
    const auto now=SDL_GetTicks();
    const bool touch=pad.handle(e,now*.001,exit);
    if (exit) {
        if (confirm > now) {
            SDL_Event quit{};
#ifdef RK_SDL3
            quit.type=SDL_EVENT_QUIT;
#else
            quit.type=SDL_QUIT;
#endif
            SDL_PushEvent(&quit);
            confirm=0;
        } else confirm=now+2000;
    } else if (touch) {
#ifdef RK_SDL3
        if (e.type==SDL_EVENT_FINGER_DOWN) confirm=0;
#else
        if (e.type==SDL_FINGERDOWN) confirm=0;
#endif
    }
    if (!touch) {
#ifdef RK_SDL3
        if (e.type == SDL_EVENT_WINDOW_FOCUS_LOST || e.type == SDL_EVENT_FINGER_CANCELED ||
            e.type == SDL_EVENT_WINDOW_HIDDEN || e.type == SDL_EVENT_WINDOW_MINIMIZED ||
            e.type == SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED || e.type == SDL_EVENT_WILL_ENTER_BACKGROUND) {
#else
        if ((e.type==SDL_WINDOWEVENT && (e.window.event==SDL_WINDOWEVENT_FOCUS_LOST ||
            e.window.event==SDL_WINDOWEVENT_HIDDEN || e.window.event==SDL_WINDOWEVENT_MINIMIZED ||
            e.window.event==SDL_WINDOWEVENT_SIZE_CHANGED)) || e.type==SDL_APP_WILLENTERBACKGROUND) {
#endif
            confirm=0; latched=0; send(0);
        }
        return;
    }
    // Keep a rapid tap visible until the next actual frame boundary.
    latched |= pad.read_pad();
    if (!pad.visible() || exit) latched=0;
    send(latched);
}

void pixels(int* w,int* h) {
    if (!w || !h || !pad.enabled() || *w<=0 || *h<=0) return;
    // Limit native fill rate independently of the desktop resolution.
    if (a8 && *w>*h) {
#ifdef RK_SDL3
        if (*w>=384 && *h>=216) { *w=384; *h=216; }
#else
        // Match the pixel-art canvas without resampling the text.
        if (*w>=480 && *h>=272) { *w=480; *h=272; }
#endif
    } else if (*w>*h && *w>=960 && *h>=540) { *w=960; *h=540; }
    frame_w=*w; frame_h=*h;
}

void present(SDL_Window* window) {
    if (!pad.enabled()) return;
    int w=0,h=0;
#ifdef RK_SDL3
    static auto real = reinterpret_cast<decltype(&SDL_GetWindowSizeInPixels)>(dlsym(RTLD_NEXT,"SDL_GetWindowSizeInPixels"));
    real(window,&w,&h);
#else
    static auto real = reinterpret_cast<decltype(&SDL_GL_GetDrawableSize)>(dlsym(RTLD_NEXT,"SDL_GL_GetDrawableSize"));
    real(window,&w,&h);
#endif
    if (w<=0 || h<=0) return;
    pad.resize(w,h);
    latched=0;
    send(pad.read_pad());
    static const bool loaded=[] {
        auto get=reinterpret_cast<PFNGLGETSTRINGPROC>(SDL_GL_GetProcAddress("glGetString"));
        const char* version=get ? reinterpret_cast<const char*>(get(GL_VERSION)) : nullptr;
        if (const char* dbg=std::getenv("ROMAKASE_DEBUG"); dbg && *dbg && std::strcmp(dbg,"0")!=0) {
            const char* renderer=get ? reinterpret_cast<const char*>(get(GL_RENDERER)) : nullptr;
            std::fprintf(stderr,"Romakase touch: %s | %s\n",
                         version ? version : "unknown",renderer ? renderer : "unknown");
        }
        return version && gl::load(std::strstr(version,"OpenGL ES")!=nullptr);
    }();
    if (!loaded) return;
    State saved;
    // The engine tears its context down before static destructors. Own the GL
    // resources for exactly the lifetime of this single-game process.
    static Overlay* overlay=[]() -> Overlay* {
        auto view=new Overlay;
        const char* path=std::getenv("ROMAKASE_FONTS");
        if (view->r.init(true) && view->fonts.init(path ? path : "")) return view;
        std::fprintf(stderr,"Romakase: cannot initialise native touch overlay\n");
        delete view;
        return nullptr;
    }();
    if (overlay) overlay->draw(w,h);
}
} // namespace rk::native
