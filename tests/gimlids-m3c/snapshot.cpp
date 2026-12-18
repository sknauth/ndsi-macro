#include <cassert>
#include <cstdio>
#include <cstring>
#include <string>
#include <sys/stat.h>

enum class SnapshotLoadResult { Loaded, Invalid, ResetAfterFailure };
struct DrivePrefs { char DrivePath[2][256]{}; bool TrueDrive = false; };
DrivePrefs TheDrivePrefs;
struct { bool reuType = false; } myConfig;
constexpr int SNAPSHOT_VERSION = 4;
constexpr unsigned MAX_NUM_HALFTRACKS = 84;
unsigned char CompressBuffer[300 * 1024], REU_RAM[256 * 1024];

void iprintf(const char *) {}

struct MOS6510State { int marker; };
struct REUState { int marker; };
struct Job1541State { unsigned current_halftrack, cycles_per_byte; };
struct Chip {
    unsigned updates = 0;
    template <typename State> void SetState(const State *) { ++updates; }
};

int lzav_decompress(const unsigned char *src, unsigned char *, int length, int size)
{
    return length == 1 && *src == 42 ? size : -1;
}

struct C64 {
    bool SaveSnapshot(const char *);
    SnapshotLoadResult LoadSnapshot(const char *);
    bool LoadCPUState(FILE *);
    bool LoadREUState(FILE *);
    bool Load1541JobState(FILE *);

    unsigned char Color[0x400]{}, RAM[0x10000]{};
    Chip cpu, reu, job;
    Chip *TheCPU = &cpu, *TheREU = &reu, *TheJob1541 = &job;
    unsigned resets = 0, vicReads = 0;
    int cpuSave = 1, driveSave = 1;

    void Reset() { ++resets; }
    void NewPrefs(DrivePrefs *) {}
    bool SaveVICState(FILE *f) { return fputc('V', f) != EOF; }
    bool SaveSIDState(FILE *f) { return fputc('S', f) != EOF; }
    bool SaveCIAState(FILE *f) { return fputc('I', f) != EOF; }
    int SaveCPUState(FILE *f)
    {
        if (cpuSave != 1) return cpuSave;
        const int length = 1;
        const MOS6510State state{7};
        assert(fwrite(&length, sizeof(length), 1, f) == 1 && fputc(42, f) == 42);
        assert(fwrite(Color, sizeof(Color), 1, f) == 1 && fwrite(&state, sizeof(state), 1, f) == 1);
        return 1;
    }
    bool SaveCARTState(FILE *f) { return fputc('C', f) != EOF; }
    bool SaveREUState(FILE *) { return true; }
    int Save1541State(FILE *f) { return driveSave == 1 ? fputc('D', f) != EOF : driveSave; }
    bool Save1541JobState(FILE *f)
    {
        const Job1541State state{36, 30};
        return fwrite(&state, sizeof(state), 1, f) == 1;
    }
    bool LoadVICState(FILE *f) { ++vicReads; return fgetc(f) == 'V'; }
    bool LoadSIDState(FILE *f) { return fgetc(f) == 'S'; }
    bool LoadCIAState(FILE *f) { return fgetc(f) == 'I'; }
    bool LoadCARTState(FILE *f) { return fgetc(f) == 'C'; }
    bool Load1541State(FILE *f) { assert(TheDrivePrefs.TrueDrive); return fgetc(f) == 'D'; }
};

#include "native_snapshot.inc"

void Modify(const char *filename, long offset, const void *bytes, std::size_t count)
{
    FILE *f = fopen(filename, "r+b");
    assert(f && fseek(f, offset, SEEK_SET) == 0 && fwrite(bytes, count, 1, f) == 1 && fclose(f) == 0);
}

int main()
{
    C64 c64;
    constexpr char path[] = "test.gss";
    using Result = SnapshotLoadResult;
    assert(c64.LoadSnapshot("missing.gss") == Result::Invalid && c64.resets == 0);
    {
        FILE *f = fopen(path, "wb");
        assert(f && fputs("GimliSnapshot", f) >= 0 && fclose(f) == 0);
    }
    assert(c64.LoadSnapshot(path) == Result::Invalid && c64.resets == 0 && c64.vicReads == 0);

    assert(c64.SaveSnapshot(path));
    const unsigned char unknownFlags = 0x80;
    Modify(path, sizeof(SNAPSHOT_HEADER), &unknownFlags, 1);
    assert(c64.LoadSnapshot(path) == Result::Invalid && c64.resets == 0 && c64.vicReads == 0);
    assert(c64.SaveSnapshot(path) && c64.LoadSnapshot(path) == Result::Loaded);
    assert(c64.resets == 0 && c64.vicReads == 2 && c64.cpu.updates == 1);
    std::puts("PASS snapshot header rejection and native component sequence");

    constexpr auto LengthOffset = sizeof(SNAPSHOT_HEADER) - 1 + 2 + 3;
    for (const int length : {-1, 0, 300 * 1024 + 1}) {
        assert(c64.SaveSnapshot(path));
        Modify(path, LengthOffset, &length, sizeof(length));
        assert(c64.LoadSnapshot(path) == Result::ResetAfterFailure);
    }
    assert(c64.SaveSnapshot(path));
    const unsigned char badCompression = 0;
    Modify(path, LengthOffset + sizeof(int), &badCompression, 1);
    assert(c64.LoadSnapshot(path) == Result::ResetAfterFailure && c64.resets == 4 && c64.cpu.updates == 1);
    myConfig.reuType = true;
    assert(c64.SaveSnapshot(path));
    assert(c64.LoadSnapshot(path) == Result::ResetAfterFailure);
    myConfig.reuType = false;
    std::puts("PASS compressed input bounds, decode failure and late reset classification");

    TheDrivePrefs.TrueDrive = true;
    strcpy(TheDrivePrefs.DrivePath[0], "saved.d64");
    assert(c64.SaveSnapshot(path) && c64.LoadSnapshot(path) == Result::Loaded && c64.job.updates == 1);
    FILE *f = fopen(path, "r+b");
    const unsigned invalidHead = MAX_NUM_HALFTRACKS;
    assert(f && fseek(f, -static_cast<long>(sizeof(Job1541State)), SEEK_END) == 0 &&
           fwrite(&invalidHead, sizeof(invalidHead), 1, f) == 1 && fclose(f) == 0);
    TheDrivePrefs.TrueDrive = false;
    strcpy(TheDrivePrefs.DrivePath[0], "current.d64");
    assert(c64.LoadSnapshot(path) == Result::ResetAfterFailure && c64.job.updates == 1);
    assert(!TheDrivePrefs.TrueDrive && strcmp(TheDrivePrefs.DrivePath[0], "current.d64") == 0);
    std::puts("PASS True Drive restore ordering and recovery of mounted preferences");

    c64.cpuSave = -1;
    assert(!c64.SaveSnapshot(path));
    c64.cpuSave = 1;
    TheDrivePrefs.TrueDrive = true;
    c64.driveSave = -1;
    assert(!c64.SaveSnapshot(path));
    c64.driveSave = 1;
    assert(!c64.SaveSnapshot("/dev/full"));
    std::puts("PASS incomplete CPU/drive saves and buffered write failure");
}
