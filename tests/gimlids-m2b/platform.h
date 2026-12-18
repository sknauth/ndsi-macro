#ifndef GIMLIDS_QUIT_TEST_PLATFORM_H
#define GIMLIDS_QUIT_TEST_PLATFORM_H

#include <cstdint>

using u16 = std::uint16_t;
using u32 = std::uint32_t;
using u8 = std::uint8_t;

constexpr u32 KEY_A = 1u << 0;
constexpr u32 KEY_B = 1u << 1;
constexpr u32 KEY_SELECT = 1u << 2;
constexpr u32 KEY_START = 1u << 3;
constexpr u32 KEY_UP = 1u << 6;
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

#ifdef GIMLIDS_M3B
constexpr u32 DISPLAY_SPR_ACTIVE = 1u << 12;
constexpr u32 DISPLAY_SPR_1D_LAYOUT = 1u << 4;
constexpr u32 DISPLAY_SPRITE_ATTR_MASK = (7u << 4) | (7u << 20) | (1u << 31);
constexpr u8 VRAM_D_SUB_SPRITE = 4;
constexpr u8 VRAM_E_MAIN_SPRITE = 2;
constexpr u16 RGB15(unsigned r, unsigned g, unsigned b) { return r | (g << 5) | (b << 10); }
extern u32 REG_DISPCNT, REG_DISPCNT_SUB;
extern u16 REG_MASTER_BRIGHT, REG_MASTER_BRIGHT_SUB;
extern u8 VRAM_D_CR, VRAM_E_CR;
extern u16 OAM[512], OAM_SUB[512];
extern u16 SPRITE_PALETTE[16], SPRITE_PALETTE_SUB[16];
extern u16 SPRITE_GFX[6144], SPRITE_GFX_SUB[6144];
void vramSetBankD(u8 mode);
void vramSetBankE(u8 mode);
#endif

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

#ifdef GIMLIDS_M3C
enum class SnapshotLoadResult { Loaded, Invalid, ResetAfterFailure };
struct DrivePrefs {
    char DrivePath[2][256]{};
    bool TrueDrive = false;
};
extern DrivePrefs TheDrivePrefs;
extern char CartFilename[256];
void check_and_make_sav_directory();
class C64;
u8 MainMenu(C64 *);
#endif

struct C64 {
    bool IsPaused() const;
    void Pause();
    void Resume();
#ifdef GIMLIDS_M3C
    bool HasSnapshotMedia() const;
    bool SaveSnapshot(const char *path);
    SnapshotLoadResult LoadSnapshot(const char *path);
    void RemoveCart();
    void PatchKernal(bool);
    void Reset();
#endif
    Cartridge *TheCart;
    Drive *TheIEC;
    Drive *TheJob1541;
    bool paused = false;
};

#endif
