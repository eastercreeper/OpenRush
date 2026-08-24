#pragma once

#include <filesystem>
#include <string>
#include <vector>

#include "song.h"


struct SongFolder
{
    std::string name;

    std::filesystem::path folder;
    std::filesystem::path infoPath;
};


enum class Difficulty
{
    Easy = 1,
    Normal = 2,
    Hard = 3,
    Expert = 4
};


std::vector<SongFolder> findSongs(
    const std::filesystem::path& songsFolder
);


bool ensureWavAudio(
    const std::filesystem::path& infoPath
);


Difficulty selectDifficulty(
    const Song& song
);


std::string getChartForDifficulty(
    const Song& song,
    Difficulty difficulty
);