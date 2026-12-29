#pragma once

#include <algorithm>
#include <cmath>

namespace rk {

// All distances use the launcher's 1080-high canvas. The selected index
// belongs to the launcher, including when the list is filtered or rescanned.
struct CoverShelf {
    bool enabled = false, grid = false;
    float offset = 0; // fractional cards relative to the selected window
    int last_system = -1, last_count = 0, last_columns = 0;
    bool last_grid = false;

    struct Layout {
        int count, columns, rows, first;
        float pitch, top, height;
        int capacity() const { return columns * rows; }
        int start(int selected) const {
            if (rows > 1) return selected / capacity() * columns;
            return std::clamp(selected - (columns-1)/2, 0, std::max(0,count-columns));
        }
        int item(int column, int row) const {
            return column / columns * capacity() + row * columns + column % columns;
        }
        float drag(float dx) const {
            const int end = start(count-1);
            return std::clamp(-dx / pitch, -float(first), float(end-first));
        }
        int destination(int selected, float dx) const {
            const int sign = dx < 0 ? 1 : -1;
            const int steps = rows > 1 ? capacity() : std::clamp(int(std::round(std::abs(dx)/pitch)),1,columns);
            return std::clamp(selected+sign*steps,0,count-1);
        }
    };

    Layout layout(float width, int count, int selected) const {
        const int available = std::clamp(int(width/340),3,6);
        const int columns = grid ? available : std::min(available,std::max(count,int(std::ceil(width/720))));
        Layout g{count,columns,grid ? 2 : 1,0,(width-76)/columns,grid ? 234.f : 702.f,grid ? 383.f : 330.f};
        g.first = g.start(selected);
        return g;
    }
    void settle(const Layout& g, int system, float decay) {
        if (last_system != system || last_count != g.count || last_columns != g.columns || last_grid != grid)
            offset = 0;
        last_system = system;
        last_count = g.count;
        last_columns = g.columns;
        last_grid = grid;
        offset *= 1-decay;
        if (std::abs(offset) < .003f) offset = 0;
    }
};
} // namespace rk
