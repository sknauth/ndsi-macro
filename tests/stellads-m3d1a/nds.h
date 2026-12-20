#ifndef STELLADS_TEST_NDS_H
#define STELLADS_TEST_NDS_H

#include <cstdint>

using u8 = std::uint8_t;
using u16 = std::uint16_t;
using u32 = std::uint32_t;

constexpr u16 KEY_A = 1u << 0;
constexpr u16 KEY_B = 1u << 1;
constexpr u16 KEY_SELECT = 1u << 2;
constexpr u16 KEY_START = 1u << 3;
constexpr u16 KEY_RIGHT = 1u << 4;
constexpr u16 KEY_LEFT = 1u << 5;
constexpr u16 KEY_UP = 1u << 6;
constexpr u16 KEY_DOWN = 1u << 7;
constexpr u16 KEY_R = 1u << 8;
constexpr u16 KEY_L = 1u << 9;
constexpr u16 KEY_Y = 1u << 11;
constexpr u16 KEY_TOUCH = 1u << 12;
constexpr u16 KEY_LID = 1u << 13;

constexpr u32 POWER_SWAP_LCDS = 0x18000;
constexpr unsigned PM_BACKLIGHT_TOP = 1u << 3;
constexpr u32 IRQ_TIMER2 = 1u << 5;
constexpr unsigned FIFO_USER_01 = 8;
constexpr u32 DCAP_ENABLE = 1u << 31;
constexpr u8 VRAM_ENABLE = 1u << 7;
constexpr u8 VRAM_E_LCD = 0;
constexpr u8 VRAM_E_MAIN_SPRITE = 2;
constexpr u32 DISPLAY_SPR_ACTIVE = 1u << 12;
constexpr u32 DISPLAY_SPR_1D_LAYOUT = 1u << 4;
constexpr u32 DISPLAY_SPRITE_ATTR_MASK = (7u << 4) | (7u << 20) | (1u << 31);
constexpr u16 ATTR0_DISABLED = 1u << 9;
constexpr u16 ATTR0_SQUARE = 0;
constexpr u16 ATTR0_COLOR_16 = 0;
constexpr u16 ATTR1_SIZE_64 = 3u << 14;
constexpr u16 ATTR2_PRIORITY(unsigned priority) { return priority << 10; }
constexpr u16 RGB15(unsigned r, unsigned g, unsigned b) { return r | (g << 5) | (b << 10); }

extern u16 REG_POWERCNT;
extern u32 REG_IE, REG_DISPCNT, REG_DISPCAPCNT;
extern u16 REG_MASTER_BRIGHT;
extern u8 VRAM_E_CR;
extern u16 VRAM_E[32768], OAM[512], SPRITE_PALETTE[256];
#define SPRITE_GFX VRAM_E

unsigned keysCurrent();
void lcdSwap();
void lcdMainOnBottom();
void lcdMainOnTop();
void powerOff(int bits);
void irqEnable(u32 bits);
void irqDisable(u32 bits);
void fifoSendValue32(unsigned channel, u32 message);
void vramSetBankE(u8 mode);
bool dmaBusy(unsigned channel);
void swiWaitForVBlank();

#endif
