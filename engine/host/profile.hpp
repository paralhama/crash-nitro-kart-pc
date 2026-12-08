#pragma once

#include <cstdint>

// PS2_PROFILE=<file> and PS2_PROFILE_FROM=<frame>: the sampling profiler of the emulation thread (docs/profile).
void start_profile(std::uint64_t from_frame);
void write_profile(const char *path);

// PS2_PROFILE_WINDOW=<file>: the same sampler for the thread that draws (the window thread, render_pending), which is where a run limited
// by the drawing side spends its time. start_profile_here is called on that thread as it starts; finish_profile_here writes the file when
// its loop ends. Both do nothing when the variable is not set.
void start_profile_here();
void finish_profile_here();
