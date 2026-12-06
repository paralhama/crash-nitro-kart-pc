#pragma once

// The quick menu (F1, or Select then Start / Guide on a controller): a panel drawn over the game picture in the window, while the game
// waits. This file only knows the entries, the highlight and how the panel looks; host/window.cpp opens it, holds the game, feeds it the
// keys and does what an entry asks for. The panel is a picture made here on the CPU (a built-in 5 x 8 pixel font, our own), which the
// window lays over the game's picture: the WebGPU present pass (runtime/src/gs/gpu/overlay.hpp) or the SDL renderer. The game itself,
// its saved pictures and its save states never see it.

#include <cstdint>
#include <string>
#include <vector>

namespace quickmenu {

enum class Command {
    none, resume, save, load, look, scale, sharp_2d, widescreen, cutscenes, info, fullscreen, keys, quit,
    change_keys,   // the main menu's entry that opens the keys page (the menu switches page by itself)
    key_edit,      // keys page: the highlighted line waits for a key (capturing() is true from now on)
    key_defaults   // keys page: put back the default keys (asked once, like Quit)
};

// What the entries show; the window fills it in before each drawing.
struct Values {
    std::string look;       // "Sharp + smooth edges"
    int scale_now = 1;      // the inner resolution the game runs at
    int scale_next = 1;     // the one written in keys.ini for the next start
    bool scale_locked = false;  // PS2_SCALE is set: keys.ini does not count
    int sharp_now = 1, sharp_next = 1;  // the 2D art filter (0 soft, 1 sharp, 2 sharpest): this run's, and keys.ini's for the next start
    bool sharp_locked = false;  // PS2_SHARP_2D is set
    bool widescreen = true;     // the 16:9 picture (on) or the console's 4:3 (off)
    bool cutscenes = false;     // the game's intro and cutscenes at the next start (true plays them, false opens at the menu)
    int info = 0;               // on-screen information: 0 off, 1 fps only, 2 the details the title shows
    bool fullscreen = false;
    bool blink = false;         // the marks page: the bright half of the blink, while a line waits for its key
    // The Controllers page: the picture of a controller (our own, loaded from beside the program) and what the pads are doing. The
    // picture is straight RGBA with red in the low byte, as the panel is; it is drawn large at the top center, above the key list.
    struct PadView {
        const std::uint32_t *picture = nullptr;
        int width = 0, height = 0;
        bool connected[4] = {};    // the four ports (the console has two; the page shows every pad that is plugged in)
        std::string names[4];      // "DualSense", or "" when the port is empty
        int active = 0;            // the port the picture shows (the page's selected port)
        std::uint16_t buttons = 0; // its buttons, in the console's order (Select L3 R3 Start Up Right Down Left L2 R2 L1 R1 Triangle Circle Cross Square)
        std::uint32_t mapped_actions = 0;  // bit per keymap action that has a key: the marks drawn in purple (a pressed one turns green)
        int left_x = 0, left_y = 0, right_x = 0, right_y = 0;  // its sticks, -32768 to 32767
    } pad;
    // the keys page: one row per button (label and its keys, in the order of keys.ini) and a message line (what the last change did)
    struct KeyRow {
        std::string label, keys;
    };
    std::vector<KeyRow> key_rows;
    std::string key_note;
};

// The panel: straight (not premultiplied) RGBA, one std::uint32_t per pixel with red in the low byte, placed at x, y in window pixels.
struct Picture {
    std::vector<std::uint32_t> rgba;
    int width = 0, height = 0, x = 0, y = 0;
};

class Menu {
public:
    bool is_open() const { return open_; }
    void open();
    void close() { open_ = false; }
    void move(int delta);                      // up (-1) and down (+1), round at the ends
    Command choose();                          // Enter, Cross, a click: what the highlighted entry does (Quit asks once: the first time it only arms itself)
    Command side() const;                      // left and right: the entries that go through values (look, resolution), else none
    bool quit_armed() const { return quit_armed_; }
    bool select_at(int x, int y);
    // --- the keys page (Change keys): the same panel, one line per button ---
    bool on_keys_page() const { return page_ == Page::keys; }
    void set_key_rows(int count) { key_rows_ = count; }  // how many lines the page has (the window knows)
    bool capturing() const { return capturing_; }        // a line waits for the next key or mouse button
    int key_row() const { return selected_; }            // the highlighted line (a button of the controller, in the order of keys.ini)
    void stop_capture() { capturing_ = false; }
    bool back();                                         // from the keys page to the main page; false when already there
    // --- the controller picture's markers (the Controllers page) ---
    // The places are fractions of the picture (0..1). They can be changed in the page itself (F4: drag a marker, the file is
    // written beside keys.ini), so a new picture can be lined up without a rebuild.
    static void load_pad_spots(const std::string &path);   // reads padspots.ini over the built-in places
    static bool save_pad_spots(const std::string &path);   // writes every place back
    static bool pad_spots_changed();                       // a place moved since the file was last read or written
    static std::string pad_spots_path_hint();
    bool pad_edit() const { return pad_edit_; }
    void toggle_pad_edit();                                // F4 on the Controllers page
    bool pad_edit_pick(int x, int y);                      // mouse down (window pixels): pick and drag the nearest marker
    bool pad_edit_drag(int x, int y);                      // mouse motion while the button is held
    bool pad_edit_drop();                                  // mouse up: true when a marker moved and the file must be written
    bool pad_edit_reset();                                 // the right mouse button: the built-in place again
    std::string pad_edit_note() const;                     // "D-pad up  0.245 0.408" while editing
    // Clicking a mark on the picture chooses its button and waits for the next key, like Enter on that line does.
    bool pad_pick(int x, int y);                           // mouse down on a mark: true when it picked a button
    bool pad_hover(int x, int y);                          // mouse motion: the mark under the pointer, for the cursor and its ring
    int pad_hot() const { return pad_hot_; }               // that mark, -1 when the pointer is not over one
    int pad_port() const { return pad_port_; }             // the port the page shows and tests
    void set_pad_port(int port);
    void pad_port_cycle(int delta);                        // Tab: the next port
    void draw(int window_width, int window_height, const Values &values, Picture &out);
    // A small panel with one line of text at the top of the window (for a few seconds after the menu is closed: "Saved", "Loaded")
    static void draw_note(int window_width, int window_height, const std::string &text, Picture &out);
    // The on-screen information (the F1 entry): one or more lines ('\n' between them) at the top left corner, over the game
    static void draw_info(int window_width, int window_height, const std::string &text, Picture &out);

private:
    bool open_ = false;
    int selected_ = 0;
    bool quit_armed_ = false;  // Quit was chosen once; the next Enter ends the game, anything else takes it back
    enum class Page { main, keys } page_ = Page::main;
    int main_selected_ = 0;    // the main page's highlight while the keys page is shown
    int key_rows_ = 0, top_ = 0;  // keys page: number of lines, first line shown
    int keys_shown_ = 0;       // lines the last drawing showed
    bool capturing_ = false;
    bool defaults_armed_ = false;  // "Put back the default keys" was chosen once
    void fit();                // scrolls the keys page so that the highlighted line is shown
    int count() const;         // lines that can be highlighted on the current page
    void draw_keys(int window_width, int window_height, const Values &values, Picture &out);
    int rows_y_ = 0, footer_y_ = 0;
    // where the last drawing put the entries, for the mouse
    int entry_x_ = 0, entry_y_ = 0, entry_w_ = 0, entry_h_ = 0;
    // the controller picture as the last drawing placed it (window pixels), for the marker editor; the marks are fractions of the
    // whole picture, which the page shows cropped to the pad itself, so the source box is kept too
    int pic_x_ = 0, pic_y_ = 0, pic_w_ = 0, pic_h_ = 0;
    int pic_src_x_ = 0, pic_src_y_ = 0, pic_src_w_ = 0, pic_src_h_ = 0;  // the part of the picture on screen
    int pic_full_w_ = 0, pic_full_h_ = 0;                                  // the whole picture the marks belong to
    bool pad_edit_ = false;
    int pad_port_ = 0;
    int pad_spot_ = -1;   // the marker the editor has picked
    int pad_hot_ = -1;    // the mark the pointer is over (a click changes that button's key)
    int pad_drag_ = 0;    // 1: the picked marker follows the mouse, 2: the mouse button was let go (the window saves the file)
    bool spot_screen(int index, int &px, int &py) const;  // a mark's place on the screen, window pixels
    int spot_at(int x, int y) const;                      // the mark under the pointer, -1 when it is over none
};

}  // namespace quickmenu
