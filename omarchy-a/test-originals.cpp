// Test-only second hook, loaded AFTER the real overlay. Issue SDL finger
// events and observe gamepad events delivered to the actual game process.
#ifdef RK_SDL3
#include <SDL3/SDL.h>
#else
#include <SDL2/SDL.h>
#endif
#include <dlfcn.h>
#include <cstdio>
#include <cstdlib>
#include <vector>
#include <GLES3/gl3.h>
namespace {
int frame=0;
unsigned down=0;
bool chord=false;
void finger(bool press,int id,float x,float y) {
    SDL_Event e{};
#ifdef RK_SDL3
    e.type=press ? SDL_EVENT_FINGER_DOWN : SDL_EVENT_FINGER_UP;
    e.tfinger.touchID=1;
    e.tfinger.fingerID=id;
#else
    e.type=press ? SDL_FINGERDOWN : SDL_FINGERUP;
    e.tfinger.touchId=1;
    e.tfinger.fingerId=id;
#endif
    e.tfinger.x=x;
    e.tfinger.y=y;
    SDL_PushEvent(&e);
}
void capture(int w,int h) {
    const char* path=std::getenv("CAPTURE");
    if (!path) return;
    auto read=reinterpret_cast<PFNGLREADPIXELSPROC>(SDL_GL_GetProcAddress("glReadPixels"));
    std::vector<unsigned char> data(w*h*4);
    read(0,0,w,h,GL_RGBA,GL_UNSIGNED_BYTE,data.data());
    FILE* f=std::fopen(path,"wb");
    if (!f) std::abort();
    std::fprintf(f,"P6\n%d %d\n255\n",w,h);
    for (int y=h-1;y>=0;--y) for(int x=0;x<w;++x) std::fwrite(&data[(y*w+x)*4],1,3,f);
    std::fclose(f);
}
}
#ifdef RK_SDL3
using Result=bool;
#else
using Result=int;
#endif
Result SDL_PollEvent(SDL_Event* e) {
    static auto next=reinterpret_cast<decltype(&SDL_PollEvent)>(dlsym(RTLD_NEXT,"SDL_PollEvent"));
    Result found=next(e);
    if (!e || !found) return found;
#ifdef RK_SDL3
    if (e->type==SDL_EVENT_GAMEPAD_BUTTON_DOWN || e->type==SDL_EVENT_GAMEPAD_BUTTON_UP) {
        const auto bit=1u << e->gbutton.button;
        if (e->gbutton.down) down|=bit; else down&=~bit;
#else
    if (e->type==SDL_CONTROLLERBUTTONDOWN || e->type==SDL_CONTROLLERBUTTONUP) {
        const auto bit=1u << e->cbutton.button;
        if (e->cbutton.state) down|=bit; else down&=~bit;
#endif
        if ((down & 0x4001)==0x4001) chord=true;
        std::fprintf(stderr,"pad %x\n",down);
    }
    return found;
}
#ifdef RK_SDL3
bool SDL_GL_SwapWindow(SDL_Window* w) {
    int x,y;
    auto size=reinterpret_cast<decltype(&SDL_GetWindowSizeInPixels)>(dlsym(RTLD_NEXT,"SDL_GetWindowSizeInPixels"));
    size(w,&x,&y);
#else
void SDL_GL_SwapWindow(SDL_Window* w) {
    int x,y;
    auto size=reinterpret_cast<decltype(&SDL_GL_GetDrawableSize)>(dlsym(RTLD_NEXT,"SDL_GL_GetDrawableSize"));
    size(w,&x,&y);
#endif
    static auto next=reinterpret_cast<decltype(&SDL_GL_SwapWindow)>(dlsym(RTLD_NEXT,"SDL_GL_SwapWindow"));
    frame++;
    const float width=1080.f*x/y;
    const float edge=width>=1320 && width<=2160 ? 96 : width/2-84;
    if(frame==1) std::fprintf(stderr,"display %d %d\n",x,y);
    int start=std::getenv("WAIT_FRAMES") ? std::atoi(std::getenv("WAIT_FRAMES")) : 4;
    int n=frame-start;
    if(n==0 || n==3) {
        finger(n==0,1,1-96/width,861.f/1080);
        finger(n==0,2,309/width,861.f/1080);
    }
    if(n==3) capture(x,y);
    if(n==6 || n==7) {
        if(n==6 && chord && !down) std::fprintf(stderr,"chord and release OK\n");
        finger(true,3,1-edge/width,64.f/1080);
        finger(false,3,1-edge/width,64.f/1080);
    }
    if(n>17) std::_Exit(33);
    return next(w);
}
