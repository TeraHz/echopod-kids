#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "check.h"
#include "device/flac_source.h"

typedef struct Buffer {
    uint8_t *bytes;
    uint32_t size;
} Buffer;

static FlacDecoder decoder;
static FlacBlockBuffer block;
static FlacSource source;
static Buffer file;
static int stale_calls;

static Buffer load(const char *name)
{
    char path[512];
    snprintf(path, sizeof path, "%s/flac/%s.flac", ECHO_FIXTURE_DIR, name);
    Buffer buffer = {NULL, 0};
    FILE *handle = fopen(path, "rb");
    if (handle == NULL) {
        return buffer;
    }
    fseek(handle, 0, SEEK_END);
    long size = ftell(handle);
    fseek(handle, 0, SEEK_SET);
    buffer.bytes = malloc((size_t)size);
    if (buffer.bytes != NULL && fread(buffer.bytes, 1, (size_t)size, handle) == (size_t)size) {
        buffer.size = (uint32_t)size;
    }
    fclose(handle);
    return buffer;
}

static bool read_memory(void *context, uint32_t offset, void *destination, uint32_t length)
{
    const Buffer *buffer = context;
    if (offset > buffer->size || length > buffer->size - offset) {
        return false;
    }
    memcpy(destination, buffer->bytes + offset, length);
    return true;
}

static bool open_file(void *context, const char *path, FlacInput *input)
{
    (void)context;
    (void)path;
    *input = (FlacInput){.read = read_memory, .context = &file, .size = file.size};
    return file.size > 0;
}

static void close_file(void *context)
{
    (void)context;
}

static bool stale_restore(void *context, int32_t *samples, FlacLpcJob job)
{
    (void)context;
    (void)samples;
    (void)job;
    stale_calls++;
    return false;
}

static void a_hook_left_from_before_is_not_called(void)
{
    file = load("lpc_16_44k_stereo");
    flac_use_block_buffer(&decoder, &block);
    flac_set_lpc_hook(&decoder, (FlacLpcHook){stale_restore, NULL});
    flac_source_init(&source, (FlacFileOpener){open_file, close_file, NULL}, &decoder);
    AudioTrackInfo track;
    CHECK(flac_source_open_at(&source, "song.flac", 0, &track));
    int frames = 0;
    while (flac_decode_frame(&decoder) == FLAC_OK) {
        frames++;
    }
    CHECK(frames > 0);
    CHECK_EQUAL(0, stale_calls);
    flac_source_close(&source);
    free(file.bytes);
}

static void flac_source_recovers_after_damaged_frame_near_end(void)
{
    file = load("fixed_16_mono");
    flac_use_block_buffer(&decoder, &block);
    CHECK_EQUAL(FLAC_OK, flac_open(&decoder, (FlacInput){read_memory, &file, file.size}));
    CHECK_EQUAL(FLAC_OK, flac_decode_frame(&decoder));
    uint32_t second = flac_position(&decoder);
    CHECK_EQUAL(FLAC_OK, flac_decode_frame(&decoder));
    uint32_t third = flac_position(&decoder);
    memset(file.bytes + second + 6, 0, third - (second + 6));
    flac_source_init(&source, (FlacFileOpener){open_file, close_file, NULL}, &decoder);
    AudioSource stream = flac_source_interface(&source);
    AudioTrackInfo track;
    CHECK(stream.open(stream.context, "song.flac", 0, &track));
    AudioFrame frame;
    int ready = 0;
    for (;;) {
        AudioFrameResult outcome = stream.next(stream.context, &frame);
        if (outcome == AUDIO_FRAME_END) {
            break;
        }
        CHECK_EQUAL(AUDIO_FRAME_READY, outcome);
        ready++;
    }
    CHECK(ready >= 2);
    stream.close(stream.context);
    free(file.bytes);
}

int main(void)
{
    static const TestCase cases[] = {
        TEST_CASE(a_hook_left_from_before_is_not_called),
        TEST_CASE(flac_source_recovers_after_damaged_frame_near_end),
    };
    return test_run_all(cases, TEST_CASE_COUNT(cases));
}
