#pragma once

struct devoptab_t {
    const char *name;
};

const devoptab_t *GetDeviceOpTab(const char *path);
