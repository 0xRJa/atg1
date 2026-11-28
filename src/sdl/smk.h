#ifndef SMK_H
#define SMK_H

#include <stdint.h>

/*
 * Startup-movie Smacker decoder. Written from the public format notes at
 * https://wiki.multimedia.cx/index.php/Smacker
 */

#ifdef __cplusplus
extern "C" {
#endif

typedef struct SmkFile SmkFile;

SmkFile* Smk_Open(const char* path);
void Smk_Close(SmkFile* smk);

uint32_t Smk_Width(const SmkFile* smk);
uint32_t Smk_Height(const SmkFile* smk);
uint32_t Smk_FrameCount(const SmkFile* smk);
/* Display time of one frame in microseconds, kept exact rather than in whole ms. */
uint64_t Smk_FrameUs(const SmkFile* smk);

/* Track 0, when the file has Huffman-DPCM or raw PCM rather than Bink audio. */
int32_t Smk_HasAudio(const SmkFile* smk);
uint32_t Smk_AudioRate(const SmkFile* smk);
uint32_t Smk_AudioChannels(const SmkFile* smk);
uint32_t Smk_AudioBits(const SmkFile* smk);

/* Advances one frame. Palette, pixels, and audio then describe that frame. */
int32_t Smk_Next(SmkFile* smk);
const uint8_t* Smk_Palette(const SmkFile* smk);
const uint8_t* Smk_Pixels(const SmkFile* smk);
const uint8_t* Smk_Audio(const SmkFile* smk, uint32_t* size_bytes);

#ifdef __cplusplus
}
#endif

#endif
