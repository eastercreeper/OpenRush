#pragma once

#include <string>

struct Song
{
    int beatMapId{};

    std::string name;
    std::string artist;

    double length{};
    double bpm{};

    std::string audioPath;
    std::string coverPath;

    std::string easyChart;
    std::string normalChart;
    std::string hardChart;
    std::string expertChart;
};

Song loadSong(const std::string& infoPath);