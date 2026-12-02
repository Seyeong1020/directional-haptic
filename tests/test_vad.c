#include <stdio.h>
#include <assert.h>
#include "vad.h"

int main(void)
{
    int32_t silence[] = {0, 0, 0, 0};
    int32_t noise[] = {100, -100, 100, -100};
    int32_t loud[] = {
        100000, -100000, 100000, -100000
    };
    int32_t dc[] = {
        100000, 100000, 100000, 100000
    };

    assert(!vad_analyze(silence, silence, 4).active);
    assert(!vad_analyze(noise, noise, 4).active);
    assert(vad_analyze(loud, noise, 4).active);
    assert(vad_analyze(noise, loud, 4).active);
    assert(!vad_analyze(dc, dc, 4).active);

    printf("All VAD tests passed!\n");

    return 0;
}