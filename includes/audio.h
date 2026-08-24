#pragma once

#include <string>

struct ma_engine;
struct ma_sound;

class AudioPlayer
{
public:
    AudioPlayer();
    ~AudioPlayer();

    bool initialize();
    bool load(const std::string& path);

    void play();
    void stop();

    double getTimeSeconds() const;

    bool isPlaying() const;

private:
    ma_engine* engine = nullptr;
    ma_sound* sound = nullptr;

    bool initialized = false;
    bool loaded = false;
};