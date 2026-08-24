#define MINIAUDIO_IMPLEMENTATION
#include "miniaudio.h"

#include "audio.h"

#include <iostream>

AudioPlayer::AudioPlayer() = default;

AudioPlayer::~AudioPlayer()
{
    if (sound)
    {
        ma_sound_uninit(sound);
        delete sound;
        sound = nullptr;
    }

    if (engine)
    {
        ma_engine_uninit(engine);
        delete engine;
        engine = nullptr;
    }
}

bool AudioPlayer::initialize()
{
    engine = new ma_engine;

    ma_result result =
        ma_engine_init(nullptr, engine);

    if (result != MA_SUCCESS)
    {
        std::cerr
            << "Failed to initialize audio engine.\n";

        delete engine;
        engine = nullptr;

        return false;
    }

    initialized = true;
    return true;
}

bool AudioPlayer::load(const std::string& path)
{
    if (!initialized)
        return false;

    sound = new ma_sound;

    const ma_result result =
        ma_sound_init_from_file(
            engine,
            path.c_str(),
            0,
            nullptr,
            nullptr,
            sound
        );

    if (result != MA_SUCCESS)
    {
        std::cerr
            << "Failed to load audio: "
            << path
            << '\n'
            << "miniaudio error code: "
            << result
            << '\n'
            << "miniaudio error: "
            << ma_result_description(result)
            << '\n';

        delete sound;
        sound = nullptr;

        return false;
    }

    loaded = true;
    return true;
}

void AudioPlayer::play()
{
    if (!loaded)
        return;

    ma_sound_start(sound);
}

void AudioPlayer::stop()
{
    if (!loaded)
        return;

    ma_sound_stop(sound);
}

double AudioPlayer::getTimeSeconds() const
{
    if (!loaded)
        return 0.0;

    float cursorSeconds = 0.0f;

    ma_sound_get_cursor_in_seconds(
        sound,
        &cursorSeconds
    );

    return static_cast<double>(
        cursorSeconds
    );
}

bool AudioPlayer::isPlaying() const
{
    if (!loaded)
        return false;

    return ma_sound_is_playing(sound);
}