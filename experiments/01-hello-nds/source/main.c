#include <nds.h>
#include <stdio.h>

int main(void)
{
    lcdMainOnTop();
    consoleDemoInit();
    printf("Hello Macro!\n");

    while (1) {
        swiWaitForVBlank();
        scanKeys();

        if (keysDown() & KEY_START) {
            break;
        }
    }

    return 0;
}
