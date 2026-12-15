#ifndef GIMLIDS_QUIT_TEST_PLATFORM_H
#define GIMLIDS_QUIT_TEST_PLATFORM_H

#include <cstdint>

using u16 = std::uint16_t;
using u32 = std::uint32_t;

constexpr u32 KEY_A = 1u << 0;
constexpr u32 KEY_B = 1u << 1;
constexpr u32 KEY_DOWN = 1u << 7;
constexpr u32 KEY_R = 1u << 8;
constexpr u32 KEY_L = 1u << 9;
constexpr u32 KEY_TOUCH = 1u << 12;
constexpr u32 KEY_LID = 1u << 13;
constexpr u32 POWER_SWAP_LCDS = 1u << 15;

extern u32 REG_POWERCNT;
extern std::int8_t currentBrightness;
extern u16 dimDampen;
u32 keysCurrent();
void swiWaitForVBlank();
u16 *bgGetMapPtr(int bg);
void setBrightness(int screen, int value);
void lcdMainOnTop();
void lcdMainOnBottom();
void DSPrint(int x, int y, int highlight, char *message);

struct Cartridge {
    void CartFrame();
    bool FlushPendingWrites();
    bool PersistFlash();
    unsigned dirtyFlash = 0;
    unsigned attempts = 0;
    bool writable = true;
    bool flashWriteFailed = false;
};

enum class DiskQuitStatus { Ready, Busy, WriteFailed };

struct Drive {
    DiskQuitStatus FlushPendingWrites();
    DiskQuitStatus status = DiskQuitStatus::Ready;
    unsigned checks = 0;
};

struct C64 {
    bool IsPaused() const;
    void Pause();
    void Resume();
    Cartridge *TheCart;
    Drive *TheIEC;
    Drive *TheJob1541;
    bool paused = false;
};

#endif
