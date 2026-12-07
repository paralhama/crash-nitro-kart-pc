#pragma once

#include <functional>

bool open_window(bool fullscreen);
// the 'cutscenes' line of keys.ini read by open_window: true when the intro and cutscenes should play this start
bool cutscenes_enabled();
int run_window(const std::function<int()> &emulate);
// reads SDL's events, the keyboard and the game controllers into the console's two controller ports (once a frame in a window
// run); host/pad_test.cpp calls it without a window
void poll_input();
// One line of text in a system box: the errors a double-click has nowhere else to show (no console, no log file yet).
void show_error_box(const char *text);
