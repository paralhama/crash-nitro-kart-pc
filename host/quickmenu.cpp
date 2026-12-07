#include "quickmenu.hpp"

#include "keymap.hpp"
#include "ps2/os.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace quickmenu {
namespace {

// The font: 5 x 8 pixels per letter, printable ASCII (32 to 126), drawn for this project (no font file, no licence to carry). One letter a
// line, its 8 rows from the top separated by spaces, '#' a lit pixel. Capitals and digits use rows 0 to 6; row 7 is for the tails of
// g, j, p, q, y and the comma.
constexpr const char *kFont[95] = {
    "..... ..... ..... ..... ..... ..... ..... .....",  // space
    "..#.. ..#.. ..#.. ..#.. ..#.. ..... ..#.. .....",  // !
    ".#.#. .#.#. ..... ..... ..... ..... ..... .....",  // "
    ".#.#. .#.#. ##### .#.#. ##### .#.#. .#.#. .....",  // #
    "..#.. .#### #.#.. .###. ..#.# ####. ..#.. .....",  // $
    "##... ##..# ...#. ..#.. .#... #..## ...## .....",  // %
    ".##.. #..#. #.#.. .#... #.#.# #..#. .##.# .....",  // &
    "..#.. ..#.. ..... ..... ..... ..... ..... .....",  // '
    "...#. ..#.. .#... .#... .#... ..#.. ...#. .....",  // (
    ".#... ..#.. ...#. ...#. ...#. ..#.. .#... .....",  // )
    "..... ..#.. #.#.# .###. #.#.# ..#.. ..... .....",  // *
    "..... ..#.. ..#.. ##### ..#.. ..#.. ..... .....",  // +
    "..... ..... ..... ..... ..... .##.. ..#.. .#...",  // ,
    "..... ..... ..... ##### ..... ..... ..... .....",  // -
    "..... ..... ..... ..... ..... .##.. .##.. .....",  // .
    "..... ....# ...#. ..#.. .#... #.... ..... .....",  // /
    ".###. #...# #..## #.#.# ##..# #...# .###. .....",  // 0
    "..#.. .##.. ..#.. ..#.. ..#.. ..#.. .###. .....",  // 1
    ".###. #...# ....# ...#. ..#.. .#... ##### .....",  // 2
    "##### ...#. ..#.. ...#. ....# #...# .###. .....",  // 3
    "...#. ..##. .#.#. #..#. ##### ...#. ...#. .....",  // 4
    "##### #.... ####. ....# ....# #...# .###. .....",  // 5
    "..##. .#... #.... ####. #...# #...# .###. .....",  // 6
    "##### ....# ...#. ..#.. .#... .#... .#... .....",  // 7
    ".###. #...# #...# .###. #...# #...# .###. .....",  // 8
    ".###. #...# #...# .#### ....# ...#. .##.. .....",  // 9
    "..... .##.. .##.. ..... .##.. .##.. ..... .....",  // :
    "..... .##.. .##.. ..... .##.. ..#.. .#... .....",  // ;
    "...#. ..#.. .#... #.... .#... ..#.. ...#. .....",  // <
    "..... ..... ##### ..... ##### ..... ..... .....",  // =
    ".#... ..#.. ...#. ....# ...#. ..#.. .#... .....",  // >
    ".###. #...# ....# ...#. ..#.. ..... ..#.. .....",  // ?
    ".###. #...# ....# .##.# #.#.# #.#.# .###. .....",  // @
    ".###. #...# #...# ##### #...# #...# #...# .....",  // A
    "####. #...# #...# ####. #...# #...# ####. .....",  // B
    ".###. #...# #.... #.... #.... #...# .###. .....",  // C
    "####. #...# #...# #...# #...# #...# ####. .....",  // D
    "##### #.... #.... ####. #.... #.... ##### .....",  // E
    "##### #.... #.... ####. #.... #.... #.... .....",  // F
    ".###. #...# #.... #.### #...# #...# .#### .....",  // G
    "#...# #...# #...# ##### #...# #...# #...# .....",  // H
    ".###. ..#.. ..#.. ..#.. ..#.. ..#.. .###. .....",  // I
    "..### ...#. ...#. ...#. ...#. #..#. .##.. .....",  // J
    "#...# #..#. #.#.. ##... #.#.. #..#. #...# .....",  // K
    "#.... #.... #.... #.... #.... #.... ##### .....",  // L
    "#...# ##.## #.#.# #.#.# #...# #...# #...# .....",  // M
    "#...# #...# ##..# #.#.# #..## #...# #...# .....",  // N
    ".###. #...# #...# #...# #...# #...# .###. .....",  // O
    "####. #...# #...# ####. #.... #.... #.... .....",  // P
    ".###. #...# #...# #...# #.#.# #..#. .##.# .....",  // Q
    "####. #...# #...# ####. #.#.. #..#. #...# .....",  // R
    ".#### #.... #.... .###. ....# ....# ####. .....",  // S
    "##### ..#.. ..#.. ..#.. ..#.. ..#.. ..#.. .....",  // T
    "#...# #...# #...# #...# #...# #...# .###. .....",  // U
    "#...# #...# #...# #...# #...# .#.#. ..#.. .....",  // V
    "#...# #...# #...# #.#.# #.#.# #.#.# .#.#. .....",  // W
    "#...# #...# .#.#. ..#.. .#.#. #...# #...# .....",  // X
    "#...# #...# .#.#. ..#.. ..#.. ..#.. ..#.. .....",  // Y
    "##### ....# ...#. ..#.. .#... #.... ##### .....",  // Z
    ".###. .#... .#... .#... .#... .#... .###. .....",  // [
    "..... #.... .#... ..#.. ...#. ....# ..... .....",  // backslash
    ".###. ...#. ...#. ...#. ...#. ...#. .###. .....",  // ]
    "..#.. .#.#. #...# ..... ..... ..... ..... .....",  // ^
    "..... ..... ..... ..... ..... ..... ##### .....",  // _
    ".#... ..#.. ..... ..... ..... ..... ..... .....",  // `
    "..... ..... .###. ....# .#### #...# .#### .....",  // a
    "#.... #.... #.##. ##..# #...# #...# ####. .....",  // b
    "..... ..... .###. #.... #.... #...# .###. .....",  // c
    "....# ....# .##.# #..## #...# #...# .#### .....",  // d
    "..... ..... .###. #...# ##### #.... .###. .....",  // e
    "..##. .#..# .#... ###.. .#... .#... .#... .....",  // f
    "..... ..... .#### #...# #...# .#### ....# .###.",  // g
    "#.... #.... #.##. ##..# #...# #...# #...# .....",  // h
    "..#.. ..... .##.. ..#.. ..#.. ..#.. .###. .....",  // i
    "...#. ..... ..##. ...#. ...#. ...#. #..#. .##..",  // j
    "#.... #.... #..#. #.#.. ##... #.#.. #..#. .....",  // k
    ".##.. ..#.. ..#.. ..#.. ..#.. ..#.. .###. .....",  // l
    "..... ..... ##.#. #.#.# #.#.# #.#.# #.#.# .....",  // m
    "..... ..... #.##. ##..# #...# #...# #...# .....",  // n
    "..... ..... .###. #...# #...# #...# .###. .....",  // o
    "..... ..... ####. #...# #...# ####. #.... #....",  // p
    "..... ..... .#### #...# #...# .#### ....# ....#",  // q
    "..... ..... #.##. ##..# #.... #.... #.... .....",  // r
    "..... ..... .###. #.... .###. ....# ####. .....",  // s
    ".#... .#... ###.. .#... .#... .#..# ..##. .....",  // t
    "..... ..... #...# #...# #...# #..## .##.# .....",  // u
    "..... ..... #...# #...# #...# .#.#. ..#.. .....",  // v
    "..... ..... #...# #...# #.#.# #.#.# .#.#. .....",  // w
    "..... ..... #...# .#.#. ..#.. .#.#. #...# .....",  // x
    "..... ..... #...# #...# #...# .#### ....# .###.",  // y
    "..... ..... ##### ...#. ..#.. .#... ##### .....",  // z
    "...#. ..#.. ..#.. .#... ..#.. ..#.. ...#. .....",  // {
    "..#.. ..#.. ..#.. ..#.. ..#.. ..#.. ..#.. .....",  // |
    ".#... ..#.. ..#.. ...#. ..#.. ..#.. .#... .....",  // }
    "..... ..... .#... #.#.# ...#. ..... ..... .....",  // ~
};

constexpr int kEntries = 12;
constexpr Command kCommands[kEntries] = {Command::resume,   Command::save,       Command::load, Command::look,        Command::scale,
                                         Command::sharp_2d, Command::widescreen, Command::cutscenes, Command::info,    Command::fullscreen,
                                         Command::change_keys, Command::quit};
// the program's key for the same thing, shown dim at the right end of the entry
constexpr const char *kKeys[kEntries] = {"F1", "F5", "F8", "F2", "", "", "", "", "", "F11", "", ""};
constexpr int kKeysPageChars = 58;

constexpr std::uint32_t rgba(int r, int g, int b, int a) {
    return static_cast<std::uint32_t>(r) | static_cast<std::uint32_t>(g) << 8 | static_cast<std::uint32_t>(b) << 16 | static_cast<std::uint32_t>(a) << 24;
}
constexpr std::uint32_t kPanel = rgba(12, 14, 20, 250), kFrame = rgba(96, 104, 124, 255), kTitle = rgba(240, 200, 110, 255),
                        kText = rgba(226, 229, 236, 255), kBar = rgba(236, 190, 88, 248), kBarText = rgba(16, 16, 20, 255),
                        kDim = rgba(140, 146, 162, 255), kBarDim = rgba(84, 62, 24, 255),
                        kMapped = rgba(166, 96, 255, 255),    // a button that has a key in keys.ini (purple)
                        kPressed = rgba(64, 224, 112, 255),   // a button the pad is pressing right now (green)
                        kUnmapped = rgba(255, 148, 32, 255),  // the dim half of a waiting mark
                        kBlink = rgba(255, 56, 56, 255),      // the mark of the line that waits for its key (blinks orange and red)
                        kHover = rgba(250, 250, 255, 255),    // the mark under the pointer turns white: click it to change that key
                        kNoKey = rgba(220, 60, 60, 255);      // a button with no key: a red X where the purple ball would be

struct Canvas {
    Picture &p;
    void fill(int x, int y, int w, int h, std::uint32_t color) {
        const int x0 = std::max(0, x), y0 = std::max(0, y), x1 = std::min(p.width, x + w), y1 = std::min(p.height, y + h);
        for (int j = y0; j < y1; ++j) std::fill(p.rgba.begin() + j * p.width + x0, p.rgba.begin() + j * p.width + x1, color);
    }
    // A cross of radius r: the mark of a button that has no key.
    void cross(int cx, int cy, int r, int thick, std::uint32_t color) {
        for (int j = -r; j <= r; ++j)
            for (int i = -r; i <= r; ++i) {
                if (i * i + j * j > r * r) continue;
                if (std::min(std::abs(i - j), std::abs(i + j)) >= thick) continue;
                const int x = cx + i, y = cy + j;
                if (x < 0 || y < 0 || x >= p.width || y >= p.height) continue;
                p.rgba[static_cast<std::size_t>(y) * p.width + x] = color;
            }
    }
    // The outline of a box `thick` pixels wide, drawn inside it: the green frame round a controller line.
    void outline(int x, int y, int w, int h, int thick, std::uint32_t color) {
        if (w <= 0 || h <= 0 || thick <= 0) return;
        fill(x, y, w, thick, color);
        fill(x, y + h - thick, w, thick, color);
        fill(x, y + thick, thick, h - 2 * thick, color);
        fill(x + w - thick, y + thick, thick, h - 2 * thick, color);
    }
    // one letter is 5 x 8 pixels of the font, each `s` x `s` screen pixels; a letter is 6 font pixels wide with its gap
    void text(int x, int y, int s, const std::string &line, std::uint32_t color) {
        for (unsigned char c : line) {
            const char *glyph = kFont[(c >= 32 && c <= 126 ? c : '?') - 32];
            for (int row = 0; row < 8; ++row)
                for (int col = 0; col < 5; ++col)
                    if (glyph[row * 6 + col] == '#') fill(x + col * s, y + row * s, s, s, color);
            x += 6 * s;
        }
    }
    // The picture, scaled into a box (nearest: it is a photo of a pad and the box is small), x, y, w, h in panel pixels.
    void image(int x, int y, int w, int h, const std::uint32_t *src, int sw, int sh) {
        if (!src || sw <= 0 || sh <= 0 || w <= 0 || h <= 0) return;
        for (int j = 0; j < h; ++j) {
            const int sy = std::min(sh - 1, j * sh / h);
            const int dy = y + j;
            if (dy < 0 || dy >= p.height) continue;
            for (int i = 0; i < w; ++i) {
                const int sx = std::min(sw - 1, i * sw / w);
                const int dx = x + i;
                if (dx < 0 || dx >= p.width) continue;
                p.rgba[static_cast<std::size_t>(dy) * p.width + dx] = src[static_cast<std::size_t>(sy) * sw + sx];
            }
        }
    }
    // One part of the picture, scaled into a box (nearest: a photo of a pad shown small). The source box is in picture pixels.
    void image_region(int x, int y, int w, int h, const std::uint32_t *src, int sw, int sh, int sx0, int sy0, int src_w, int src_h) {
        if (!src || sw <= 0 || sh <= 0 || w <= 0 || h <= 0 || src_w <= 0 || src_h <= 0) return;
        for (int j = 0; j < h; ++j) {
            const int sy = sy0 + std::min(src_h - 1, j * src_h / h);
            const int dy = y + j;
            if (sy < 0 || sy >= sh || dy < 0 || dy >= p.height) continue;
            for (int i = 0; i < w; ++i) {
                const int sx = sx0 + std::min(src_w - 1, i * src_w / w);
                const int dx = x + i;
                if (sx < 0 || sx >= sw || dx < 0 || dx >= p.width) continue;
                p.rgba[static_cast<std::size_t>(dy) * p.width + dx] = src[static_cast<std::size_t>(sy) * sw + sx];
            }
        }
    }
    // The outline of a circle of radius r, `thick` pixels wide: a button of the picture that is pressed.
    void ring(int cx, int cy, int r, int thick, std::uint32_t color) {
        const int inner = std::max(0, r - thick);
        for (int j = -r; j <= r; ++j)
            for (int i = -r; i <= r; ++i) {
                const int d2 = i * i + j * j;
                if (d2 > r * r || d2 < inner * inner) continue;
                const int x = cx + i, y = cy + j;
                if (x < 0 || y < 0 || x >= p.width || y >= p.height) continue;
                p.rgba[static_cast<std::size_t>(y) * p.width + x] = color;
            }
    }
    void dot(int cx, int cy, int r, std::uint32_t color) {
        for (int j = -r; j <= r; ++j)
            for (int i = -r; i <= r; ++i) {
                if (i * i + j * j > r * r) continue;
                const int x = cx + i, y = cy + j;
                if (x < 0 || y < 0 || x >= p.width || y >= p.height) continue;
                p.rgba[static_cast<std::size_t>(y) * p.width + x] = color;
            }
    }
    // A thick line: a square brush walked along the segment (the marks are small, so this is cheap and even).
    void line(int x0, int y0, int x1, int y1, int thick, std::uint32_t color) {
        const int steps = std::max(std::abs(x1 - x0), std::abs(y1 - y0));
        const int r = std::max(0, thick / 2);
        for (int i = 0; i <= steps; ++i) {
            const int x = steps ? x0 + (x1 - x0) * i / steps : x0;
            const int y = steps ? y0 + (y1 - y0) * i / steps : y0;
            fill(x - r, y - r, 2 * r + 1, 2 * r + 1, color);
        }
    }
    // A filled triangle (the arrows of the D-pad and the sticks): the sign of the three edges, as in a painter's fill.
    void tri(int ax, int ay, int bx, int by, int cx, int cy, std::uint32_t color) {
        const int x0 = std::min({ax, bx, cx}), x1 = std::max({ax, bx, cx});
        const int y0 = std::min({ay, by, cy}), y1 = std::max({ay, by, cy});
        for (int y = y0; y <= y1; ++y)
            for (int x = x0; x <= x1; ++x) {
                const long w0 = static_cast<long>(bx - ax) * (y - ay) - static_cast<long>(by - ay) * (x - ax);
                const long w1 = static_cast<long>(cx - bx) * (y - by) - static_cast<long>(cy - by) * (x - bx);
                const long w2 = static_cast<long>(ax - cx) * (y - cy) - static_cast<long>(ay - cy) * (x - cx);
                if ((w0 >= 0 && w1 >= 0 && w2 >= 0) || (w0 <= 0 && w1 <= 0 && w2 <= 0)) fill(x, y, 1, 1, color);
            }
    }
    // An arrow pointing up (0), right (1), down (2) or left (3).
    void arrow(int cx, int cy, int dir, int size, std::uint32_t color) {
        const int ax = 0, ay = -size, bx = -(size * 3 / 4), by = size * 2 / 3, dx = size * 3 / 4, dy = size * 2 / 3;
        const auto turn = [dir](int x, int y, int &ox, int &oy) {
            switch (dir) {
            case 1: ox = -y; oy = x; break;
            case 2: ox = -x; oy = -y; break;
            case 3: ox = y; oy = -x; break;
            default: ox = x; oy = y; break;
            }
        };
        int ax2 = 0, ay2 = 0, bx2 = 0, by2 = 0, dx2 = 0, dy2 = 0;
        turn(ax, ay, ax2, ay2);
        turn(bx, by, bx2, by2);
        turn(dx, dy, dx2, dy2);
        tri(cx + ax2, cy + ay2, cx + bx2, cy + by2, cx + dx2, cy + dy2, color);
    }
};

// The part of the controller picture that holds the pad: the pixels that differ from the background at the corner. The file has
// wide empty margins around the pad, so the page shows only this box; the marks are fractions of the whole picture and are mapped
// into it. The result is cached: the picture is loaded once, when the window opens.
struct ContentBox {
    int x = 0, y = 0, w = 0, h = 0;
};

ContentBox picture_content(const std::uint32_t *src, int sw, int sh) {
    static const std::uint32_t *cached_src = nullptr;
    static int cached_w = 0, cached_h = 0;
    static ContentBox cached;
    if (src == cached_src && sw == cached_w && sh == cached_h && cached.w > 0) return cached;
    const auto unpack = [](std::uint32_t p, int channel) { return static_cast<int>((p >> (8 * channel)) & 0xFFu); };
    const std::uint32_t bg = src[0];
    int min_x = sw, min_y = sh, max_x = -1, max_y = -1;
    for (int y = 0; y < sh; ++y)
        for (int x = 0; x < sw; ++x) {
            const std::uint32_t p = src[static_cast<std::size_t>(y) * sw + x];
            const int d = std::abs(unpack(p, 0) - unpack(bg, 0)) + std::abs(unpack(p, 1) - unpack(bg, 1)) +
                          std::abs(unpack(p, 2) - unpack(bg, 2));
            if (d <= 16) continue;
            min_x = std::min(min_x, x);
            min_y = std::min(min_y, y);
            max_x = std::max(max_x, x);
            max_y = std::max(max_y, y);
        }
    if (max_x < min_x || max_y < min_y) {
        cached = {0, 0, sw, sh};
    } else {
        min_x = std::max(0, min_x - 1);
        min_y = std::max(0, min_y - 1);
        max_x = std::min(sw - 1, max_x + 1);
        max_y = std::min(sh - 1, max_y + 1);
        cached = {min_x, min_y, max_x - min_x + 1, max_y - min_y + 1};
    }
    cached_src = src;
    cached_w = sw;
    cached_h = sh;
    return cached;
}

std::string entry_text(int i, const Values &v, bool quit_armed) {
    switch (kCommands[i]) {
    case Command::resume: return "Resume";
    case Command::save: return "Quick save";
    case Command::load: return "Quick load";
    case Command::look: return "Image filter:  < " + v.look + " >";
    case Command::scale: {
        const char *label = v.scale_next == 1 ? "1x (480p)" : v.scale_next == 2 ? "2x (720p)" : v.scale_next == 3 ? "3x (1080p)" : "4x (4K)";
        return std::string("Resolution:  < ") + label + " >";
    }
    case Command::sharp_2d: {
        static const char *const kNames[] = {"soft", "sharp", "sharpest"};
        const auto name = [](int n) { return kNames[n >= 0 && n <= 2 ? n : 1]; };
        if (v.sharp_locked) return std::string("Text and menus: ") + name(v.sharp_now) + " (set by PS2_SHARP_2D)";
        return std::string("Text and menus:  < ") + name(v.sharp_next) + " >" + (v.sharp_next != v.sharp_now ? "  at the next start" : "");
    }
    case Command::fullscreen: return std::string("Fullscreen: ") + (v.fullscreen ? "on" : "off");
    case Command::widescreen: return std::string("Widescreen:  < ") + (v.widescreen ? "on" : "off") + " >";
    case Command::cutscenes: return std::string("Intro and cutscenes:  < ") + (v.cutscenes ? "on" : "off") + " >  at the next start";
    case Command::info: {
        static const char *const kNames[] = {"off", "fps only", "detailed"};
        return std::string("On-screen info:  < ") + kNames[v.info >= 0 && v.info <= 2 ? v.info : 0] + " >";
    }
    case Command::change_keys: return "Controllers: test and change keys";
    case Command::quit: return quit_armed ? "Really quit?  Enter / Cross again" : "Quit the game";
    default: return "";
    }
}

// The marks of the controller picture. `bit` is the button in the console's order; the sticks have none and are read from
// their axis instead. `action` is a keymap::Action: the key it has in keys.ini decides the mark (a purple ball when mapped,
// a red X when not), and a button the pad is pressing turns green.
struct PadSpot {
    const char *name;
    int action;
    std::uint16_t bit;
    int stick;  // 0 none, 1 left, 2 right
    int dir;    // 0 up, 1 right, 2 down, 3 left (the stick directions)
    int kind;   // 0 ball, 1 big ball (a stick click), 2 small ball (a stick direction, so neighbours stay apart)
    float x, y; // fractions of the picture
};
constexpr int kRing = 0, kRingBig = 1, kStick = 2;
constexpr int kSpotCount = 24;
constexpr PadSpot kDefaultSpots[kSpotCount] = {
    {"Start", keymap::Start, 1u << 3, 0, 0, kRing, 0.5917f, 0.5000f},
    {"Select", keymap::Select, 1u << 0, 0, 0, kRing, 0.4283f, 0.5000f},
    {"D-pad up", keymap::DpadUp, 1u << 4, 0, 0, kRing, 0.2602f, 0.4371f},
    {"D-pad down", keymap::DpadDown, 1u << 6, 0, 2, kRing, 0.2614f, 0.5760f},
    {"D-pad left", keymap::DpadLeft, 1u << 7, 0, 3, kRing, 0.1883f, 0.5078f},
    {"D-pad right", keymap::DpadRight, 1u << 5, 0, 1, kRing, 0.3307f, 0.5078f},
    {"Triangle", keymap::Triangle, 1u << 12, 0, 0, kRing, 0.7657f, 0.4358f},
    {"Square", keymap::Square, 1u << 15, 0, 0, kRing, 0.6913f, 0.5065f},
    {"Circle", keymap::Circle, 1u << 13, 0, 0, kRing, 0.8350f, 0.5065f},
    {"Cross", keymap::Cross, 1u << 14, 0, 0, kRing, 0.7645f, 0.5760f},
    {"L1", keymap::L1, 1u << 10, 0, 0, kRing, 0.2653f, 0.3098f},
    {"R1", keymap::R1, 1u << 11, 0, 0, kRing, 0.7583f, 0.3083f},
    {"L2", keymap::L2, 1u << 8, 0, 0, kRing, 0.2781f, 0.2469f},
    {"R2", keymap::R2, 1u << 9, 0, 0, kRing, 0.7478f, 0.2494f},
    {"Left stick up", keymap::LeftUp, 0, 1, 0, kStick, 0.3986f, 0.5892f},
    {"Left stick down", keymap::LeftDown, 0, 1, 2, kStick, 0.4001f, 0.6990f},
    {"Left stick left", keymap::LeftLeft, 0, 1, 3, kStick, 0.3425f, 0.6427f},
    {"Left stick right", keymap::LeftRight, 0, 1, 1, kStick, 0.4548f, 0.6407f},
    {"Right stick up", keymap::RightUp, 0, 2, 0, kStick, 0.6270f, 0.5908f},
    {"Right stick down", keymap::RightDown, 0, 2, 2, kStick, 0.6276f, 0.7020f},
    {"Right stick left", keymap::RightLeft, 0, 2, 3, kStick, 0.5670f, 0.6456f},
    {"Right stick right", keymap::RightRight, 0, 2, 1, kStick, 0.6835f, 0.6442f},
    {"L3 (stick click)", keymap::L3, 1u << 1, 0, 0, kRingBig, 0.4000f, 0.6440f},
    {"R3 (stick click)", keymap::R3, 1u << 2, 0, 0, kRingBig, 0.6273f, 0.6455f},
};
PadSpot g_spots[kSpotCount];
bool g_spots_ready = false;
bool g_spots_dirty = false;
bool g_spots_editable = false;  // PS2_PAD_SPOTS_EDIT: the developer may drag the marks and write padspots.ini

void ensure_spots() {
    if (g_spots_ready) return;
    std::memcpy(g_spots, kDefaultSpots, sizeof g_spots);
    g_spots_ready = true;
}

// The floats at the end of a line ("D-pad up 0.2450 0.4083"), the rest of it being the name.
bool spot_line(const std::string &line, std::string &name, float &x, float &y) {
    std::vector<std::string> words;
    std::size_t i = 0;
    while (i < line.size()) {
        while (i < line.size() && (line[i] == ' ' || line[i] == '\t' || line[i] == '\r' || line[i] == '\n')) ++i;
        const std::size_t start = i;
        while (i < line.size() && line[i] != ' ' && line[i] != '\t' && line[i] != '\r' && line[i] != '\n') ++i;
        if (i > start) words.push_back(line.substr(start, i - start));
    }
    if (words.size() < 3) return false;
    char *end = nullptr;
    const float fy = std::strtof(words[words.size() - 1].c_str(), &end);
    if (!end || *end) return false;
    const float fx = std::strtof(words[words.size() - 2].c_str(), &end);
    if (!end || *end) return false;
    name.clear();
    for (std::size_t w = 0; w + 2 < words.size(); ++w) {
        if (!name.empty()) name += ' ';
        name += words[w];
    }
    x = fx;
    y = fy;
    return true;
}

}  // namespace

void Menu::load_pad_spots(const std::string &path) {
    ensure_spots();
    std::FILE *f = ps2::os::open(path, "rb");
    if (!f) return;
    char buffer[256];
    int read = 0;
    while (std::fgets(buffer, sizeof buffer, f)) {
        std::string line(buffer);
        if (line.empty() || line[0] == '#' || line[0] == ';' || line[0] == '[') continue;
        std::string name;
        float x = 0, y = 0;
        if (!spot_line(line, name, x, y)) continue;
        if (x < 0 || x > 1 || y < 0 || y > 1) continue;
        for (int i = 0; i < kSpotCount; ++i)
            if (name == g_spots[i].name) {
                g_spots[i].x = x;
                g_spots[i].y = y;
                ++read;
                break;
            }
    }
    std::fclose(f);
    if (read) std::fprintf(stderr, "[menu] %d controller mark%s from %s\n", read, read == 1 ? "" : "s", path.c_str());
    g_spots_dirty = false;
}

bool Menu::save_pad_spots(const std::string &path) {
    ensure_spots();
    std::FILE *f = ps2::os::open(path, "wb");
    if (!f) return false;
    std::fprintf(f, "# Where the marks sit on the controller picture (fractions of its width and height).\n");
    std::fprintf(f, "# Drag a mark on the Controllers page to move it; the page writes this file when it is let go.\n");
    std::fprintf(f, "# Delete this file to put every mark back where it started.\n");
    for (const PadSpot &spot : g_spots) std::fprintf(f, "%s %.4f %.4f\n", spot.name, spot.x, spot.y);
    std::fclose(f);
    g_spots_dirty = false;
    return true;
}

bool Menu::pad_spots_changed() { return g_spots_dirty; }

std::string Menu::pad_spots_path_hint() { return "padspots.ini"; }

void Menu::set_pad_spots_editable(bool on) { g_spots_editable = on; }

bool Menu::pad_spots_editable() { return g_spots_editable; }

void Menu::set_pad_port(int port) {
    if (port >= 0 && port < 4) pad_port_ = port;
}

void Menu::pad_port_cycle(int delta) {
    pad_port_ = (pad_port_ + delta + 4) % 4;
}

bool Menu::spot_screen(int index, int &px, int &py) const {
    if (index < 0 || index >= kSpotCount || pic_w_ <= 0 || pic_h_ <= 0 || pic_full_w_ <= 0 || pic_full_h_ <= 0 || pic_src_w_ <= 0 ||
        pic_src_h_ <= 0)
        return false;
    const PadSpot &spot = g_spots[index];
    px = pic_x_ + static_cast<int>((static_cast<double>(spot.x) * pic_full_w_ - pic_src_x_) * pic_w_ / pic_src_w_);
    py = pic_y_ + static_cast<int>((static_cast<double>(spot.y) * pic_full_h_ - pic_src_y_) * pic_h_ / pic_src_h_);
    return true;
}

int Menu::spot_at(int x, int y) const {
    int best = -1;
    double best_d = 1e9;
    for (int i = 0; i < kSpotCount; ++i) {
        int px = 0, py = 0;
        if (!spot_screen(i, px, py)) return -1;
        const double dx = x - px, dy = y - py;
        const double d = dx * dx + dy * dy;
        if (d < best_d) {
            best_d = d;
            best = i;
        }
    }
    // the drawn mark is about a thirty-fourth of the picture across; the click may land a little beside it
    const double reach = std::max(12.0, pic_w_ / 24.0);
    return best >= 0 && best_d <= reach * reach ? best : -1;
}

bool Menu::pad_pick(int x, int y) {
    const int pressed = pad_click_spot_;
    pad_click_spot_ = -1;
    if (!pad_click_) return false;  // only a release that follows a press on a mark
    pad_click_ = false;
    if (page_ != Page::keys || capturing_) return false;
    const int index = pressed >= 0 ? pressed : spot_at(x, y);
    if (index < 0) return false;
    const int action = g_spots[index].action;
    if (action < 0 || action >= key_rows_) return false;
    if (action != selected_) defaults_armed_ = false;
    selected_ = action;
    pad_hot_ = index;
    return true;
}

int Menu::pad_action_at(int x, int y) const {
    if (page_ != Page::keys || capturing_) return -1;
    const int index = spot_at(x, y);
    return index < 0 ? -1 : g_spots[index].action;
}

int Menu::pad_port_at(int x, int y) const {
    if (page_ != Page::keys || port_cell_w_ <= 0 || port_cell_h_ <= 0) return -1;
    if (x < port_x_ || x >= port_x_ + 2 * port_cell_w_ || y < port_y_ || y >= port_y_ + 2 * port_cell_h_) return -1;
    return ((y - port_y_) / port_cell_h_) * 2 + (x - port_x_) / port_cell_w_;
}

bool Menu::pad_hover(int x, int y) {
    const int now = page_ == Page::keys ? spot_at(x, y) : -1;
    if (now == pad_hot_) return false;
    pad_hot_ = now;
    return true;
}

bool Menu::pointer_fraction(int x, int y, double &fx, double &fy) const {
    if (pic_w_ <= 0 || pic_h_ <= 0 || pic_full_w_ <= 0 || pic_full_h_ <= 0 || pic_src_w_ <= 0 || pic_src_h_ <= 0) return false;
    // The page shows a crop of the picture; the marks are fractions of the whole picture, so undo the crop.
    fx = (pic_src_x_ + static_cast<double>(x - pic_x_) * pic_src_w_ / pic_w_) / pic_full_w_;
    fy = (pic_src_y_ + static_cast<double>(y - pic_y_) * pic_src_h_ / pic_h_) / pic_full_h_;
    return true;
}

bool Menu::pad_grab(int x, int y) {
    if (page_ != Page::keys || capturing_) return false;
    const int index = spot_at(x, y);
    if (index < 0) return false;
    pad_spot_ = index;
    pad_hot_ = index;
    pad_click_spot_ = index;
    pad_drag_ = 1;  // a press: a real motion turns it into a drag, a plain click changes that button's key
    pad_grab_x_ = x;
    pad_grab_y_ = y;
    // Where the mark was pressed, so it does not jump under the pointer when the drag starts.
    double fx = 0, fy = 0;
    if (pointer_fraction(x, y, fx, fy)) {
        pad_off_x_ = static_cast<float>(g_spots[index].x - fx);
        pad_off_y_ = static_cast<float>(g_spots[index].y - fy);
    } else {
        pad_off_x_ = pad_off_y_ = 0;
    }
    return true;
}

bool Menu::pad_drag(int x, int y) {
    if (pad_drag_ == 1) {
        // A few pixels of wobble are still a click; only a real motion starts moving the mark.
        const int dx = x - pad_grab_x_, dy = y - pad_grab_y_;
        if (dx * dx + dy * dy < 25) return false;
        if (!g_spots_editable) {  // players get the built-in places: a drag is neither a click nor a move
            pad_drag_ = 3;
            return false;
        }
        pad_drag_ = 2;
    }
    if (pad_drag_ != 2 || pad_spot_ < 0) return false;
    double fx = 0, fy = 0;
    if (!pointer_fraction(x, y, fx, fy)) return false;
    g_spots[pad_spot_].x = static_cast<float>(std::clamp(fx + pad_off_x_, 0.0, 1.0));
    g_spots[pad_spot_].y = static_cast<float>(std::clamp(fy + pad_off_y_, 0.0, 1.0));
    g_spots_dirty = true;
    return true;
}

bool Menu::pad_drop() {
    const bool moved = pad_drag_ == 2;
    // A press let go without a real move is a click. When the marks cannot be dragged, even a small wobble is still a click.
    pad_click_ = pad_drag_ == 1 || (pad_drag_ == 3 && !g_spots_editable);
    if (moved) pad_click_spot_ = -1;
    pad_drag_ = 0;
    pad_spot_ = -1;
    return moved;
}

int Menu::count() const { return page_ == Page::keys ? key_rows_ + 3 : kEntries; }

bool Menu::back() {
    if (page_ != Page::keys) return false;
    page_ = Page::main;
    selected_ = main_selected_;
    capturing_ = false;
    defaults_armed_ = false;
    clear_armed_ = false;
    pad_hot_ = -1;
    pad_drag_ = 0;
    pad_click_ = false;
    pad_click_spot_ = -1;
    return true;
}

void Menu::open() {
    open_ = true;
    quit_armed_ = false;
    page_ = Page::main;
    capturing_ = false;
    defaults_armed_ = false;
    pad_hot_ = -1;
    pad_drag_ = 0;
    pad_click_ = false;
    pad_click_spot_ = -1;
    selected_ = 0;  // always starts on Resume, so a second press of the key that opened it gives the game back
}

void Menu::move(int delta) {
    quit_armed_ = false;
    defaults_armed_ = false;
    if (page_ == Page::keys) {
        // The picture is the list; the only lines left are the three at the bottom. Up and down go between them.
        if (capturing_) return;
        selected_ = std::clamp(selected_ + delta, key_rows_, key_rows_ + 2);
        return;
    }
    const int n = count();
    selected_ = (selected_ + delta % n + n) % n;
}

Command Menu::choose() {
    if (page_ == Page::keys) {
        if (selected_ < key_rows_) {
            capturing_ = true;
            return Command::key_edit;
        }
        if (selected_ == key_rows_) {
            if (!defaults_armed_) {
                defaults_armed_ = true;  // asks once
                return Command::none;
            }
            defaults_armed_ = false;
            return Command::key_defaults;
        }
        if (selected_ == key_rows_ + 1) {
            if (!clear_armed_) {
                clear_armed_ = true;  // asks once
                return Command::none;
            }
            clear_armed_ = false;
            return Command::key_clear_all;
        }
        back();
        return Command::none;
    }
    const Command c = kCommands[selected_];
    if (c == Command::change_keys) {
        main_selected_ = selected_;
        page_ = Page::keys;
        selected_ = key_rows_ + 2;  // the three footer lines: default keys, clear all, Back
        capturing_ = false;
        defaults_armed_ = false;
        clear_armed_ = false;
        pad_hot_ = -1;
        pad_drag_ = 0;
        pad_click_ = false;
        pad_click_spot_ = -1;
        return c;
    }
    if (c != Command::quit) return c;
    if (quit_armed_) return c;
    quit_armed_ = true;  // asks once
    return Command::none;
}

Command Menu::side() const {
    if (page_ == Page::keys) return Command::none;
    const Command c = kCommands[selected_];
    return c == Command::look || c == Command::scale || c == Command::sharp_2d || c == Command::widescreen || c == Command::cutscenes ||
                   c == Command::info || c == Command::fullscreen
               ? c
               : Command::none;
}

bool Menu::select_at(int x, int y) {
    if (page_ == Page::keys) {
        if (capturing_ || entry_h_ <= 0 || x < entry_x_ || x >= entry_x_ + entry_w_) return false;
        if (y < footer_y_ || y >= footer_y_ + 3 * entry_h_) return false;
        const int now = key_rows_ + (y - footer_y_) / entry_h_;
        if (now != selected_) defaults_armed_ = false;
        selected_ = now;
        return true;
    }
    if (entry_h_ <= 0 || x < entry_x_ || x >= entry_x_ + entry_w_ || y < entry_y_ || y >= entry_y_ + kEntries * entry_h_) return false;
    const int now = (y - entry_y_) / entry_h_;
    if (now != selected_) quit_armed_ = false;
    selected_ = now;
    return true;
}

// The name of the button whose mark waits for a key (the picture is the page's list now).
const char *waiting_name(int action) {
    for (int i = 0; i < kSpotCount; ++i)
        if (g_spots[i].action == action) return g_spots[i].name;
    return "Button";
}

void Menu::draw_keys(int window_width, int window_height, const Values &values, Picture &out) {
    static const std::string kTitleText = "Controllers - the game waits";
    key_rows_ = static_cast<int>(values.key_rows.size());
    const int pad = 8, bar_h = 12, bar_pad = 5, list_chars = kKeysPageChars;
    // The controller lines: port_gap is the blank space above and below a line, in font pixels (raise it for more air between
    // the lines); the row-to-row distance is the line's own box (12) plus that gap.
    const int port_gap = 4, port_pitch = 12 + port_gap;
    const bool spots_editable = pad_spots_editable();
    const int hint_lines = spots_editable ? 4 : 3;  // each hint on its own line (the developer's drag hint is one more)
    const int text_units_w = list_chars * 6;  // the text block, in font pixels
    // Everything but the picture: title, the controllers, the three footer lines, the message (two lines) and the hints.
    const int fixed_units_h = pad + 8 + 6 + 4 + 2 * port_pitch + 4 + 1 + 4 + 3 + 3 * bar_h + 4 + 1 + 4 + 2 * 10 + 4 + hint_lines * 10 + pad;
    const Values::PadView &pv = values.pad;
    const bool with_pad = pv.picture && pv.width > 0 && pv.height > 0;
    const ContentBox crop = with_pad ? picture_content(pv.picture, pv.width, pv.height) : ContentBox{};
    const double aspect = (with_pad && crop.h > 0) ? static_cast<double>(crop.w) / crop.h : 1.0;
    // The panel as large as fits. The picture is where the buttons are, so it keeps most of the height; the text grows with the
    // window until it would take too much of the picture.
    const int max_w = window_width * 23 / 25, max_h = window_height * 23 / 25;
    int s = 0;
    for (int try_s = 3; try_s >= 1; --try_s) {
        if (text_units_w * try_s + 2 * pad * try_s > max_w) continue;
        if (max_h - fixed_units_h * try_s < max_h * 45 / 100) continue;
        s = try_s;
        break;
    }
    if (s == 0) {  // a very small window: the text still has to fit
        for (int try_s = 3; try_s >= 1; --try_s)
            if (text_units_w * try_s + 2 * pad * try_s <= max_w) {
                s = try_s;
                break;
            }
        if (s == 0) s = 1;
    }
    const int side = 2 * pad * s;
    const int text_w = text_units_w * s;
    const int text_h = fixed_units_h * s;
    int img_w = 0, img_h = 0;
    if (with_pad && max_h > text_h) {
        img_w = std::min(max_w - side, static_cast<int>(std::lround(static_cast<double>(max_h - text_h) * aspect)));
        img_h = img_w > 0 ? static_cast<int>(std::lround(static_cast<double>(img_w) / aspect)) : 0;
    }
    const int panel_w = std::max(text_w, img_w) + side;
    const int panel_h = text_h + img_h;
    out.width = panel_w;
    out.height = panel_h;
    out.x = std::max(0, (window_width - out.width) / 2);
    out.y = std::max(0, (window_height - out.height) / 2);
    out.rgba.assign(static_cast<std::size_t>(out.width) * out.height, kPanel);
    Canvas c{out};
    const int frame = std::max(1, s / 2);
    c.fill(0, 0, out.width, frame, kFrame);
    c.fill(0, out.height - frame, out.width, frame, kFrame);
    c.fill(0, 0, frame, out.height, kFrame);
    c.fill(out.width - frame, 0, frame, out.height, kFrame);
    const auto fit_text = [](const std::string &t, std::size_t max) { return t.size() <= max ? t : t.substr(0, max - 3) + "..."; };
    // Splits a message into whole words, at most `max_lines` lines of `width` characters; the rest becomes "...".
    const auto wrap_text = [](const std::string &t, std::size_t width, int max_lines) {
        std::vector<std::string> lines;
        std::string line;
        std::size_t i = 0;
        while (i < t.size()) {
            while (i < t.size() && t[i] == ' ') ++i;
            std::size_t j = i;
            while (j < t.size() && t[j] != ' ') ++j;
            if (j > i) {
                const std::string word = t.substr(i, j - i);
                if (line.empty()) line = word;
                else if (line.size() + 1 + word.size() <= width) line += " " + word;
                else {
                    lines.push_back(line);
                    line = word;
                }
            }
            i = j;
        }
        if (!line.empty()) lines.push_back(line);
        if (lines.empty()) lines.push_back("");
        bool cut = false;
        if (static_cast<int>(lines.size()) > max_lines) {
            lines.resize(max_lines);
            cut = true;
        }
        for (std::string &l : lines)
            if (l.size() > width) {
                l = l.substr(0, width - 3) + "...";
                cut = false;  // already says it is cut
            }
        if (cut) {
            std::string &last = lines.back();
            if (last.size() + 3 <= width) last += "...";
            else last = last.substr(0, width - 3) + "...";
        }
        return lines;
    };
    const int text_x = std::max(pad * s, (out.width - text_w) / 2);
    int y = pad * s;
    c.text(text_x, y, s, kTitleText, kTitle);
    y += 8 * s + 6 * s;
    // The controller at the top, centered: the pad itself (the picture is cropped to it) with the marks over its buttons.
    if (with_pad && img_w > 0 && img_h > 0) {
        const int img_x = (out.width - img_w) / 2;
        const int img_y = y;
        c.image_region(img_x, img_y, img_w, img_h, pv.picture, pv.width, pv.height, crop.x, crop.y, crop.w, crop.h);
        pic_x_ = out.x + img_x;
        pic_y_ = out.y + img_y;
        pic_w_ = img_w;
        pic_h_ = img_h;
        pic_src_x_ = crop.x;
        pic_src_y_ = crop.y;
        pic_src_w_ = crop.w;
        pic_src_h_ = crop.h;
        pic_full_w_ = pv.width;
        pic_full_h_ = pv.height;
        ensure_spots();
        // The marks are fractions of the whole picture: map them through the crop the page shows.
        const auto at = [&](float fx, float fy, int &px, int &py) {
            px = img_x + static_cast<int>((static_cast<double>(fx) * pv.width - crop.x) * img_w / crop.w);
            py = img_y + static_cast<int>((static_cast<double>(fy) * pv.height - crop.y) * img_h / crop.h);
        };
        const int radius = std::max(4, img_w / 30), thick = std::max(2, radius / 4);
        constexpr int kPush = 8000;
        const auto pressed = [&](const PadSpot &spot) {
            if (spot.stick == 1 || spot.stick == 2) {
                const int x = spot.stick == 1 ? pv.left_x : pv.right_x;
                const int y = spot.stick == 1 ? pv.left_y : pv.right_y;
                switch (spot.dir) {
                case 0: return y < -kPush;
                case 1: return x > kPush;
                case 2: return y > kPush;
                default: return x < -kPush;
                }
            }
            return spot.bit && (pv.buttons & spot.bit);
        };
        // Every mark is a filled ball: the buttons, the D-pad and the stick directions. The stick clicks and the stick directions
        // are a little smaller, so the five at a stick stay separate.
        for (int i = 0; i < kSpotCount; ++i) {
            const PadSpot &spot = g_spots[i];
            int px = 0, py = 0;
            at(spot.x, spot.y, px, py);
            const bool lit = pressed(spot);
            const bool mapped = ((pv.mapped_actions >> spot.action) & 1u) != 0;
            const bool waiting = capturing_ && spot.action == selected_;
            const bool hovered = i == pad_hot_ && !capturing_ && pad_drag_ != 2 && !lit && !waiting;
            int r = radius;
            if (spot.kind == kRingBig) r = radius * 5 / 8;
            else if (spot.kind == kStick) r = std::max(3, radius * 9 / 20);
            if (waiting) {  // the line that waits for its key blinks; it has a ball, not a cross, while it waits
                c.dot(px, py, values.blink ? r + thick : r, values.blink ? kBlink : kUnmapped);
                continue;
            }
            if (mapped) {  // a button with a key: purple (green while pressed, white under the pointer)
                c.dot(px, py, r, hovered ? kHover : lit ? kPressed : kMapped);
                continue;
            }
            // A button with no key: a red X where the ball would be, white while the pointer is on it.
            c.cross(px, py, radius, std::max(2, thick), hovered ? kHover : kNoKey);
        }
    } else {
        pic_w_ = pic_h_ = 0;
        pic_full_w_ = pic_full_h_ = 0;
    }
    y += img_h + 4 * s;
    // The four controllers in two columns; the one the page shows is lit, and a steady green frame marks the line of the pad
    // that is being pressed, so the player can tell which pad is which. Shown even without the picture.
    const int port_edge = std::max(2, 3 * s / 2);  // how thick that frame is: raise this for a heavier frame
    const int port_cell = 28 * 6 * s;              // one line's box, 28 letters; the next column starts two letters later
    for (int port = 0; port < 4; ++port) {
        const std::string line = std::to_string(port + 1) + " " +
                                 (pv.connected[port] ? pv.names[port] : (port == 0 ? std::string("Keyboard") : std::string("empty")));
        const bool lit = port == pv.active;
        const int px = text_x + (port % 2) * 30 * 6 * s;
        const int py = y + (port / 2) * port_pitch * s;
        // The box leaves two letters above and below the text, so the frame never covers a letter.
        const int box_x = px - 2 * s, box_y = py - 2 * s, box_h = 12 * s;
        if (lit) c.fill(box_x, box_y, port_cell, box_h, kBar);
        if (pv.any_pressed[port]) c.outline(box_x, box_y, port_cell, box_h, port_edge, kPressed);
        c.text(px, py, s, fit_text(line, 26), lit ? kBarText : kText);
    }
    port_x_ = out.x + text_x;
    port_y_ = out.y + y - 2 * s;
    port_cell_w_ = 29 * 6 * s;
    port_cell_h_ = port_pitch * s;
    y += 2 * port_pitch * s;
    y += 4 * s;
    c.fill(text_x, y, text_w, std::max(1, s / 2), kFrame);
    y += 1 * s;
    y += 4 * s;
    entry_x_ = out.x + text_x;
    entry_w_ = text_w;
    entry_h_ = bar_h * s;
    y += 3 * s;
    footer_y_ = out.y + y;
    const auto line = [&](int index, const std::string &text) {
        const bool lit = index == selected_;
        if (lit) c.fill(text_x, y, text_w, bar_h * s, kBar);
        c.text(text_x + bar_pad * s, y + 2 * s, s, fit_text(text, list_chars - 2), lit ? kBarText : kText);
        y += bar_h * s;
    };
    line(key_rows_, defaults_armed_ ? "Really put back the default keys?  Enter / Cross again" : "Put back the default keys");
    line(key_rows_ + 1, clear_armed_ ? "Really clear every key?  Enter / Cross again" : "Clear all keys");
    line(key_rows_ + 2, "Back (ESC)");
    y += 4 * s;
    c.fill(text_x, y, text_w, std::max(1, s / 2), kFrame);
    y += 1 * s;
    y += 4 * s;
    // While a button waits for its key, the message says which one; otherwise it is what the last change did.
    const std::string note = capturing_ ? std::string(waiting_name(selected_)) + ": press a key... (Esc: cancel)" : values.key_note;
    const std::vector<std::string> note_lines = wrap_text(note, static_cast<std::size_t>(list_chars), 2);
    for (std::size_t i = 0; i < note_lines.size(); ++i) c.text(text_x, y + static_cast<int>(i) * 10 * s, s, note_lines[i], kTitle);
    y += 2 * 10 * s;
    y += 4 * s;
    // Each hint: the plain part, the one word in gold, and the rest. The gold words are the names of the actions.
    struct HintPart { const char *plain, *gold, *rest; };
    std::vector<HintPart> hints;
    hints.push_back({"Left-click on a button = ", "map", ""});
    if (spots_editable) hints.push_back({"Drag a mark to move it.", "", ""});
    else hints.push_back({"Right-click on a button = ", "unmap", ""});
    hints.push_back({"Left-click on a controller (1-4) or press TAB = ", "select", ""});
    for (std::size_t i = 0; i < hints.size(); ++i) {
        int x = text_x;
        const int row = y + static_cast<int>(i) * 10 * s;
        const auto put = [&](const char *text, std::uint32_t color) {
            if (!text[0]) return;
            c.text(x, row, s, fit_text(text, static_cast<std::size_t>(list_chars)), color);
            x += static_cast<int>(std::strlen(text)) * 6 * s;
        };
        put(hints[i].plain, kDim);
        put(hints[i].gold, kTitle);
        put(hints[i].rest, kDim);
    }
}

void Menu::draw(int window_width, int window_height, const Values &values, Picture &out) {
    if (page_ == Page::keys) {
        draw_keys(window_width, window_height, values, out);
        return;
    }
    static const std::string kTitleText = "Quick menu - the game waits", kHint = "Enter / Cross: OK     F1 / Esc / Circle: back";
    std::string lines[kEntries];
    std::size_t chars = std::max(kTitleText.size(), kHint.size());
    for (int i = 0; i < kEntries; ++i) {
        lines[i] = entry_text(i, values, quit_armed_);
        chars = std::max(chars, lines[i].size() + 5);  // room for the dim key at the right end
    }
    // everything in font pixels first; one font pixel is `s` window pixels, as big as fits in about 80 % of the window
    const int pad = 8, bar_h = 14, bar_pad = 5;
    const int units_w = 2 * pad + 2 * bar_pad + static_cast<int>(chars) * 6;
    const int units_h = pad + 8 + 12 + kEntries * bar_h + 11 + 8 + pad;
    const int s = std::clamp(std::min(window_height * 4 / 5 / units_h, window_width * 23 / 25 / units_w), 1, 6);
    out.width = units_w * s;
    out.height = units_h * s;
    out.x = std::max(0, (window_width - out.width) / 2);
    out.y = std::max(0, (window_height - out.height) / 2);
    out.rgba.assign(static_cast<std::size_t>(out.width) * out.height, kPanel);
    Canvas c{out};
    const int frame = std::max(1, s / 2);
    c.fill(0, 0, out.width, frame, kFrame);
    c.fill(0, out.height - frame, out.width, frame, kFrame);
    c.fill(0, 0, frame, out.height, kFrame);
    c.fill(out.width - frame, 0, frame, out.height, kFrame);
    int y = pad * s;
    c.text((pad + bar_pad) * s, y, s, kTitleText, kTitle);
    y += 8 * s + 6 * s;
    c.fill(pad * s, y, out.width - 2 * pad * s, std::max(1, s / 2), kFrame);
    y += 6 * s;
    entry_x_ = out.x + pad * s;
    entry_y_ = out.y + y;
    entry_w_ = out.width - 2 * pad * s;
    entry_h_ = bar_h * s;
    for (int i = 0; i < kEntries; ++i) {
        const bool lit = i == selected_;
        if (lit) c.fill(pad * s, y, out.width - 2 * pad * s, bar_h * s, kBar);
        c.text((pad + bar_pad) * s, y + 3 * s, s, lines[i], lit ? kBarText : kText);
        const std::string key = kKeys[i];
        c.text(out.width - (pad + bar_pad) * s - static_cast<int>(key.size()) * 6 * s + s, y + 3 * s, s, key, lit ? kBarDim : kDim);
        y += bar_h * s;
    }
    y += 5 * s;
    c.fill(pad * s, y, out.width - 2 * pad * s, std::max(1, s / 2), kFrame);
    y += 6 * s;
    c.text((pad + bar_pad) * s, y, s, kHint, kDim);
}

void Menu::draw_note(int window_width, int window_height, const std::string &text, Picture &out) {
    const int pad = 5;
    const int units_w = 2 * pad + static_cast<int>(text.size()) * 6, units_h = 2 * pad + 8;
    const int s = std::clamp(std::min(window_height / 240, window_width * 9 / 10 / units_w), 1, 6);
    out.width = units_w * s;
    out.height = units_h * s;
    out.x = std::max(0, (window_width - out.width) / 2);
    out.y = std::max(0, window_height / 20);
    out.rgba.assign(static_cast<std::size_t>(out.width) * out.height, kPanel);
    Canvas c{out};
    const int frame = std::max(1, s / 2);
    c.fill(0, 0, out.width, frame, kFrame);
    c.fill(0, out.height - frame, out.width, frame, kFrame);
    c.fill(0, 0, frame, out.height, kFrame);
    c.fill(out.width - frame, 0, frame, out.height, kFrame);
    c.text(pad * s, pad * s, s, text, kTitle);
}

void Menu::draw_info(int window_width, int window_height, const std::string &text, Picture &out) {
    std::vector<std::string> lines;
    std::size_t start = 0;
    while (true) {
        const std::size_t end = text.find('\n', start);
        lines.push_back(text.substr(start, end == std::string::npos ? std::string::npos : end - start));
        if (end == std::string::npos) break;
        start = end + 1;
    }
    std::size_t widest = 0;
    for (const std::string &line : lines) widest = std::max(widest, line.size());
    const int pad = 4, line_h = 10;
    const int units_w = 2 * pad + static_cast<int>(widest) * 6;
    const int units_h = 2 * pad + static_cast<int>(lines.size()) * line_h;
    const int s = std::clamp(std::min(window_height / 300, window_width * 2 / 5 / std::max(1, units_w)), 1, 4);
    out.width = units_w * s;
    out.height = units_h * s;
    out.x = std::max(0, window_width / 60);
    out.y = std::max(0, window_height / 60);
    out.rgba.assign(static_cast<std::size_t>(out.width) * out.height, rgba(8, 10, 14, 170));
    Canvas c{out};
    int y = pad * s;
    for (const std::string &line : lines) {
        c.text(pad * s, y, s, line, kText);
        y += line_h * s;
    }
}

}  // namespace quickmenu
