#pragma once

#include <cstddef>
#include <cstdint>

namespace ps2::bootstate {

// The menu state the port loads at the start when the cutscenes are off. The bytes are appended to the executable by
// tools/embed_boot_state.py (raw deflate + trailer); this decodes them once, on first use. Returns false when the running
// executable has no such blob (a development build), and the caller then boots normally.
bool state(const std::uint8_t **data, std::size_t *size);

}  // namespace ps2::bootstate
