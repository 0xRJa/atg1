#include "pcm_stream.h"

#define PCM_FMT_PCM        1
#define PCM_FMT_EXTENSIBLE 0xFFFE
#define PCM_SIZE_UNKNOWN   0xFFFFFFFFu /* streaming writers' data-size placeholder */

struct PcmReader {
    SDL_IOStream* io;
    SDL_AudioSpec spec;
    uint32_t      data_offset;
    uint32_t      pcm_length;
    int32_t       datarate;
    int32_t       frame_bytes;
    int32_t       read_failed;
};

/* KSDATAFORMAT_SUBTYPE_PCM */
static const uint8_t kPcmSubformat[16] = {
    0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x10, 0x00,
    0x80, 0x00, 0x00, 0xaa, 0x00, 0x38, 0x9b, 0x71
};

static bool PcmReadU16(SDL_IOStream* io, uint16_t* value)
{
    Uint16 v;
    if (!SDL_ReadU16LE(io, &v))
        return false;
    *value = (uint16_t)v;
    return true;
}

static bool PcmReadU32(SDL_IOStream* io, uint32_t* value)
{
    Uint32 v;
    if (!SDL_ReadU32LE(io, &v))
        return false;
    *value = (uint32_t)v;
    return true;
}

static bool PcmFormatOk(uint16_t format_tag, uint16_t channels, uint16_t bits, uint16_t block_align, const uint8_t* subformat)
{
    uint16_t expect_align;

    if (channels < 1 || channels > 2)
        return false;
    if (bits != 8 && bits != 16)
        return false;
    expect_align = (uint16_t)(channels * (bits / 8));
    if (block_align != expect_align)
        return false;
    if (format_tag == PCM_FMT_PCM)
        return true;
    if (format_tag == PCM_FMT_EXTENSIBLE)
        return subformat && SDL_memcmp(subformat, kPcmSubformat, 16) == 0;
    return false;
}

PcmReader* PcmReader_Open(const char* path)
{
    SDL_IOStream* io;
    PcmReader* reader = NULL;
    uint8_t riff[12];
    uint16_t format_tag = 0;
    uint16_t channels = 0;
    uint16_t bits = 0;
    uint16_t block_align = 0;
    uint32_t sample_rate = 0;
    uint32_t byte_rate = 0;
    uint32_t data_bytes = 0;
    uint32_t data_offset = 0;
    uint8_t subformat[16];
    bool have_fmt = false;
    bool have_data = false;
    bool have_subformat = false;
    bool data_clamped = false;
    int32_t frame_bytes;
    int32_t datarate;
    int64_t file_size;

    if (!path || !path[0])
        return NULL;

    io = SDL_IOFromFile(path, "rb");
    if (!io)
        return NULL;

    file_size = SDL_GetIOSize(io);
    if (file_size < 12)
    {
        SDL_CloseIO(io);
        return NULL;
    }

    if (SDL_ReadIO(io, riff, 12) != 12
        || SDL_memcmp(riff, "RIFF", 4) != 0
        || SDL_memcmp(riff + 8, "WAVE", 4) != 0)
    {
        SDL_CloseIO(io);
        return NULL;
    }

    while (!have_fmt || !have_data)
    {
        uint8_t id[4];
        uint32_t size = 0;
        int64_t next;
        int64_t avail;

        if (SDL_ReadIO(io, id, 4) != 4 || !PcmReadU32(io, &size))
            break;

        next = SDL_TellIO(io);
        if (next < 0 || next > file_size)
            break;
        avail = file_size - next;

        if (SDL_memcmp(id, "data", 4) == 0
            && (size == 0 || size == PCM_SIZE_UNKNOWN || (int64_t)size > avail))
        {
            /* Placeholder size, or a truncated rip: play what the file holds. */
            size = (avail > (int64_t)PCM_SIZE_UNKNOWN) ? PCM_SIZE_UNKNOWN : (uint32_t)avail;
            data_clamped = true;
        }
        else if ((int64_t)size > avail)
        {
            break;
        }
        next += (int64_t)size + (int64_t)(size & 1u);

        if (SDL_memcmp(id, "fmt ", 4) == 0)
        {
            if (size < 16
                || !PcmReadU16(io, &format_tag)
                || !PcmReadU16(io, &channels)
                || !PcmReadU32(io, &sample_rate)
                || !PcmReadU32(io, &byte_rate)
                || !PcmReadU16(io, &block_align)
                || !PcmReadU16(io, &bits))
            {
                break;
            }

            if (format_tag == PCM_FMT_EXTENSIBLE)
            {
                uint16_t cb_size = 0;
                uint16_t valid_bits = 0;
                uint32_t channel_mask = 0;
                if (size < 40
                    || !PcmReadU16(io, &cb_size)
                    || !PcmReadU16(io, &valid_bits)
                    || !PcmReadU32(io, &channel_mask)
                    || SDL_ReadIO(io, subformat, 16) != 16)
                {
                    break;
                }
                (void)cb_size;
                (void)valid_bits;
                (void)channel_mask;
                have_subformat = true;
            }
            have_fmt = true;
        }
        else if (SDL_memcmp(id, "data", 4) == 0)
        {
            int64_t tell = SDL_TellIO(io);
            if (tell < 0 || tell > (int64_t)0xffffffff)
                break;
            data_offset = (uint32_t)tell;
            data_bytes = size;
            have_data = true;
        }

        if (SDL_SeekIO(io, next, SDL_IO_SEEK_SET) < 0)
            break;
    }

    if (!have_fmt || !have_data || sample_rate < 1
        || !PcmFormatOk(format_tag, channels, bits, block_align, have_subformat ? subformat : NULL))
    {
        SDL_CloseIO(io);
        return NULL;
    }

    frame_bytes = (int32_t)channels * (int32_t)(bits / 8);
    if (data_clamped)
        data_bytes -= data_bytes % (uint32_t)frame_bytes;
    if (frame_bytes < 1 || data_bytes < (uint32_t)frame_bytes)
    {
        SDL_CloseIO(io);
        return NULL;
    }

    /* Bytes per second the sample cursor moves: one PCM frame per source frame. */
    {
        uint64_t bytes_per_sec = (uint64_t)sample_rate * (uint64_t)frame_bytes;
        if (bytes_per_sec < 1 || bytes_per_sec > 0x7fffffff)
        {
            SDL_CloseIO(io);
            return NULL;
        }
        datarate = (int32_t)bytes_per_sec;
    }
    (void)byte_rate;

    reader = (PcmReader*)SDL_calloc(1, sizeof(*reader));
    if (!reader)
    {
        SDL_CloseIO(io);
        return NULL;
    }

    reader->io = io;
    reader->spec.format = (bits == 16) ? SDL_AUDIO_S16LE : SDL_AUDIO_U8;
    reader->spec.channels = (int)channels;
    reader->spec.freq = (int)sample_rate;
    reader->data_offset = data_offset;
    reader->pcm_length = data_bytes;
    reader->datarate = datarate;
    reader->frame_bytes = frame_bytes;
    return reader;
}

void PcmReader_Close(PcmReader* reader)
{
    if (!reader)
        return;
    if (reader->io)
        SDL_CloseIO(reader->io);
    SDL_free(reader);
}

uint32_t PcmReader_ReadAt(PcmReader* reader, uint32_t pcm_offset, void* dst, uint32_t nbytes)
{
    uint32_t avail;
    size_t got;
    int64_t pos;

    if (!reader || !reader->io || !dst || nbytes == 0)
        return 0;
    reader->read_failed = 0;
    if (pcm_offset >= reader->pcm_length)
        return 0;

    avail = reader->pcm_length - pcm_offset;
    if (nbytes > avail)
        nbytes = avail;

    pos = (int64_t)reader->data_offset + (int64_t)pcm_offset;
    if (SDL_SeekIO(reader->io, pos, SDL_IO_SEEK_SET) < 0)
    {
        reader->read_failed = 1;
        return 0;
    }

    got = SDL_ReadIO(reader->io, dst, nbytes);
    if (got > nbytes)
        got = nbytes;
    if (got < nbytes)
        reader->read_failed = 1;
    return (uint32_t)got;
}

int32_t PcmReader_ReadFailed(const PcmReader* reader)
{
    return reader ? reader->read_failed : 1;
}

uint32_t PcmReader_Length(const PcmReader* reader)
{
    return reader ? reader->pcm_length : 0;
}

int32_t PcmReader_Datarate(const PcmReader* reader)
{
    return reader ? reader->datarate : 0;
}

int32_t PcmReader_FrameBytes(const PcmReader* reader)
{
    return reader ? reader->frame_bytes : 0;
}

uint32_t PcmReader_DurationMs(const PcmReader* reader)
{
    uint64_t ms;

    if (!reader || reader->datarate < 1)
        return 0;
    ms = ((uint64_t)reader->pcm_length * 1000u) / (uint64_t)reader->datarate;
    if (ms < 1)
        ms = 1;
    if (ms > 0xffffffffu)
        ms = 0xffffffffu;
    return (uint32_t)ms;
}

const SDL_AudioSpec* PcmReader_Spec(const PcmReader* reader)
{
    return reader ? &reader->spec : NULL;
}
