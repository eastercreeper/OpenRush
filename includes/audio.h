#pragma once

#include <string>
#include <vector>
#include <cstddef>
#include <array>

struct ma_engine;
struct ma_sound;

enum class GameSoundEffect
{
    Left,
    Right,
    Jump,
    Down,
    Slide,
    LeftSlide,
    RightSlide
};


class AudioPlayer
{
public:
    AudioPlayer();
    ~AudioPlayer();

    bool initialize();
    bool load(const std::string& path);
    bool loadHitSounds(const std::string& directory);
    bool loadGameSounds(const std::string& directory);

    void play();
    void stop();
    void playHitSound(int judgment);
    bool playGameSound(GameSoundEffect effect);
    void setGameSoundLooping(GameSoundEffect effect, bool looping);
    void setSfxVolume(float volume);

    double getTimeSeconds() const;

    bool isPlaying() const;

private:
    ma_engine* engine = nullptr;
    ma_sound* sound = nullptr;

    bool initialized = false;
    bool loaded = false;
    std::vector<ma_sound*> hitSounds;
    std::size_t nextHitSound = 0;
    std::array<std::vector<ma_sound*>, 7> gameSounds;
    std::array<std::size_t, 7> nextGameSound{};
    float sfxVolume{0.4f};
};