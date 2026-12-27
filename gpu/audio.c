#include <SDL3/SDL.h>
#include <stddef.h>
#include <stdint.h>

static SDL_AudioStream *audio_stream;
static int target_bytes;

// Open paused. Return the number of input bytes to prime before starting playback.
int sf_audio_open(void) {
    const char *pref = SDL_getenv("STARFALL_AUDIO");
    if (pref && SDL_strcmp(pref, "pw-cat") == 0)
        return 0;
    if (audio_stream)
        return target_bytes;
    if (!SDL_InitSubSystem(SDL_INIT_AUDIO))
        return 0;

    const SDL_AudioSpec spec = {
        .format = SDL_AUDIO_S16,
        .channels = 2,
        .freq = 48000,
    };
    audio_stream = SDL_OpenAudioDeviceStream(
        SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, NULL, NULL);
    if (!audio_stream) {
        SDL_QuitSubSystem(SDL_INIT_AUDIO);
        return 0;
    }

    // Keep at least 32 ms queued, or a full device period plus two 256-frame
    // mixer blocks for slower backends. SDL counts queued bytes before resampling.
    SDL_AudioSpec device;
    int period;
    target_bytes = 6144;
    if (SDL_GetAudioDeviceFormat(SDL_GetAudioStreamDevice(audio_stream), &device, &period) &&
        device.freq > 0 && period > 0) {
        int64_t frames = ((int64_t)period * spec.freq + device.freq - 1) / device.freq;
        int64_t bytes = (frames + 512) * SDL_AUDIO_FRAMESIZE(spec);
        if (bytes > target_bytes && bytes <= SDL_MAX_SINT32)
            target_bytes = (int)bytes;
    }
    return target_bytes;
}

int sf_audio_start(void) {
    return audio_stream && SDL_ResumeAudioStreamDevice(audio_stream);
}

int sf_audio_write(const uint8_t *data, size_t n) {
    if (!audio_stream)
        return 0;
    if (n == 0)
        return 1;
    if (!data || n > (size_t)SDL_MAX_SINT32)
        return 0;
    return SDL_PutAudioStreamData(audio_stream, data, (int)n) ? 1 : 0;
}

int sf_audio_queued(void) {
    if (!audio_stream)
        return -1;
    return SDL_GetAudioStreamQueued(audio_stream);
}

void sf_audio_delay(int ms) {
    SDL_Delay((Uint32)(ms > 0 ? ms : 1));
}

void sf_audio_close(void) {
    if (audio_stream) {
        SDL_DestroyAudioStream(audio_stream);
        audio_stream = NULL;
        SDL_QuitSubSystem(SDL_INIT_AUDIO);
    }
}
