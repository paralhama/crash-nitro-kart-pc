// The built-in boot state: the menu snapshot the port loads at the start when the cutscenes are off, so the game opens at the menu
// without the logos and the attract scene. The compressed state is appended to the executable (tools/embed_boot_state.py): the
// last 24 bytes are an 8-byte magic, the compressed size and the plain size (little endian), and the raw-deflate stream sits
// before them. Nothing on disk names it: a player cannot edit or remove the state without breaking the magic, and the port then
// simply boots normally.
#include "boot_state.hpp"

#include "../recomp/chdunpack/codecs.hpp"
#include "ps2/os.hpp"

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <exception>
#include <fstream>
#include <string>
#include <vector>

#ifdef _WIN32
#include <windows.h>
#else
#include <unistd.h>
#endif

namespace {

constexpr char kMagic[8] = {'P', 'S', '2', 'B', 'O', 'O', 'T', '1'};
constexpr std::size_t kTrailer = 8 + 8 + 8;  // magic, compressed size, plain size

bool executable_path(std::string &path) {
#ifdef _WIN32
    std::wstring buffer(32768, L'\0');
    const DWORD length = GetModuleFileNameW(nullptr, buffer.data(), static_cast<DWORD>(buffer.size()));
    if (!length || length >= buffer.size()) return false;
    buffer.resize(length);
    path = ps2::os::utf8(buffer);
    return true;
#else
    char buffer[4096];
    const ssize_t length = readlink("/proc/self/exe", buffer, sizeof buffer);
    if (length <= 0) return false;
    path.assign(buffer, static_cast<std::size_t>(length));
    return true;
#endif
}

bool read_tail(const std::string &path, std::vector<std::uint8_t> &compressed, std::uint64_t &plain) {
    std::ifstream in(ps2::os::path(path), std::ios::binary);
    if (!in) return false;
    in.seekg(0, std::ios::end);
    const std::streamoff length = in.tellg();
    if (length < static_cast<std::streamoff>(kTrailer)) return false;
    in.seekg(length - static_cast<std::streamoff>(kTrailer));
    std::uint8_t trailer[kTrailer] = {};
    if (!in.read(reinterpret_cast<char *>(trailer), sizeof trailer)) return false;
    if (std::memcmp(trailer, kMagic, sizeof kMagic) != 0) return false;
    std::uint64_t compressed_size = 0, plain_size = 0;
    std::memcpy(&compressed_size, trailer + 8, 8);
    std::memcpy(&plain_size, trailer + 16, 8);
    // A sane state: the console's 32 MiB of main memory and the rest fit well under 1 GiB.
    if (compressed_size == 0 || compressed_size > (std::uint64_t{1} << 30)) return false;
    if (plain_size == 0 || plain_size > (std::uint64_t{1} << 30)) return false;
    if (compressed_size > static_cast<std::uint64_t>(length) - kTrailer) return false;
    in.seekg(length - static_cast<std::streamoff>(kTrailer + compressed_size));
    compressed.resize(static_cast<std::size_t>(compressed_size));
    if (!in.read(reinterpret_cast<char *>(compressed.data()), static_cast<std::streamsize>(compressed.size()))) return false;
    plain = plain_size;
    return true;
}

bool decode(const std::vector<std::uint8_t> &compressed, std::uint64_t plain, std::vector<std::uint8_t> &out) {
    try {
        out.resize(static_cast<std::size_t>(plain));
        const std::size_t written = inflate_raw(compressed.data(), compressed.size(), out.data(), out.size());
        return written == out.size();
    } catch (const std::exception &e) {
        std::fprintf(stderr, "[boot] the built-in menu state is damaged (%s); booting normally\n", e.what());
        return false;
    }
}

}  // namespace

namespace ps2::bootstate {

bool state(const std::uint8_t **data, std::size_t *size) {
    static std::vector<std::uint8_t> decoded;
    static bool tried = false, available = false;
    if (!tried) {
        tried = true;
        std::string path;
        std::vector<std::uint8_t> compressed;
        std::uint64_t plain = 0;
        if (executable_path(path) && read_tail(path, compressed, plain) && decode(compressed, plain, decoded)) {
            available = true;
            std::fprintf(stderr, "[boot] the built-in menu state is ready (%llu KB, from %s)\n",
                         static_cast<unsigned long long>(decoded.size() >> 10), path.c_str());
        }
    }
    if (!available) return false;
    if (data) *data = decoded.data();
    if (size) *size = decoded.size();
    return true;
}

}  // namespace ps2::bootstate
