#pragma once
// Boot patches: small, verified changes to a game's program that the console does not make.
//
// Each patch names the disc it was made for (by serial, e.g. SLUS-20649), the main-memory word it changes and the word the
// disc is expected to hold there. A patch is applied only when that word matches, so a different revision of the same disc
// (or a demo) is left alone instead of being corrupted by an address that no longer means the same thing.
//
// This is the native port's form of the PCSX2 .pnach patches that ship with emulators: same address, same word, same reason,
// but applied once to main memory after the boot program loads and checked against the disc instead of blindly written.
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>

namespace ps2::bootpatch {

struct Patch {
    const char *serial;     // the boot program's serial ("SLUS_206.49" -> "SLUS-20649")
    std::uint32_t address;  // main memory, physical address (the 32 MiB at 0)
    std::uint32_t expect;   // the word the disc holds there
    std::uint32_t write;    // what is put there instead
    const char *why;
};

inline constexpr Patch kPatches[] = {
    // Crash Nitro Kart (USA). 0x00344E3C is `bnez v0, 0x344E4C` in the function that starts a .sfd film: it jumps over the
    // "return 1 (did not play)" path when the Sofdec player was created. 0x00000000 makes it fall through to
    // `addiu v0, zero, 1`, the path the game already has for a film it cannot play, so the boot moves on to the menu instead
    // of playing the intro film. Same patch as patches/cnk-skip-movies.pnach in the PCSX2 tree.
    {"SLUS-20649", 0x00344E3Cu, 0x14400003u, 0x00000000u,
     "Crash Nitro Kart (USA): take the film player's \"did not play\" path so the boot does not stop on the intro film"},
};

// Applies every patch listed for `serial` to main memory. `ram` is the 32 MiB at physical address 0. Words that are not the
// expected ones (another revision) are counted in `refused` and left alone. Returns the number of patches applied.
inline int apply(const std::string &serial, std::uint8_t *ram, std::size_t ram_size, std::uint32_t *refused, bool verbose) {
    int applied = 0;
    if (refused) *refused = 0;
    for (const Patch &p : kPatches) {
        if (serial != p.serial) continue;
        if (std::uint64_t{p.address} + 4 > ram_size) {
            if (refused) ++*refused;
            if (verbose) std::fprintf(stderr, "[patch] %s: 0x%08X lies outside main memory, not applied\n", p.serial, p.address);
            continue;
        }
        std::uint32_t word = 0;
        std::memcpy(&word, ram + p.address, 4);
        if (word != p.expect) {
            if (refused) ++*refused;
            if (verbose)
                std::fprintf(stderr, "[patch] %s: 0x%08X holds 0x%08X, expected 0x%08X (another revision?): not applied\n", p.serial, p.address,
                             word, p.expect);
            continue;
        }
        std::memcpy(ram + p.address, &p.write, 4);
        ++applied;
        if (verbose) std::fprintf(stderr, "[patch] %s: 0x%08X 0x%08X -> 0x%08X (%s)\n", p.serial, p.address, p.expect, p.write, p.why);
    }
    return applied;
}

}  // namespace ps2::bootpatch
