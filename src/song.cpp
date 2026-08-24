#include "song.h"

#include <fstream>
#include <stdexcept>

#include <nlohmann/json.hpp>

using json = nlohmann::json;

Song loadSong(const std::string& infoPath)
{
    std::ifstream file(infoPath);

    if (!file.is_open())
    {
        throw std::runtime_error(
            "Could not open song info: " + infoPath
        );
    }

    json data;
    file >> data;

    Song song;

    song.beatMapId =
        data["BeatMapId"].get<int>();

    song.name =
        data["SongName"].get<std::string>();

    song.artist =
        data["SongAuthorName"].get<std::string>();

    song.length =
        std::stod(
            data["SongLength"].get<std::string>()
        );

    song.bpm =
        std::stod(
            data["Bpm"].get<std::string>()
        );

    song.audioPath =
        data["SongPath"].get<std::string>();

    if (!data["CoverPath"].is_null())
    {
        song.coverPath =
            data["CoverPath"].get<std::string>();
    }

    if (!data["DRS_Easy"].is_null())
    {
        song.easyChart =
            data["DRS_Easy"].get<std::string>();
    }

    if (!data["DRS_Normal"].is_null())
    {
        song.normalChart =
            data["DRS_Normal"].get<std::string>();
    }

    if (!data["DRS_Hard"].is_null())
    {
        song.hardChart =
            data["DRS_Hard"].get<std::string>();
    }

    if (!data["DRS_Expert"].is_null())
    {
        song.expertChart =
            data["DRS_Expert"].get<std::string>();
    }

    return song;
}