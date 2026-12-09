#define MINIAUDIO_IMPLEMENTATION
#include "miniaudio.h"

#include "audio.h"

#include <iostream>
#include <filesystem>
#include <algorithm>

namespace
{
float gameSoundVolume(std::size_t index, float baseVolume)
{
    constexpr std::size_t JUMP_SOUND = 2;
    constexpr std::size_t DOWN_SOUND = 3;
    if (index == JUMP_SOUND || index == DOWN_SOUND)
        return std::min(baseVolume * 2.0f, 1.0f);
    return baseVolume;
}
}

AudioPlayer::AudioPlayer() = default;

AudioPlayer::~AudioPlayer()
{
    for (auto& soundPool : gameSounds)
    {
        for (ma_sound* effect : soundPool)
        {
            if (effect)
            {
                ma_sound_uninit(effect);
                delete effect;
            }
        }
    }

    for (ma_sound* hit : hitSounds)
    {
        if (hit)
        {
            ma_sound_uninit(hit);
            delete hit;
        }
    }
    hitSounds.clear();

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

bool AudioPlayer::loadHitSounds(const std::string& directory)
{
    if (!initialized)
        return false;

    const std::string names[] = {
        "marvelous.wav", "perfect.wav", "great.wav", "good.wav", "miss.wav"
    };
    bool loadedAny = false;
    for (int judgment = 0; judgment < 5; ++judgment)
    {
        const auto path =
            std::filesystem::path(directory) / names[judgment];
        for (int voice = 0; voice < 6; ++voice)
        {
            auto* effect = new ma_sound;
            const ma_result result = ma_sound_init_from_file(
                engine, path.string().c_str(), 0, nullptr, nullptr, effect);
            if (result != MA_SUCCESS)
            {
                delete effect;
                hitSounds.push_back(nullptr);
                continue;
            }
            ma_sound_set_volume(effect, sfxVolume);
            hitSounds.push_back(effect);
            loadedAny = true;
        }
    }
    return loadedAny;
}

bool AudioPlayer::loadGameSounds(const std::string& directory)
{
    if (!initialized)
        return false;

    constexpr const char* names[] = {
        "left.wav", "right.wav", "jump.wav", "down.wav", "slide.wav",
        "left_slide.wav", "right_slide.wav"
    };
    constexpr int voicesPerGameSound[] = {16, 16, 8, 8, 24, 1, 1};
    bool loadedAny = false;
    for (std::size_t i = 0; i < gameSounds.size(); ++i)
    {
        const auto path = std::filesystem::path(directory) / names[i];
        for (int voice = 0; voice < voicesPerGameSound[i]; ++voice)
        {
            auto* effect = new ma_sound;
            const ma_result result = ma_sound_init_from_file(
                engine, path.string().c_str(), 0, nullptr, nullptr, effect);
            if (result != MA_SUCCESS)
            {
                delete effect;
                break;
            }
            ma_sound_set_volume(effect, gameSoundVolume(i, sfxVolume));
            gameSounds[i].push_back(effect);
            loadedAny = true;
        }
    }
    return loadedAny;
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

void AudioPlayer::playHitSound(int judgment)
{
    if (judgment < 1 || judgment > 5 || hitSounds.empty())
        return;

    constexpr int voicesPerJudgment = 6;
    const std::size_t first =
        static_cast<std::size_t>(judgment - 1) * voicesPerJudgment;
    if (first >= hitSounds.size())
        return;

    const std::size_t voice =
        first + (nextHitSound++ % voicesPerJudgment);
    if (voice >= hitSounds.size() || !hitSounds[voice])
        return;
    ma_sound* effect = hitSounds[voice];
    ma_sound_stop(effect);
    ma_sound_seek_to_pcm_frame(effect, 0);
    ma_sound_start(effect);
}

bool AudioPlayer::playGameSound(GameSoundEffect effect)
{
    const std::size_t index = static_cast<std::size_t>(effect);
    if (index >= gameSounds.size() || gameSounds[index].empty())
        return false;

    auto& voices = gameSounds[index];
    for (std::size_t attempt = 0; attempt < voices.size(); ++attempt)
    {
        const std::size_t voice =
            (nextGameSound[index] + attempt) % voices.size();
        ma_sound* soundEffect = voices[voice];
        if (ma_sound_is_playing(soundEffect))
            continue;

        nextGameSound[index] = (voice + 1) % voices.size();
        ma_sound_seek_to_pcm_frame(soundEffect, 0);
        ma_sound_start(soundEffect);
        return true;
    }

    std::size_t oldestVoice = 0;
    float oldestCursor = -1.0f;
    for (std::size_t voice = 0; voice < voices.size(); ++voice)
    {
        float cursor = 0.0f;
        ma_sound_get_cursor_in_seconds(voices[voice], &cursor);
        if (cursor > oldestCursor)
        {
            oldestCursor = cursor;
            oldestVoice = voice;
        }
    }

    ma_sound* soundEffect = voices[oldestVoice];
    ma_sound_stop(soundEffect);
    ma_sound_seek_to_pcm_frame(soundEffect, 0);
    ma_sound_start(soundEffect);
    return true;
}

void AudioPlayer::setGameSoundLooping(
    GameSoundEffect effect,
    bool looping
)
{
    const std::size_t index = static_cast<std::size_t>(effect);
    if (index >= gameSounds.size() || gameSounds[index].empty())
        return;

    ma_sound* soundEffect = gameSounds[index][0];
    const bool playing = ma_sound_is_playing(soundEffect);
    if (looping && !playing)
    {
        ma_sound_set_looping(soundEffect, MA_TRUE);
        ma_sound_seek_to_pcm_frame(soundEffect, 0);
        ma_sound_start(soundEffect);
    }
    else if (!looping && playing)
    {
        ma_sound_stop(soundEffect);
        ma_sound_set_looping(soundEffect, MA_FALSE);
    }
}

void AudioPlayer::setSfxVolume(float volume)
{
    sfxVolume = std::clamp(volume, 0.0f, 1.0f);
    for (ma_sound* effect : hitSounds)
    {
        if (effect)
            ma_sound_set_volume(effect, sfxVolume);
    }
    for (std::size_t i = 0; i < gameSounds.size(); ++i)
    {
        for (ma_sound* effect : gameSounds[i])
        {
            if (effect)
                ma_sound_set_volume(
                    effect,
                    gameSoundVolume(i, sfxVolume));
        }
    }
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