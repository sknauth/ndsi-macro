#include <cassert>
#include <cstdio>
#include <cstring>
#include <unistd.h>
#include <sys/stat.h>

#include "nds.h"
#include "gbcpu.h"
#include "gbgfx.h"
#include "gbsnd.h"
#include "gameboy.h"
#include "inputhelper.h"
#include "mmu.h"
#include "sgb.h"

Registers gbRegs;
clockStruct gbClock;
int halt, ime, doubleSpeed, gbMode, romBank, currentRamBank, wramBank, vramBank;
int memoryModel, scanlineCounter, timerCounter, phaseCounter, dividerCounter, serialCounter;
int timerPeriod, cyclesToEvent;
long periods[4];
bool ramEnabled, biosOn, biosExists, transferReady, suspendStateExists, autoSavingEnabled;
int numRamBanks = 1, ramSize = 2, MBC = MBC3;
u8 bgPaletteData[0x40], sprPaletteData[0x40], vram[2][0x2000], wram[8][0x1000];
u8 hramBuffer[0x200], ramBuffer[0x2000];
u8 *const hram = hramBuffer, *const ioRam = hramBuffer;
u8 *externRam = ramBuffer;
u8 HuC3Mode, HuC3Value, HuC3Shift;
bool sgbMode;
int sgbPacketLength, sgbPacketsTransferred, sgbPacketBit;
u8 sgbCommand, gfxMask, sgbMap[20*18];

namespace {
// Use a different identifier from the host libc basename function.
char snapshotBasename[] = "roms/cart";
unsigned sramWrites, soundRefreshes, gfxRefreshes, nativeErrors;
void printMenuMessage(const char *) { ++nativeErrors; }
}

int saveGame() { ++sramWrites; return 0; }
void refreshGFX() { ++gfxRefreshes; }
void refreshSND() { ++soundRefreshes; }
void mapMemory() {}
void setDoubleSpeed(int) {}

#define basename snapshotBasename
#define siprintf std::sprintf
#include "native-snapshot.inc"
#undef basename

int main()
{
    assert(mkdir("roms", 0700) == 0);

    constexpr int slot = 7;
    const char *path = "roms/cart.ys7";
    assert(!checkStateExists(slot));
    assert(loadState(slot, false) != 0 && !nativeErrors);
    assert(loadState(slot, true) != 0 && nativeErrors == 1);
    assert(mkdir(path, 0700) == 0);
    assert(!saveState(slot));
    assert(rmdir(path) == 0);

    assert(symlink("/dev/full", path) == 0);
    assert(!saveState(slot));
    assert(unlink(path) == 0);

    gbRegs.pc.w = 0x1234;
    ramBuffer[1] = 0x56;
    gbClock.mbc3.s = 17;
    assert(saveState(slot) && checkStateExists(slot) && !checkStateExists(6));
    assert(!sramWrites);
    gbRegs.pc.w = ramBuffer[1] = gbClock.mbc3.s = 0;
    assert(loadState(slot, false) == 0);
    assert(gbRegs.pc.w == 0x1234 && ramBuffer[1] == 0x56 && gbClock.mbc3.s == 17);
    assert(gfxRefreshes == 1 && !sramWrites && !soundRefreshes);

    autoSavingEnabled = true;
    assert(loadState(slot, true) == 0);
    assert(gfxRefreshes == 2 && sramWrites == 1 && soundRefreshes == 1);

    assert(saveState(-1) && access("roms/cart.yss", R_OK) == 0);
    suspendStateExists = true;
    assert(loadState(-1, true) == 0 && !suspendStateExists && access("roms/cart.yss", F_OK) != 0);
    assert(gfxRefreshes == 3 && sramWrites == 1 && soundRefreshes == 2);

    FILE *invalid = std::fopen(path, "wb");
    assert(invalid && std::fclose(invalid) == 0);
    gbRegs.pc.w = 0x5555;
    assert(loadState(slot, false) != 0 && gbRegs.pc.w == 0x5555);
    invalid = std::fopen(path, "wb");
    const int futureVersion = 9999;
    assert(invalid && std::fwrite(&futureVersion, sizeof(int), 1, invalid) == 1 && std::fclose(invalid) == 0);
    assert(loadState(slot, true) != 0 && gbRegs.pc.w == 0x5555);
    assert(nativeErrors == 2 && gfxRefreshes == 3 && sramWrites == 1 && soundRefreshes == 2);
    std::puts("PASS native snapshot paths, round trip, SRAM policy and I/O status");
}
