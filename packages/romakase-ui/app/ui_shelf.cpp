// Optional touch presentation. Keep selection, filtering, per-profile state and
// launch policy in the same launcher that serves keyboards and controllers.
#include "ui.hpp"

#include <algorithm>
#include <cmath>

namespace rk {
namespace {
constexpr const char* magnifier[] = {
    "..####...", ".##..##..", "##....##.", "##....##.", "##....##.",
    ".##..##..", "..#####..", "......##.", ".......##"
};
constexpr const char* previous[] = {
    "....##", "...##.", "..##..", ".##...", "##....", ".##...", "..##..", "...##.", "....##"
};
constexpr const char* next[] = {
    "##....", ".##...", "..##..", "...##.", "....##", "...##.", "..##..", ".##...", "##...."
};
constexpr const char* outline[] = {
    ".##...##.", "####.####", "##.###.##", "##..#..##", ".##...##.", "..##.##..", "...###...", "....#...."
};

// Crop wide captures about their centre. The title and controls are separate
// primitives, so replacing artwork never changes the touch geometry.
void crop(GlRenderer& r, Texture t, float x, float y, float w, float h, float zoom = 1) {
    if (!t.id) return;
    const float ratio = (w*t.height)/(h*t.width);
    const float u = std::min(ratio,1.f)/zoom/2, v = std::min(1/ratio,1.f)/zoom/2;
    r.draw_texture(t.id,x,y,w,h,{1,1,1,1},.5f-u,.5f-v,.5f+u,.5f+v);
}

const std::string& art(const GameEntry& game) {
    return game.box_path.empty() ? game.cover_path : game.box_path;
}
} // namespace

void RomakaseUi::preload_shelf() {
    // Screenshot mode renders a single frame. Only preload the visible page.
    const auto& sys = systems_[selected_sys_];
    const auto& selected = sys.games[filtered_games_[selected_filtered_pos_]];
    const auto g = shelf_.layout(renderer_.vw(),filtered_games_.size(),selected_filtered_pos_);
    const int start = g.first*g.rows;
    textures_.get_sync(scene_path(art_system(sys,&selected).scene),true,true);
    textures_.get_sync(selected.cover_path,false);
    for (int i = start; i < std::min(g.count,start+g.capacity()); ++i) {
        const auto& item = sys.games[filtered_games_[i]];
        if (!textures_.get_sync(art(item),false).id)
            textures_.get_sync(scene_path(art_system(sys,&item).scene),true,true);
    }
}

Action RomakaseUi::shelf_gesture(TouchGesture t) {
    using G = TouchGesture;
    if (t.kind == G::Tap || t.x < 0 || t.x >= renderer_.vw() || t.y < 0 || t.y >= GlRenderer::VH)
        return Action::None;
    const auto g = shelf_.layout(renderer_.vw(),filtered_games_.size(),selected_filtered_pos_);
    const bool horizontal = t.kind == G::SwipeLeft || t.kind == G::SwipeRight;
    if (horizontal && t.y < 116) return t.dx < 0 ? Action::Right : Action::Left;
    if (t.kind == G::Drag) {
        if (t.y >= g.top-20 && std::abs(t.dx) > std::abs(t.dy)*1.6f) shelf_.offset = g.drag(t.dx);
        return Action::None;
    }
    const int step = shelf_.grid ? g.columns : 1;
    const int pos = horizontal ? g.destination(selected_filtered_pos_,t.dx) :
        std::clamp(selected_filtered_pos_+(t.kind == G::SwipeUp ? step : -step),0,g.count-1);
    // Preserve the position under the finger when changing the window's origin.
    shelf_.offset += g.first-g.start(pos);
    select_game(pos,0);
    view_ = ViewMode::Gamelist;
    return Action::None;
}

void RomakaseUi::render_shelf() {
    auto& r = renderer_;
    const auto& sc = scheme();
    const auto& sys = systems_[selected_sys_];
    const float w = r.vw(), mid = w/2;
    const int selected = selected_filtered_pos_;
    const auto g = shelf_.layout(w,filtered_games_.size(),selected);
    const auto& game = sys.games[filtered_games_[selected]];
    const Color black = Color::from_hex(0x090b15), white = Color::from_hex(0xf4f6ff);
    const Color base = mix(sc.bg,black,.38f);
    const bool grid = shelf_.grid;
    const auto text = [&](const std::string& label, float x, float y, float size, Color color,
                          float room, TextAlign align = TextAlign::Left) {
        fonts_.draw_text(r,FontWeight::Display,fonts_.fit_display(size,32,label,room),label,x,y,color,align,room);
    };
    const auto tap = [&](float x, float y, float width, float height, Action a) {
        targets_.push_back({x,y,width,height,[a]{ return a; }});
    };
    const auto fallback = [&](const GameEntry& entry) {
        return textures_.get_async(scene_path(art_system(sys,&entry).scene),true,true);
    };
    r.draw_rect(0,0,w,1080,base);
    if (!grid) {
        auto scene = textures_.get_async(game.cover_path,false,false,true);
        const bool portrait = scene.id && scene.width < scene.height;
        if (!scene.id || portrait) scene = fallback(game);
        const float left = w*.20f, h = 600;
        crop(r,scene,left,0,w-left,h,1.12f);
        r.draw_fade(left,0,w*.47f,h,base,0,true);
        r.draw_fade(0,0,w,245,base.with_alpha(.96f),0);
        r.draw_fade(0,391,w,h-391,base.with_alpha(0),1);
        r.draw_fade(0,0,w*.61f,h,base.with_alpha(.85f),0,true);
        // A portrait box gets an uncropped presentation on top of the system art.
        if (!game.box_path.empty() || portrait) {
            const auto box = textures_.get_async(art(game),false);
            if (box.id && box.height > box.width) {
                const float bw = 418.f*box.width/box.height, bx = w*.74f-bw/2;
                r.draw_rect(bx-9,130,bw+18,436,black.with_alpha(.78f),10);
                r.draw_texture(box.id,bx,139,bw,418,{1,1,1,1});
            }
        }
        const auto& def = art_system(sys,&game);
        std::string meta = game.genre.empty() ? def.tag : game.genre;
        if (!game.players.empty()) meta += "  /  " + game.players + (game.players == "1" ? " player" : " players");
        r.draw_rect(56,202,38,6,sc.accent);
        fonts_.draw_text(r,FontWeight::Bold,26,meta,112,205,white,TextAlign::Left,w*.51f-80);
        const float room = w*.60f;
        const float size = fonts_.fit_display(148,74,game.title,room);
        const auto title = fonts_.wrap(FontWeight::Display,size,game.title,room,2);
        for (size_t i=0; i<title.size(); ++i) {
            const float y = 307+(float(i)-(title.size()-1)*.5f)*78;
            fonts_.draw_text(r,FontWeight::Display,size,title[i],56,y+5,black,TextAlign::Left,room);
            fonts_.draw_text(r,FontWeight::Display,size,title[i],56,y,white,TextAlign::Left,room);
        }
        if (std::abs(shelf_.offset) < .05f) tap(w*.52f,132,w*.48f,430,Action::Accept);
        r.draw_rect(56,424,260,96,mix(sc.accent,black,.50f),22);
        r.draw_rect(56,418,260,96,sc.accent,22);
        draw_icon(r,kPlayIcon,107,466,39,sc.bg);
        text("Play",168,466,62,sc.bg,138);
        tap(56,418,260,102,Action::Accept);
        r.draw_rect(336,418,100,96,black.with_alpha(.79f),22);
        if (game.favorite) draw_icon(r,kHeartIcon,361,466,44,sc.accent);
        else draw_icon(r,outline,361,466,44,white);
        tap(336,418,100,96,Action::ActionY);
    }

    // The same top bar stays in place in both views.
    r.draw_logo(52,66,55,sc);
    const bool multi = systems_.size() > 1;
    const float span = std::min(256.f,w*.21f);
    const auto ink = grid ? sc.bright_fg : white;
    if (multi) {
        draw_icon(r,previous,mid-span+25,66,36,ink);
        draw_icon(r,next,mid+span-47,66,36,ink);
        tap(mid-span-6,16,96,100,Action::Left);
        tap(mid+span-90,16,96,100,Action::Right);
    }
    text(sys.def.id == "romakase" ? "Originals" : sys.def.name,mid,66,52,ink,
         2*span-(multi ? 174 : 0),TextAlign::Center);
    r.draw_rect(w-242,20,90,90,sc.selection.with_alpha(.9f),22);
    draw_icon(r,magnifier,w-218,64,42,ink);
    tap(w-242,20,90,90,Action::ActionX);
    r.draw_rect(w-134,20,90,90,sc.selection.with_alpha(.9f),22);
    for (int i=-1; i<=1; ++i) r.draw_rect(w-110,62+i*14,42,6,ink);
    tap(w-134,20,90,90,Action::Menu);

    const float band = g.top-79;
    text("Library",52,band,56,favorites_only_ ? sc.fg : sc.bright_fg,175);
    const bool can_filter = sys.def.id != "recent" && view_ == ViewMode::Gamelist;
    if (can_filter) {
        text("Favourites",264,band,48,favorites_only_ ? sc.bright_fg : sc.fg,240);
        tap(favorites_only_ ? 40 : 245,band-44,favorites_only_ ? 190 : 263,88,Action::Filter);
    }
    r.draw_rect(favorites_only_ ? 265 : 54,band+35,favorites_only_ ? 200 : 148,5,sc.accent);
    const int divisor = grid ? g.capacity() : 1;
    const int current = selected/divisor+1, total = (g.count+divisor-1)/divisor;
    const std::string index = std::to_string(current) + " / " + std::to_string(total);
    fonts_.draw_text(r,FontWeight::Medium,26,index,w-448,band,sc.fg,TextAlign::Center,194);
    if (total > 1) {
        const float prev = std::max(510.f,w-638);
        draw_icon(r,previous,prev+31,band,30,current > 1 ? sc.bright_fg : sc.muted);
        draw_icon(r,next,w-312,band,30,current < total ? sc.bright_fg : sc.muted);
        const auto advance = [this,divisor,n=g.count](int dir) {
            select_game(std::clamp(selected_filtered_pos_+dir*divisor,0,n-1),0);
            return Action::None;
        };
        if (current > 1) targets_.push_back({prev,band-42,86,84,[advance]{ return advance(-1); }});
        if (current < total) targets_.push_back({w-344,band-42,86,84,[advance]{ return advance(1); }});
    }
    r.draw_rect(w-226,band-38,176,76,sc.selection,18);
    for (int i=0; i<4; ++i) {
        if (grid) r.draw_rect(w-203+i*11,band-14,8,28,sc.bright_fg);
        else r.draw_rect(w-203+(i%2)*19,band-16+(i/2)*19,14,14,sc.bright_fg);
    }
    text(grid ? "Shelf" : "Grid",w-148,band,42,sc.bright_fg,92);
    targets_.push_back({w-226,band-40,176,80,[this] {
        shelf_.grid = !shelf_.grid;
        shelf_.offset = 0;
        return Action::None;
    }});

    // Only the visible cards and any incoming column request textures.
    const float origin = g.first+shelf_.offset;
    for (int col=std::max(0,int(std::floor(origin))); col<int(std::ceil(origin))+g.columns; ++col) {
        const float x = 52+(col-origin)*g.pitch, width = g.pitch-28;
        if (x+width <= 0 || x >= w) continue;
        for (int row=0; row<g.rows; ++row) {
            const int pos = g.item(col,row);
            if (pos >= g.count) break;
            const auto& item = sys.games[filtered_games_[pos]];
            const float y = g.top+row*(g.height+30), h = g.height;
            const bool on = pos == selected;
            auto tex = textures_.get_async(art(item),false);
            if (!tex.id && !item.box_path.empty()) tex = textures_.get_async(item.cover_path,false);
            if (!tex.id) tex = fallback(item);
            const float rim = on ? 8 : 5;
            r.draw_rect(x-rim,y-rim,width+2*rim,h+2*rim,on ? sc.accent : mix(base,sc.fg,.22f),15);
            r.draw_rect(x-2,y-2,width+4,h+4,black,11);
            if (tex.id && tex.width < tex.height) {
                const float scale = std::min((width-12)/tex.width,(h-12)/tex.height);
                const float tw = tex.width*scale, th = tex.height*scale;
                r.draw_texture(tex.id,x+(width-tw)/2,y+(h-th)/2,tw,th,{1,1,1,1});
            } else {
                crop(r,tex,x+5,y+5,width-10,h-10,1.15f);
                r.draw_fade(x+5,y+h*.48f,width-10,h*.52f-5,black.with_alpha(0),1);
                const auto lines = fonts_.wrap(FontWeight::Display,50,item.title,width-40,2);
                for (size_t j=0; j<lines.size(); ++j) {
                    const float cy = y+h-49-(lines.size()-1-j)*46.f;
                    text(lines[j],x+20,cy+3,50,black,width-40);
                    text(lines[j],x+20,cy,50,white,width-40);
                }
            }
            if (item.favorite) {
                r.draw_rect(x+13,y+14,57,54,black.with_alpha(.85f),12);
                draw_icon(r,kHeartIcon,x+25,y+41,30,sc.accent);
            }
            if (std::abs(shelf_.offset) < .05f) targets_.push_back({x,y,width,h,[this,pos,on] {
                if (on && !shelf_.grid) return Action::Accept;
                select_game(pos,0);
                view_ = ViewMode::Gamelist;
                shelf_.grid = false;
                return Action::None;
            }});
        }
    }
}
} // namespace rk
