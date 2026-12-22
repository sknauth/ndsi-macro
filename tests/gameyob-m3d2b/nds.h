#pragma once

#include <cstdint>

using u8 = std::uint8_t;
using u16 = std::uint16_t;
using u32 = std::uint32_t;
struct PrintConsole {};

constexpr unsigned KEY_A = 1u, KEY_B = 2u, KEY_SELECT = 4u, KEY_START = 8u;
constexpr unsigned KEY_UP = 1u << 6, KEY_DOWN = 1u << 7;
constexpr unsigned KEY_R = 1u << 8, KEY_L = 1u << 9;
constexpr unsigned KEY_TOUCH = 1u << 12, KEY_LID = 1u << 13;
constexpr unsigned PM_BACKLIGHT_TOP = 1u << 2;
constexpr u16 POWER_SWAP_LCDS = 1u << 15;
constexpr u8 VRAM_ENABLE = 0x80;
constexpr u8 VRAM_E_LCD = 0, VRAM_E_MAIN_SPRITE = 2;
constexpr u32 DCAP_ENABLE = 1u << 31;
constexpr u32 DISPLAY_SPR_1D_LAYOUT = 1u << 4, DISPLAY_SPR_ACTIVE = 1u << 12;
constexpr u32 DISPLAY_WIN0_ON = 1u << 13, DISPLAY_WIN1_ON = 1u << 14, DISPLAY_SPR_WIN_ON = 1u << 15;
constexpr u32 DISPLAY_SPRITE_ATTR_MASK = (7u << 4) | (7u << 20) | (1u << 31);
constexpr u16 ATTR0_DISABLED = 1u << 9, ATTR0_SQUARE = 0, ATTR0_COLOR_16 = 0;
constexpr u16 ATTR1_SIZE_64 = 3u << 14;
constexpr u16 ATTR2_PRIORITY(unsigned priority) { return priority << 10; }
constexpr u16 RGB15(unsigned r, unsigned g, unsigned b) { return r | (g << 5) | (b << 10); }

extern u32 REG_DISPCNT, REG_DISPCNT_SUB, REG_DISPCAPCNT;
extern u16 REG_POWERCNT, REG_MASTER_BRIGHT;
extern u8 VRAM_E_CR;
extern u16 VRAM_E[32768], SPRITE_PALETTE[256], OAM[512];
#define SPRITE_GFX VRAM_E

unsigned keysCurrent();
void swiWaitForVBlank();
void vramSetBankE(u8 bank);
void lcdMainOnBottom();
void lcdMainOnTop();
void powerOff(int lights);
bool dmaBusy(int channel);
int enterCriticalSection();
void leaveCriticalSection(int previous);
