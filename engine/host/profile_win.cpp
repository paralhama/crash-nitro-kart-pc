// Sampling profiler for the emulation thread on Windows: the same PS2_PROFILE=<file> and PS2_PROFILE_FROM=<frame>
// switches as host/profile.cpp on Linux, but the file is a readable list of the busiest functions (DbgHelp reads the
// symbol table the linker left in ps2run.exe), so no other tool is needed.
//
// A helper thread stops the target thread about every millisecond, reads where it is (the instruction pointer and
// the word on top of the stack, which is the caller when the thread sits at the start of a library function) and lets
// it go on. Two threads can be sampled, each with its own file: the one that called start_profile (the emulation
// thread) and, with PS2_PROFILE_WINDOW=<file>, the window thread as it draws (start_profile_here). A run limited by
// the drawing side spends its time in the second one; the emulation thread then sits in a wait.

#include "profile.hpp"

#include "ps2/system.hpp"

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <timeapi.h>

#include <algorithm>
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cxxabi.h>
#include <functional>
#include <iterator>
#include <map>
#include <string>
#include <thread>
#include <unordered_map>
#include <vector>

namespace {

struct Sample {
    std::uintptr_t pc, caller, caller2, caller3;
};

constexpr std::size_t kMaxSamples = 1'000'000;  // 16 MB; about 15 minutes of sampling, later samples are dropped

std::uint64_t env_frame(const char *name) {
    const char *text = std::getenv(name);
    return text && *text ? std::strtoull(text, nullptr, 10) : 0;
}

// One profiled thread: the handle the sampler stops, the samples, and where the file goes.
struct Profiler {
    HANDLE target = nullptr;
    std::atomic<bool> running{false};
    std::thread thread;
    std::vector<Sample> samples;
    std::atomic<std::size_t> count{0};
    std::uint64_t from = 0, until = 0;  // PS2_PROFILE_FROM / PS2_PROFILE_TO for this thread
    bool armed = false;
    DWORD64 image_begin = 0, image_end = 0;  // ps2run.exe in memory
    const char *who = "the emulation thread";
    const char *path = nullptr;  // where finish_profile_here writes (the window thread's own file)

    void loop();
    void arm();
    void stop();
    void write(const char *file);
};

Profiler g_emulation, g_window;

void Profiler::loop() {
    timeBeginPeriod(1);
    while (running.load(std::memory_order_relaxed)) {
        if (from && ps2::frame_count() < from) {
        } else if (until && ps2::frame_count() >= until) {
            break;
        } else {
            Sample s{};
            bool got = false;
            // nothing that can take a lock (malloc, stdio) may run between Suspend and Resume: the target may hold it
            if (SuspendThread(target) != static_cast<DWORD>(-1)) {
                CONTEXT c{};
                c.ContextFlags = CONTEXT_FULL;
                if (GetThreadContext(target, &c)) {
                    s.pc = static_cast<std::uintptr_t>(c.Rip);
                    // Outside ps2run.exe (a system library: a wait, a copy, a clock): walk the stack with the libraries' unwind tables up to
                    // the first return address inside ps2run.exe, so the sample can be charged to the function of ours that called it.
                    // Only reads memory; the stack cannot change while the thread is stopped.
                    // The two callers above that (caller2, caller3) say who called a library helper of ours (std::filesystem, operator new).
                    if (s.pc < image_begin || s.pc >= image_end) {
                        CONTEXT u = c;
                        const auto up = [&u]() {
                            DWORD64 base = 0;
                            PRUNTIME_FUNCTION entry = RtlLookupFunctionEntry(u.Rip, &base, nullptr);
                            if (entry) {
                                void *handler_data = nullptr;
                                DWORD64 frame = 0;
                                RtlVirtualUnwind(UNW_FLAG_NHANDLER, base, u.Rip, entry, &u, &handler_data, &frame, nullptr);
                            } else {  // a leaf function: the return address is on top of the stack
                                DWORD64 top = 0;
                                SIZE_T read = 0;
                                if (!ReadProcessMemory(GetCurrentProcess(), reinterpret_cast<LPCVOID>(u.Rsp), &top, sizeof top, &read) || read != sizeof top) return false;
                                u.Rip = top;
                                u.Rsp += 8;
                            }
                            return u.Rip != 0;
                        };
                        for (int depth = 0; depth < 16 && up(); ++depth)
                            if (u.Rip >= image_begin && u.Rip < image_end) {
                                s.caller = static_cast<std::uintptr_t>(u.Rip);
                                if (up() && u.Rip >= image_begin && u.Rip < image_end) {
                                    s.caller2 = static_cast<std::uintptr_t>(u.Rip);
                                    if (up() && u.Rip >= image_begin && u.Rip < image_end) s.caller3 = static_cast<std::uintptr_t>(u.Rip);
                                }
                                break;
                            }
                    }
                    got = true;
                }
                ResumeThread(target);
            }
            const std::size_t n = count.load(std::memory_order_relaxed);
            if (got && n < samples.size()) {
                samples[n] = s;
                count.store(n + 1, std::memory_order_relaxed);
            }
        }
        Sleep(1);
    }
    timeEndPeriod(1);
}

void Profiler::arm() {
    if (armed) return;
    armed = true;
    // a real handle of the calling thread: GetCurrentThread() is only a placeholder
    if (!DuplicateHandle(GetCurrentProcess(), GetCurrentThread(), GetCurrentProcess(), &target,
                         THREAD_SUSPEND_RESUME | THREAD_GET_CONTEXT | THREAD_QUERY_INFORMATION, FALSE, 0)) {
        std::fprintf(stderr, "[profile] cannot open %s (error %lu)\n", who, GetLastError());
        return;
    }
    const auto *dos = reinterpret_cast<const IMAGE_DOS_HEADER *>(GetModuleHandleA(nullptr));
    const auto *nt = reinterpret_cast<const IMAGE_NT_HEADERS *>(reinterpret_cast<const char *>(dos) + dos->e_lfanew);
    image_begin = reinterpret_cast<DWORD64>(dos);
    image_end = image_begin + nt->OptionalHeader.SizeOfImage;
    samples.assign(kMaxSamples, Sample{});
    running.store(true);
    thread = std::thread([this] { loop(); });
}

void Profiler::stop() {
    running.store(false);
    if (thread.joinable()) thread.join();
    if (target) {
        CloseHandle(target);
        target = nullptr;
    }
}

std::string demangle(const char *name) {
    int status = 0;
    char *text = abi::__cxa_demangle(name, nullptr, nullptr, &status);
    std::string out = status == 0 && text ? text : name;
    std::free(text);
    return out;
}

struct Symbol {
    std::uint32_t rva;
    std::string name;
};

// The function symbols the linker left in ps2run.exe (COFF symbol table), sorted by address. DbgHelp does not read them.
std::vector<Symbol> load_symbols() {
    std::vector<Symbol> symbols;
    wchar_t path[MAX_PATH] = {};
    GetModuleFileNameW(nullptr, path, MAX_PATH);
    std::FILE *f = _wfopen(path, L"rb");
    if (!f) return symbols;
    std::fseek(f, 0, SEEK_END);
    const long size = std::ftell(f);
    std::fseek(f, 0, SEEK_SET);
    std::vector<unsigned char> file(static_cast<std::size_t>(size));
    const bool ok = size > 0 && std::fread(file.data(), 1, file.size(), f) == file.size();
    std::fclose(f);
    if (!ok) return symbols;
    const auto u32 = [&](std::size_t at) { std::uint32_t v = 0; if (at + 4 <= file.size()) std::memcpy(&v, &file[at], 4); return v; };
    const auto u16 = [&](std::size_t at) { std::uint16_t v = 0; if (at + 2 <= file.size()) std::memcpy(&v, &file[at], 2); return v; };
    const std::size_t pe = u32(0x3C);
    const std::size_t sections = u16(pe + 6), optional = u16(pe + 20);
    const std::size_t table = u32(pe + 12), count = u32(pe + 16);
    if (!table || !count || table + count * 18 > file.size()) return symbols;
    const std::size_t first_section = pe + 24 + optional, strings = table + count * 18;
    for (std::size_t i = 0; i < count;) {
        const std::size_t at = table + i * 18;
        const std::size_t aux = file[at + 17];
        const int section = static_cast<std::int16_t>(u16(at + 12));
        const unsigned storage = file[at + 16];
        i += 1 + aux;
        if (section <= 0 || static_cast<std::size_t>(section) > sections || (storage != 2 && storage != 3)) continue;
        const std::size_t header = first_section + static_cast<std::size_t>(section - 1) * 40;
        if (!(u32(header + 36) & 0x20000000u)) continue;  // not in a section with code
        std::string name;
        if (u32(at) == 0) {
            const std::size_t offset = strings + u32(at + 4);
            if (offset < file.size()) name = reinterpret_cast<const char *>(&file[offset]);
        } else {
            name.assign(reinterpret_cast<const char *>(&file[at]), strnlen(reinterpret_cast<const char *>(&file[at]), 8));
        }
        symbols.push_back({u32(header + 12) + u32(at + 8), std::move(name)});
    }
    std::sort(symbols.begin(), symbols.end(), [](const Symbol &a, const Symbol &b) { return a.rva < b.rva; });
    return symbols;
}

// The exported function of a loaded DLL at or below an address (its nearest export: a guess for unexported code), "?" when none
std::string export_below(HMODULE module, std::uintptr_t address) {
    const auto *base = reinterpret_cast<const unsigned char *>(module);
    const auto *dos = reinterpret_cast<const IMAGE_DOS_HEADER *>(base);
    const auto *nt = reinterpret_cast<const IMAGE_NT_HEADERS *>(base + dos->e_lfanew);
    const IMAGE_DATA_DIRECTORY &dir = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_EXPORT];
    if (!dir.VirtualAddress || !dir.Size) return "?";
    const auto *exports = reinterpret_cast<const IMAGE_EXPORT_DIRECTORY *>(base + dir.VirtualAddress);
    const auto *functions = reinterpret_cast<const DWORD *>(base + exports->AddressOfFunctions);
    const auto *names = reinterpret_cast<const DWORD *>(base + exports->AddressOfNames);
    const auto *ordinals = reinterpret_cast<const WORD *>(base + exports->AddressOfNameOrdinals);
    const auto rva = static_cast<DWORD>(address - reinterpret_cast<std::uintptr_t>(base));
    DWORD best = 0;
    const char *best_name = nullptr;
    for (DWORD i = 0; i < exports->NumberOfNames; ++i) {
        const DWORD f = functions[ordinals[i]];
        if (f <= rva && f >= best && !(f >= dir.VirtualAddress && f < dir.VirtualAddress + dir.Size)) {  // not a forwarder string
            best = f;
            best_name = reinterpret_cast<const char *>(base + names[i]);
        }
    }
    return best_name ? best_name : "?";
}

// "ps2::vu::run_fast(int, unsigned int)" for an address of ps2run.exe, "SomeLibrary.dll!Export" for one of a DLL
std::string describe(std::uintptr_t address, std::uintptr_t image_begin, std::uintptr_t image_end, const std::vector<Symbol> &symbols,
                     std::unordered_map<std::uintptr_t, std::string> &cache) {
    const auto found = cache.find(address);
    if (found != cache.end()) return found->second;
    std::string text;
    if (address >= image_begin && address < image_end) {
        const auto rva = static_cast<std::uint32_t>(address - image_begin);
        const auto it = std::upper_bound(symbols.begin(), symbols.end(), rva, [](std::uint32_t v, const Symbol &s) { return v < s.rva; });
        if (it != symbols.begin()) {
            text = demangle(std::prev(it)->name.c_str());
        } else {
            char hex[32];
            std::snprintf(hex, sizeof hex, "ps2run+0x%x", rva);
            text = hex;
        }
    } else {
        HMODULE module = nullptr;
        char path[MAX_PATH] = {};
        if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, reinterpret_cast<LPCSTR>(address), &module) &&
            GetModuleFileNameA(module, path, MAX_PATH)) {
            const std::string full = path;
            text = full.substr(full.find_last_of(R"(\/)") + 1) + "!" + export_below(module, address);
        } else {
            text = "?";
        }
    }
    cache[address] = text;
    return text;
}

}  // namespace

// PS2_PROFILE_TO=<frame> stops sampling at that frame (the file is still written when the run ends), so one stretch of a scene can be
// profiled alone (the God of War II film: its in-engine part, the full-motion video and what follows have different limits).
void start_profile(std::uint64_t from_frame) {
    g_emulation.from = from_frame;
    g_emulation.until = env_frame("PS2_PROFILE_TO");
    if (!g_emulation.from) g_emulation.arm();
    if (!g_emulation.from && !g_emulation.until) return;
    auto previous = ps2::g_options.on_vblank;
    const std::uint64_t until = g_emulation.until;
    ps2::g_options.on_vblank = [previous, until]() {
        if (g_emulation.from && !g_emulation.armed && ps2::frame_count() == g_emulation.from) g_emulation.arm();
        if (until && ps2::frame_count() == until) g_emulation.running.store(false, std::memory_order_relaxed);
        if (previous) previous();
    };
}

// On the window thread, as it starts drawing: PS2_PROFILE_WINDOW=<file> (PS2_PROFILE_WINDOW_FROM/_TO limit the frames).
void start_profile_here() {
    const char *path = std::getenv("PS2_PROFILE_WINDOW");
    if (!path || !*path) return;
    g_window.who = "the window (drawing) thread";
    g_window.path = path;
    g_window.from = env_frame("PS2_PROFILE_WINDOW_FROM");
    g_window.until = env_frame("PS2_PROFILE_WINDOW_TO");
    g_window.arm();  // the sampler skips the frames before PS2_PROFILE_WINDOW_FROM itself
    std::fprintf(stderr, "[profile] window thread: %s%s\n", g_window.armed ? "sampling into " : "cannot sample into ", path);
}

void Profiler::write(const char *file) {
    const std::size_t total = count.load();
    std::FILE *f = std::fopen(file, "w");
    if (!f) return;
    const auto *dos = reinterpret_cast<const IMAGE_DOS_HEADER *>(GetModuleHandleA(nullptr));
    const auto *nt = reinterpret_cast<const IMAGE_NT_HEADERS *>(reinterpret_cast<const char *>(dos) + dos->e_lfanew);
    const std::uintptr_t begin = reinterpret_cast<std::uintptr_t>(dos), end = begin + nt->OptionalHeader.SizeOfImage;
    const std::vector<Symbol> symbols = load_symbols();
    std::unordered_map<std::uintptr_t, std::string> names;
    std::map<std::string, std::uint64_t> self, outside, callers, pairs, inclusive, chains;
    std::uint64_t in_program = 0;
    for (std::size_t i = 0; i < total; ++i) {
        const Sample &s = samples[i];
        if (s.pc >= begin && s.pc < end) {
            const std::string name = describe(s.pc, begin, end, symbols, names);
            ++self[name];
            ++inclusive[name];
            ++in_program;
        } else {
            const std::string name = describe(s.pc, begin, end, symbols, names);
            ++outside[name];
            const std::string caller = s.caller >= begin && s.caller < end ? describe(s.caller, begin, end, symbols, names) : std::string("?");
            ++callers[caller];
            ++inclusive[caller];
            ++pairs[name + "  <-  " + caller];
            std::string chain = name + "  <-  " + caller;
            for (const std::uintptr_t a : {s.caller2, s.caller3})
                if (a) chain += "  <-  " + describe(a, begin, end, symbols, names);
            ++chains[chain];
        }
    }
    const auto sorted = [](const std::map<std::string, std::uint64_t> &m) {
        std::vector<std::pair<std::string, std::uint64_t>> v(m.begin(), m.end());
        std::sort(v.begin(), v.end(), [](const auto &a, const auto &b) { return a.second > b.second; });
        return v;
    };
    const auto percent = [&](std::uint64_t n) { return total ? 100.0 * static_cast<double>(n) / static_cast<double>(total) : 0.0; };
    std::fprintf(f, "# %zu samples of %s (about one per millisecond of wall time), %llu of them inside ps2run.exe\n", total, who,
                 static_cast<unsigned long long>(in_program));
    std::fprintf(f, "# percent of all samples, samples, function\n\n# where the thread was, in ps2run.exe\n");
    std::size_t shown = 0;
    for (const auto &[name, hits] : sorted(self))
        if (shown++ < 60) std::fprintf(f, "%5.1f%% %7llu  %s\n", percent(hits), static_cast<unsigned long long>(hits), name.c_str());
    std::fprintf(f, "\n# where the thread was, outside ps2run.exe (system libraries)\n");
    shown = 0;
    for (const auto &[name, hits] : sorted(outside))
        if (shown++ < 20) std::fprintf(f, "%5.1f%% %7llu  %s\n", percent(hits), static_cast<unsigned long long>(hits), name.c_str());
    std::fprintf(f, "\n# the function of ps2run.exe that called into the system libraries at those moments (found by unwinding the stack)\n");
    shown = 0;
    for (const auto &[name, hits] : sorted(callers))
        if (shown++ < 20) std::fprintf(f, "%5.1f%% %7llu  %s\n", percent(hits), static_cast<unsigned long long>(hits), name.c_str());
    std::fprintf(f, "\n# system library function  <-  its caller in ps2run.exe\n");
    shown = 0;
    for (const auto &[name, hits] : sorted(pairs))
        if (shown++ < 30) std::fprintf(f, "%5.1f%% %7llu  %s\n", percent(hits), static_cast<unsigned long long>(hits), name.c_str());
    std::fprintf(f, "\n# the same with two more callers in ps2run.exe\n");
    shown = 0;
    for (const auto &[name, hits] : sorted(chains))
        if (shown++ < 30) std::fprintf(f, "%5.1f%% %7llu  %s\n", percent(hits), static_cast<unsigned long long>(hits), name.c_str());
    std::fprintf(f, "\n# functions of ps2run.exe with the system library time they caused added in\n");
    shown = 0;
    for (const auto &[name, hits] : sorted(inclusive))
        if (shown++ < 60) std::fprintf(f, "%.1f%% %7llu  %s\n", percent(hits), static_cast<unsigned long long>(hits), name.c_str());
    std::fclose(f);
}

void finish_profile_here() {
    if (!g_window.armed) return;
    g_window.stop();
    if (g_window.path) g_window.write(g_window.path);
    std::fprintf(stderr, "[profile] window thread: %zu samples written to %s\n", g_window.count.load(), g_window.path ? g_window.path : "?");
}

void write_profile(const char *path) {
    g_emulation.stop();
    g_emulation.write(path);
}
