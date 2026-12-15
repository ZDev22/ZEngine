/* ZAudio uses minimp3 to decode files and sokol_audio to play them.
 * It inlines all necessary functions from minimp3 and minimp3_ex.h to not have as many dependencys.
 *
 * #define ZAUDIO_MAX_SOUNDS 10 - how many sounds can play at once. (default: 10)
 */

#ifndef ZAUDIO_H
#define ZAUDIO_H

#ifdef __cplusplus
    extern "C" {
#endif

#include "deps/minimp3_ex.h"

void ZAudioInit(void);
void ZAudioPlay(const char* filepath);
void ZAudioTick(void);
void ZAudioDeinit(void);

#ifdef ZAUDIO_IMPLEMENTATION

#ifndef ZAUDIO_MAX_SOUNDS
#define ZAUDIO_MAX_SOUNDS 10
#endif // ZAUDIO_MAX_SOUNDS

#define ZAUDIO_SAMPLE_RATE 44100
#define ZAUDIO_CHANNELS 1
#define ZAUDIO_BUFFER_FRAMES 2048

typedef struct ZAudio {
    mp3dec_ex_t dec;
    unsigned char active;
} ZAudio;

struct ZAudio zaudio[ZAUDIO_MAX_SOUNDS] = {0};
float zaudio_output[ZAUDIO_BUFFER_FRAMES * ZAUDIO_CHANNELS];

/* helper funcs */
void ZAudioCloseFile(mp3dec_ex_t *dec) {
    free(dec->index.frames);
    if (dec->io && dec->file.buffer) { free((void*)dec->file.buffer); }

#if defined(__linux__)
    if (dec->file.buffer && (dec->file.buffer != MAP_FAILED)) {
        munmap((void *)dec->file.buffer, dec->file.size);
    }
#elif defined(_WIN32)
    if (dec->file.buffer) { UnmapViewOfFile(dec->file.buffer); }
#endif

    dec->file.buffer = 0;
    dec->file.size   = 0;
}

/* ZAUDIO */
void ZAudioInit(void) {
    saudio_desc saudio_desc = {0};
    saudio_desc.sample_rate = ZAUDIO_SAMPLE_RATE;
    saudio_desc.num_channels = ZAUDIO_CHANNELS;
    saudio_desc.buffer_frames = ZAUDIO_BUFFER_FRAMES;
    saudio_setup(&saudio_desc);
}

void ZAudioPlay(const char* filepath) {
    if (!filepath) { return; }

    for (unsigned char i = 0; i < ZAUDIO_MAX_SOUNDS; i++) {
        if (zaudio[i].active) { continue; }

        memset(&zaudio[i].dec, 0, sizeof(zaudio[i].dec));

#if defined(__linux__)
        int file;
        struct stat st;

        file = open(filepath, O_RDONLY);
        if (file < 0 || fstat(file, &st) < 0) {
            close(file);
            return;
        }

        zaudio[i].dec.file.size = st.st_size;

        zaudio[i].dec.file.buffer = (const uint8_t *)mmap(NULL, st.st_size, PROT_READ, MAP_PRIVATE | MAP_POPULATE, file, 0);
        close(file);
        if (MAP_FAILED == zaudio[i].dec.file.buffer) { return; }

#elif defined(_WIN32)
    HANDLE file = CreateFileA(filepath, GENERIC_READ, FILE_SHARE_READ, 0, OPEN_EXISTING, 0, 0);

    HANDLE mapping = NULL;
    LARGE_INTEGER s;
    s.LowPart = GetFileSize(file, (DWORD*)&s.HighPart);
    if (s.LowPart == INVALID_FILE_SIZE && GetLastError() != NO_ERROR)
        goto error;
    zaudio[i].dec.size = s.QuadPart;

    mapping = CreateFileMapping(file, NULL, PAGE_READONLY, 0, 0, NULL);
    if (!mapping)
        goto error;
    zaudio[i].dec.buffer = (const uint8_t*)MapViewOfFile(mapping, FILE_MAP_READ, 0, 0, s.QuadPart);
    CloseHandle(mapping);
    if (!zaudio[i].dec.buffer)
        goto error;

    CloseHandle(file);
error:
    ZAudioClose(zaudio[i].dec);
    CloseHandle(file);
    return;
}
#endif
        memset(&zaudio[i].dec.mp3d.header, 0, 4);
        mp3dec_iterate_buf(zaudio[i].dec.file.buffer, zaudio[i].dec.file.size, mp3dec_load_index, &zaudio[i].dec);
        zaudio[i].dec.buffer_samples = 0;
        zaudio[i].active = 1;
        return;
    }
}

void ZAudioTick(void) {
    unsigned short frames = _saudio_fifo_writable_bytes(&_saudio.fifo) / _saudio.bytes_per_frame;
    if (frames == 0) { return; }
    else if (frames > ZAUDIO_BUFFER_FRAMES) { frames = ZAUDIO_BUFFER_FRAMES; }
    size_t samples = frames * ZAUDIO_CHANNELS;
    memset(zaudio_output, 0, ZAUDIO_BUFFER_FRAMES * ZAUDIO_CHANNELS * 4);

    for (unsigned char i = 0; i < ZAUDIO_MAX_SOUNDS; i++) {
        if (zaudio[i].active) {
            mp3dec_frame_info_t frame_info = {0};
            size_t newSamples = samples;
            size_t offset = 0;
            while (newSamples) {
                mp3d_sample_t* buf_frame = NULL;
                size_t read_samples = mp3dec_ex_read_frame(&zaudio[i].dec, &buf_frame, &frame_info, newSamples);
                if (!read_samples) { break; }
                for (size_t j = 0; j < read_samples; j++) { zaudio_output[offset + j] += buf_frame[j]; }
                offset += read_samples;
                newSamples -= read_samples;
            }

            if (offset == 0) {
                ZAudioCloseFile(&zaudio[i].dec);
                zaudio[i].active = 0;
                continue;
            }
        }
    }

    _saudio_fifo_write(&_saudio.fifo, (const uint8_t*)zaudio_output, frames * _saudio.bytes_per_frame);
}

void ZAudioDeinit(void) {
    for (unsigned char i = 0; i < ZAUDIO_MAX_SOUNDS; i++) {
        if (zaudio[i].active) {
            ZAudioCloseFile(&zaudio[i].dec);
        }
    }

    #if defined(_SAUDIO_PULSEAUDIO)
        _saudio_pulseaudio_backend_shutdown();
    #elif defined(_SAUDIO_WINDOWS)
        _saudio_wasapi_backend_shutdown();
    #elif defined(_SAUDIO_EMSCRIPTEN)
        _saudio_webaudio_backend_shutdown();
    #elif defined(_SAUDIO_ANDROID)
        _saudio_aaudio_backend_shutdown();
    #elif defined(_SAUDIO_APPLE)
        _saudio_coreaudio_backend_shutdown();
    #endif

    _saudio_mutex_destroy(&_saudio.fifo.mutex);
}

#endif // ZAUDIO_IMPLEMENTATION
#ifdef __cplusplus
    }
#endif // __cplusplus
#endif // ZAUDIO_H
