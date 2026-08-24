#include "song_manager.h"

#include <cstdlib>
#include <fstream>
#include <iostream>

#include <nlohmann/json.hpp>

using json = nlohmann::json;


// =============================================================
// SHELL QUOTE
// =============================================================

static std::string shellQuote(
    const std::filesystem::path& path
)
{
    const std::string input =
        path.string();

    std::string result =
        "'";


    for (char c : input)
    {
        if (c == '\'')
        {
            result +=
                "'\\''";
        }
        else
        {
            result +=
                c;
        }
    }


    result +=
        "'";


    return result;
}


// =============================================================
// FIND SONGS
// =============================================================

std::vector<SongFolder> findSongs(
    const std::filesystem::path& songsFolder
)
{
    std::vector<SongFolder> songs;


    if (
        !std::filesystem::exists(
            songsFolder
        )
    )
    {
        return songs;
    }


    for (
        const auto& entry :
        std::filesystem::directory_iterator(
            songsFolder
        )
    )
    {
        if (
            !entry.is_directory()
        )
        {
            continue;
        }


        const auto infoPath =
            entry.path() /
            "info.json";


        if (
            !std::filesystem::exists(
                infoPath
            )
        )
        {
            continue;
        }


        std::string songName =
            entry.path()
                .filename()
                .string();


        try
        {
            std::ifstream file(
                infoPath
            );


            json data;


            file >>
                data;


            if (
                data.contains(
                    "SongName"
                )
            )
            {
                songName =
                    data[
                        "SongName"
                    ].get<std::string>();
            }
        }
        catch (...)
        {
        }


        songs.push_back({
            songName,
            entry.path(),
            infoPath
        });
    }


    return songs;
}


// =============================================================
// OGG -> WAV
// =============================================================

bool ensureWavAudio(
    const std::filesystem::path& infoPath
)
{
    std::ifstream input(
        infoPath
    );


    if (!input.is_open())
    {
        return false;
    }


    json data;

    input >>
        data;

    input.close();


    if (
        !data.contains(
            "SongPath"
        )
    )
    {
        return false;
    }


    const std::string audioName =
        data[
            "SongPath"
        ].get<std::string>();


    const auto songFolder =
        infoPath.parent_path();


    const auto audioPath =
        songFolder /
        audioName;


    // Already WAV.
    if (
        audioPath.extension() ==
        ".wav"
    )
    {
        return true;
    }


    if (
        audioPath.extension() !=
        ".ogg"
    )
    {
        std::cerr
            << "Unsupported audio file: "
            << audioPath
            << '\n';

        return false;
    }


    const auto wavPath =
        audioPath.parent_path() /
        (
            audioPath.stem().string() +
            ".wav"
        );


    if (
        !std::filesystem::exists(
            wavPath
        )
    )
    {
        std::cout
            << "Converting "
            << audioPath.filename()
            << " -> "
            << wavPath.filename()
            << '\n';


        const std::string command =
            "ffmpeg -y -loglevel warning -i " +
            shellQuote(audioPath) +
            " -c:a pcm_s16le -ar 44100 -ac 2 " +
            shellQuote(wavPath);


        if (
            std::system(
                command.c_str()
            ) != 0
        )
        {
            std::cerr
                << "FFmpeg conversion failed.\n";

            return false;
        }
    }


    // Update info.json.
    data[
        "SongPath"
    ] =
        wavPath
            .filename()
            .string();


    std::ofstream output(
        infoPath
    );


    if (!output.is_open())
    {
        return false;
    }


    output <<
        data.dump(4);


    return true;
}


// =============================================================
// DIFFICULTY SELECT
// =============================================================

Difficulty selectDifficulty(
    const Song& song
)
{
    while (true)
    {
        std::cout
            << "\n==========================\n"
            << "       DIFFICULTY\n"
            << "==========================\n\n";


        if (!song.easyChart.empty())
        {
            std::cout
                << "[1] Easy\n";
        }


        if (!song.normalChart.empty())
        {
            std::cout
                << "[2] Normal\n";
        }


        if (!song.hardChart.empty())
        {
            std::cout
                << "[3] Hard\n";
        }


        if (!song.expertChart.empty())
        {
            std::cout
                << "[4] Expert\n";
        }


        std::cout
            << "\nSelect difficulty: ";


        int selection =
            0;


        std::cin >>
            selection;


        switch (selection)
        {
            case 1:
                if (!song.easyChart.empty())
                {
                    return Difficulty::Easy;
                }
                break;


            case 2:
                if (!song.normalChart.empty())
                {
                    return Difficulty::Normal;
                }
                break;


            case 3:
                if (!song.hardChart.empty())
                {
                    return Difficulty::Hard;
                }
                break;


            case 4:
                if (!song.expertChart.empty())
                {
                    return Difficulty::Expert;
                }
                break;


            default:
                break;
        }


        std::cout
            << "That difficulty is not available.\n";
    }
}


// =============================================================
// DIFFICULTY -> CHART FILE
// =============================================================

std::string getChartForDifficulty(
    const Song& song,
    Difficulty difficulty
)
{
    switch (difficulty)
    {
        case Difficulty::Easy:
            return song.easyChart;

        case Difficulty::Normal:
            return song.normalChart;

        case Difficulty::Hard:
            return song.hardChart;

        case Difficulty::Expert:
            return song.expertChart;
    }


    return {};
}