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

constexpr int kEntries = 13;
constexpr Command kCommands[kEntries] = {Command::resume,   Command::save,       Command::load, Command::look,        Command::scale,
                                         Command::sharp_2d, Command::widescreen, Command::movies, Command::info,    Command::fullscreen,
                                         Command::keys,     Command::change_keys, Command::quit};
// the program's key for the same thing, shown dim at the right end of the entry
constexpr const char *kKeys[kEntries] = {"F1", "F5", "F8", "F2", "", "", "", "", "", "F11", "", "", ""};
constexpr int kVisibleRows = 11;  // lines of the keys page shown at once; the page scrolls
constexpr int kKeysPageChars = 58;

constexpr std::uint32_t rgba(int r, int g, int b, int a) {
    return static_cast<std::uint32_t>(r) | static_cast<std::uint32_t>(g) << 8 | static_cast<std::uint32_t>(b) << 16 | static_cast<std::uint32_t>(a) << 24;
}
constexpr std::uint32_t kPanel = rgba(12, 14, 20, 250), kFrame = rgba(96, 104, 124, 255), kTitle = rgba(240, 200, 110, 255),
                        kText = rgba(226, 229, 236, 255), kBar = rgba(236, 190, 88, 248), kBarText = rgba(16, 16, 20, 255),
                        kDim = rgba(140, 146, 162, 255), kBarDim = rgba(84, 62, 24, 255),
                        kMapped = rgba(166, 96, 255, 255),    // a button that has a key in keys.ini (purple)
                        kPressed = rgba(64, 224, 112, 255),   // a button the pad is pressing right now (green)
                        kUnmapped = rgba(255, 148, 32, 255),  // a button with no key (orange, with a crosshair)
                        kEdit = rgba(255, 236, 96, 255);      // the marker the editor picked

struct Canvas {
    Picture &p;
    void fill(int x, int y, int w, int h, std::uint32_t color) {
        const int x0 = std::max(0, x), y0 = std::max(0, y), x1 = std::min(p.width, x + w), y1 = std::min(p.height, y + h);
        for (int j = y0; j < y1; ++j) std::fill(p.rgba.begin() + j * p.width + x0, p.rgba.begin() + j * p.width + x1, color);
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
    // Four ticks around a mark: the crosshair that says "this button has no key".
    void crosshair(int cx, int cy, int r, int thick, std::uint32_t color) {
        const int inner = r + std::max(1, r / 3), outer = inner + std::max(2, r / 2);
        line(cx - outer, cy, cx - inner, cy, thick, color);
        line(cx + inner, cy, cx + outer, cy, thick, color);
        line(cx, cy - outer, cx, cy - inner, thick, color);
        line(cx, cy + inner, cx, cy + outer, thick, color);
    }
};

std::string entry_text(int i, const Values &v, bool quit_armed) {
    switch (kCommands[i]) {
    case Command::resume: return "Resume";
    case Command::save: return "Quick save";
    case Command::load: return "Quick load";
    case Command::look: return "Picture look:  < " + v.look + " >";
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
    case Command::fullscreen: return std::string("Full screen: ") + (v.fullscreen ? "on" : "off");
    case Command::widescreen: return std::string("Widescreen:  < ") + (v.widescreen ? "on" : "off") + " >";
    case Command::movies: return std::string("Movies:  < ") + (v.movies ? "on" : "off") + " >  at the next start";
    case Command::info: {
        static const char *const kNames[] = {"off", "fps only", "detailed"};
        return std::string("On-screen info:  < ") + kNames[v.info >= 0 && v.info <= 2 ? v.info : 0] + " >";
    }
    case Command::keys: return "Show keys";
    case Command::change_keys: return "Controllers: test and change keys";
    case Command::quit: return quit_armed ? "Really quit?  Enter / Cross again" : "Quit the game";
    default: return "";
    }
}

// The marks of the controller picture. `bit` is the button in the console's order; the sticks have none and are read from
// their axis instead. `action` is a keymap::Action: the key it has in keys.ini decides the colour of the mark (purple when
// mapped, orange with a crosshair when not), and a button the pad is pressing turns green.
struct PadSpot {
    const char *name;
    int action;
    std::uint16_t bit;
    int stick;  // 0 none, 1 left, 2 right
    int dir;    // 0 up, 1 right, 2 down, 3 left (the arrows)
    int kind;   // 0 ring, 1 big ring (a stick click), 2 arrow
    float x, y; // fractions of the picture
};
constexpr int kRing = 0, kRingBig = 1, kArrow = 2;
constexpr int kSpotCount = 24;
constexpr PadSpot kDefaultSpots[kSpotCount] = {
    {"Start", keymap::Start, 1u << 3, 0, 0, kRing, 0.5917f, 0.5000f},
    {"Select", keymap::Select, 1u << 0, 0, 0, kRing, 0.4283f, 0.5000f},
    {"D-pad up", keymap::DpadUp, 1u << 4, 0, 0, kArrow, 0.2450f, 0.4083f},
    {"D-pad down", keymap::DpadDown, 1u << 6, 0, 2, kArrow, 0.2450f, 0.6233f},
    {"D-pad left", keymap::DpadLeft, 1u << 7, 0, 3, kArrow, 0.1700f, 0.5183f},
    {"D-pad right", keymap::DpadRight, 1u << 5, 0, 1, kArrow, 0.3483f, 0.5183f},
    {"Triangle", keymap::Triangle, 1u << 12, 0, 0, kRing, 0.7633f, 0.4283f},
    {"Square", keymap::Square, 1u << 15, 0, 0, kRing, 0.6900f, 0.4983f},
    {"Circle", keymap::Circle, 1u << 13, 0, 0, kRing, 0.8317f, 0.5000f},
    {"Cross", keymap::Cross, 1u << 14, 0, 0, kRing, 0.7633f, 0.5717f},
    {"L1", keymap::L1, 1u << 10, 0, 0, kRing, 0.2417f, 0.3083f},
    {"R1", keymap::R1, 1u << 11, 0, 0, kRing, 0.7583f, 0.3083f},
    {"L2", keymap::L2, 1u << 8, 0, 0, kRing, 0.2417f, 0.2467f},
    {"R2", keymap::R2, 1u << 9, 0, 0, kRing, 0.7583f, 0.2467f},
    {"Left stick up", keymap::LeftUp, 0, 1, 0, kArrow, 0.3950f, 0.6200f},
    {"Left stick down", keymap::LeftDown, 0, 1, 2, kArrow, 0.3950f, 0.7033f},
    {"Left stick left", keymap::LeftLeft, 0, 1, 3, kArrow, 0.3533f, 0.6617f},
    {"Left stick right", keymap::LeftRight, 0, 1, 1, kArrow, 0.4367f, 0.6617f},
    {"Right stick up", keymap::RightUp, 0, 2, 0, kArrow, 0.5950f, 0.6200f},
    {"Right stick down", keymap::RightDown, 0, 2, 2, kArrow, 0.5950f, 0.7033f},
    {"Right stick left", keymap::RightLeft, 0, 2, 3, kArrow, 0.5533f, 0.6617f},
    {"Right stick right", keymap::RightRight, 0, 2, 1, kArrow, 0.6367f, 0.6617f},
    {"L3 (stick click)", keymap::L3, 1u << 1, 0, 0, kRingBig, 0.3950f, 0.6617f},
    {"R3 (stick click)", keymap::R3, 1u << 2, 0, 0, kRingBig, 0.5950f, 0.6617f},
};
PadSpot g_spots[kSpotCount];
bool g_spots_ready = false;
bool g_spots_dirty = false;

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
    std::fprintf(f, "# F4 on the Controllers page lets the mouse move them; right click puts one back.\n");
    for (const PadSpot &spot : g_spots) std::fprintf(f, "%s %.4f %.4f\n", spot.name, spot.x, spot.y);
    std::fclose(f);
    g_spots_dirty = false;
    return true;
}

bool Menu::pad_spots_changed() { return g_spots_dirty; }

std::string Menu::pad_spots_path_hint() { return "padspots.ini"; }

void Menu::toggle_pad_edit() {
    ensure_spots();
    pad_edit_ = !pad_edit_;
    pad_spot_ = -1;
    pad_drag_ = 0;
    std::fprintf(stderr, "[menu] controller marks %s (picture %dx%d at %d,%d)\n", pad_edit_ ? "editable" : "locked", pic_w_, pic_h_, pic_x_, pic_y_);
}

void Menu::set_pad_port(int port) {
    if (port >= 0 && port < 4) pad_port_ = port;
}

void Menu::pad_port_cycle(int delta) {
    pad_port_ = (pad_port_ + delta + 4) % 4;
}

bool Menu::pad_edit_pick(int x, int y) {
    ensure_spots();
    if (pic_w_ <= 0 || pic_h_ <= 0 || x < pic_x_ || x >= pic_x_ + pic_w_ || y < pic_y_ || y >= pic_y_ + pic_h_) return false;
    const double fx = static_cast<double>(x - pic_x_) / pic_w_, fy = static_cast<double>(y - pic_y_) / pic_h_;
    int best = -1;
    double best_d = 1e9;
    for (int i = 0; i < kSpotCount; ++i) {
        const double dx = (fx - g_spots[i].x) * pic_w_, dy = (fy - g_spots[i].y) * pic_h_;
        const double d = dx * dx + dy * dy;
        if (d < best_d) {
            best_d = d;
            best = i;
        }
    }
    const double reach = std::max(12.0, pic_w_ / 18.0);
    if (best < 0 || best_d > reach * reach) return false;
    pad_spot_ = best;
    pad_drag_ = 1;  // it follows the mouse from the first motion on, so a click that only picks does not move it
    return true;
}

bool Menu::pad_edit_drag(int x, int y) {
    if (!pad_edit_ || pad_drag_ != 1 || pad_spot_ < 0 || pic_w_ <= 0 || pic_h_ <= 0) return false;
    g_spots[pad_spot_].x = static_cast<float>(std::clamp(static_cast<double>(x - pic_x_) / pic_w_, 0.0, 1.0));
    g_spots[pad_spot_].y = static_cast<float>(std::clamp(static_cast<double>(y - pic_y_) / pic_h_, 0.0, 1.0));
    g_spots_dirty = true;
    return true;
}

bool Menu::pad_edit_drop() {
    if (pad_drag_ != 1) return false;
    pad_drag_ = 0;
    return g_spots_dirty;
}

bool Menu::pad_edit_reset() {
    ensure_spots();
    if (pad_spot_ < 0 || pad_spot_ >= kSpotCount) return false;
    g_spots[pad_spot_].x = kDefaultSpots[pad_spot_].x;
    g_spots[pad_spot_].y = kDefaultSpots[pad_spot_].y;
    g_spots_dirty = true;
    return true;
}

std::string Menu::pad_edit_note() const {
    if (!pad_edit_) return "";
    if (pad_spot_ < 0 || pad_spot_ >= kSpotCount) return "Drag a mark with the mouse; right click puts it back; F4 ends";
    char text[96];
    std::snprintf(text, sizeof text, "%s  %.3f %.3f", g_spots[pad_spot_].name, g_spots[pad_spot_].x, g_spots[pad_spot_].y);
    return text;
}

int Menu::count() const { return page_ == Page::keys ? key_rows_ + 2 : kEntries; }

void Menu::fit() {
    const int shown = std::min(key_rows_, kVisibleRows);
    if (selected_ < key_rows_) {
        if (selected_ < top_) top_ = selected_;
        if (selected_ >= top_ + shown) top_ = selected_ - shown + 1;
    }
    top_ = std::clamp(top_, 0, std::max(0, key_rows_ - shown));
}

bool Menu::back() {
    if (page_ != Page::keys) return false;
    page_ = Page::main;
    selected_ = main_selected_;
    capturing_ = false;
    defaults_armed_ = false;
    return true;
}

void Menu::open() {
    open_ = true;
    quit_armed_ = false;
    page_ = Page::main;
    capturing_ = false;
    defaults_armed_ = false;
    top_ = 0;
    selected_ = 0;  // always starts on Resume, so a second press of the key that opened it gives the game back
}

void Menu::move(int delta) {
    quit_armed_ = false;
    defaults_armed_ = false;
    const int n = count();
    selected_ = (selected_ + delta % n + n) % n;
    if (page_ == Page::keys) fit();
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
        back();
        return Command::none;
    }
    const Command c = kCommands[selected_];
    if (c == Command::change_keys) {
        main_selected_ = selected_;
        page_ = Page::keys;
        selected_ = 0;
        top_ = 0;
        capturing_ = false;
        defaults_armed_ = false;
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
    return c == Command::look || c == Command::scale || c == Command::sharp_2d || c == Command::widescreen || c == Command::movies ||
                   c == Command::info || c == Command::fullscreen
               ? c
               : Command::none;
}

bool Menu::select_at(int x, int y) {
    if (page_ == Page::keys) {
        if (capturing_ || entry_h_ <= 0 || x < entry_x_ || x >= entry_x_ + entry_w_) return false;
        int now = -1;
        if (y >= rows_y_ && y < rows_y_ + keys_shown_ * entry_h_) now = top_ + (y - rows_y_) / entry_h_;
        else if (y >= footer_y_ && y < footer_y_ + 2 * entry_h_) now = key_rows_ + (y - footer_y_) / entry_h_;
        if (now < 0) return false;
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

void Menu::draw_keys(int window_width, int window_height, const Values &values, Picture &out) {
    static const std::string kTitleText = "Controllers - the game waits", kHint = "Enter: change a key     Esc: back",
                             kFixed = "Not usable: F1 F2 F5 F8 F9 F11", kCapture = "Press a key... (Esc: cancel)",
                             kEditHint = "Mouse: move a mark   Right click: put it back   F4: end";
    key_rows_ = static_cast<int>(values.key_rows.size());
    fit();
    const int n = key_rows_, shown = std::min(n, kVisibleRows);
    keys_shown_ = shown;
    const int pad = 8, bar_h = 12, bar_pad = 5, label_chars = 16, keys_chars = 22;
    const Values::PadView &pv = values.pad;
    const bool with_pad = pv.picture && pv.width > 0 && pv.height > 0;
    const int pad_col = with_pad ? 130 : 0;  // the picture's column, in font pixels
    const int list_chars = label_chars + 1 + keys_chars;
    const int units_w = 2 * pad + pad_col + (with_pad ? 4 : 0) + 2 * bar_pad + list_chars * 6;
    const int units_h = pad + 8 + 12 + shown * bar_h + 3 + 2 * bar_h + 11 + 12 + 12 + 8 + pad;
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
    const auto fit_text = [](const std::string &t, std::size_t max) { return t.size() <= max ? t : t.substr(0, max - 3) + "..."; };
    const int text_x = (pad + bar_pad) * s;
    int y = pad * s;
    c.text(text_x, y, s, kTitleText, kTitle);
    if (n > shown) {
        const std::string where = std::to_string(top_ + 1) + "-" + std::to_string(top_ + shown) + " of " + std::to_string(n);
        c.text(out.width - text_x - static_cast<int>(where.size()) * 6 * s + s, y, s, where, kDim);
    }
    y += 8 * s + 6 * s;
    const int sep_y = y;
    y += 6 * s;
    // The left column: the controller, its pressed buttons lit, and the four ports under it. The buttons are rings at the places
    // measured on the picture (fractions of its width and height), so any picture of the same pad layout works.
    const int list_x = with_pad ? text_x + (pad_col + 4) * s : text_x;
    const int list_w = out.width - list_x - pad * s;
    // the line under the page title covers the list only: the picture's column runs on to the four ports
    c.fill(list_x, sep_y, list_w, std::max(1, s / 2), kFrame);
    if (with_pad) {
        ensure_spots();
        // Keep the picture's shape: the marks are circles and arrows, so stretching one axis would tilt them off the buttons.
        const int avail_w = pad_col * s;
        const int avail_h = std::max(1, (units_h - 92) * s);
        const double k = std::min(static_cast<double>(avail_w) / pv.width, static_cast<double>(avail_h) / pv.height);
        const int img_w = std::max(1, static_cast<int>(pv.width * k));
        const int img_h = std::max(1, static_cast<int>(pv.height * k));
        const int img_x = pad * s + (avail_w - img_w) / 2;
        const int img_y = y;
        c.image(img_x, img_y, img_w, img_h, pv.picture, pv.width, pv.height);
        pic_x_ = out.x + img_x;
        pic_y_ = out.y + img_y;
        pic_w_ = img_w;
        pic_h_ = img_h;
        const auto at = [&](float fx, float fy, int &px, int &py) {
            px = img_x + static_cast<int>(fx * img_w);
            py = img_y + static_cast<int>(fy * img_h);
        };
        const int radius = std::max(3, img_w / 34), thick = std::max(2, radius / 4);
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
        for (int i = 0; i < kSpotCount; ++i) {
            const PadSpot &spot = g_spots[i];
            int px = 0, py = 0;
            at(spot.x, spot.y, px, py);
            const bool lit = pressed(spot);
            const bool mapped = ((pv.mapped_actions >> spot.action) & 1u) != 0;
            const std::uint32_t color = lit ? kPressed : mapped ? kMapped : kUnmapped;
            if (spot.kind == kArrow) c.arrow(px, py, spot.dir, spot.stick ? std::max(2, radius * 3 / 4) : radius, color);
            else c.ring(px, py, spot.kind == kRingBig ? radius + thick : radius, thick, color);
            if (!mapped) c.crosshair(px, py, radius, std::max(1, thick / 2), kUnmapped);
            if (pad_edit_ && i == pad_spot_) c.ring(px, py, radius + 2 * thick + 2, std::max(1, thick / 2), kEdit);
        }
        int py = img_y + img_h + 4 * s;
        for (int port = 0; port < 4; ++port) {
            const std::string line = std::to_string(port + 1) + " " + (pv.connected[port] ? pv.names[port] : std::string("empty"));
            const bool lit = port == pv.active;
            if (lit) c.fill(pad * s, py, pad_col * s, 10 * s, kBar);
            c.text(pad * s + s, py + s, s, fit_text(line, 21), lit ? kBarText : kText);
            py += 12 * s;
        }
        c.text(pad * s, py, s, fit_text(pad_edit_ ? "F4: drag marks   Tab: port" : "Tab: test another port", 21), kDim);
    } else {
        pic_w_ = pic_h_ = 0;
    }
    entry_x_ = out.x + list_x;
    entry_w_ = list_w;
    entry_h_ = bar_h * s;
    rows_y_ = out.y + y;
    const auto line = [&](int index, const std::string &left, const std::string &right) {
        const bool lit = index == selected_;
        if (lit) c.fill(list_x, y, list_w, bar_h * s, kBar);
        const std::uint32_t color = lit ? kBarText : kText;
        c.text(list_x + bar_pad * s, y + 2 * s, s, fit_text(left, static_cast<std::size_t>(list_chars)), color);
        if (!right.empty()) c.text(list_x + (label_chars + 1) * 6 * s, y + 2 * s, s, fit_text(right, keys_chars), color);
        y += bar_h * s;
    };
    for (int r = 0; r < shown; ++r) {
        const int index = top_ + r;
        const Values::KeyRow &row = values.key_rows[index];
        if (index == selected_ && capturing_) line(index, kCapture, "");
        else line(index, row.label, row.keys);
    }
    y += 3 * s;
    footer_y_ = out.y + y;
    line(n, defaults_armed_ ? "Really put back the default keys?  Enter / Cross again" : "Put back the default keys", "");
    line(n + 1, "Back", "");
    y += 5 * s;
    c.fill(list_x, y, list_w, std::max(1, s / 2), kFrame);
    y += 6 * s;
    c.text(list_x, y, s, fit_text(pad_edit_ ? pad_edit_note() : values.key_note, static_cast<std::size_t>(list_chars)),
           pad_edit_ ? kEdit : kTitle);
    y += 12 * s;
    c.text(list_x, y, s, fit_text(pad_edit_ ? kEditHint : kHint, static_cast<std::size_t>(list_chars)), kDim);
    y += 12 * s;
    c.text(list_x, y, s, fit_text(kFixed, static_cast<std::size_t>(list_chars)), kDim);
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
