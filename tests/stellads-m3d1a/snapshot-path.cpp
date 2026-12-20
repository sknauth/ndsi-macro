#include "savestate.h"

#include <cassert>
#include <cstdio>
#include <filesystem>
#include <string>

namespace fs = std::filesystem;

int main()
{
    assert(!SaveStateAvailable(false));
    SetSaveStateRom("sd:/ROMS/Atari/My Game.A26");
    assert(std::string(SaveStatePath()) == "sd:/ROMS/Atari/sav/my game.sav");
    SetSaveStateRom("fat:/Game.BIN");
    assert(std::string(SaveStatePath()) == "fat:/sav/game.sav");
    SetSaveStateRom("/ROMS/Atari/Test.a26");
    assert(std::string(SaveStatePath()) == "/ROMS/Atari/sav/test.sav");
    SetSaveStateRom("sd:game.a26");
    assert(!SaveStatePath());
    SetSaveStateRom("game");
    assert(!SaveStatePath());
    const auto longPath = "sd:/" + std::string(5000, 'a') + "/game.a26";
    SetSaveStateRom(longPath.c_str());
    assert(!SaveStatePath());

    const auto directory = fs::current_path();
    fs::create_directory("Carts");
    SetSaveStateRom("Carts/Game.A26");
    const auto save = directory / "Carts/sav/game.sav";
    assert(SaveStateAvailable(false) && !SaveStateAvailable(true));
    fs::current_path("Carts");
    assert(SaveStatePath() == save.string());
    assert(EnsureSaveStateDirectory() && EnsureSaveStateDirectory());
    assert(fs::is_directory(save.parent_path()));
    fs::create_directory(save);
    assert(!SaveStateAvailable(true));
    fs::remove(save);
    auto *file = std::fopen(SaveStatePath(), "wb");
    assert(file && std::fclose(file) == 0);
    assert(SaveStateAvailable(true));
    SetSaveStateRom("Second.bin");
    assert(SaveStatePath() == (directory / "Carts/sav/second.sav").string());
    std::puts("StellaDS native save-state paths passed");
}
