#include <SDL3/SDL.h>

#include <iostream>
#include <string>
#include <vector>

#include "audio.h"
#include "chart.h"
#include "renderer.h"
#include "song.h"
#include "song_manager.h"


int main()
{
    try
    {
        // =====================================================
        // FIND SONGS
        // =====================================================

        auto songs =
            findSongs(
                "assets/songs"
            );


        if (songs.empty())
        {
            std::cerr
                << "No songs found in assets/songs/\n";

            return 1;
        }


        // =====================================================
        // SONG SELECT
        // =====================================================

        std::cout
            << "\n==========================\n"
            << "       OPENRUSH SONGS\n"
            << "==========================\n\n";


        for (
            std::size_t i = 0;
            i < songs.size();
            ++i
        )
        {
            std::cout
                << "["
                << i + 1
                << "] "
                << songs[i].name
                << '\n';
        }


        std::cout
            << "\nSelect song: ";


        int selected =
            0;


        std::cin >>
            selected;


        if (
            selected < 1 ||
            selected >
            static_cast<int>(
                songs.size()
            )
        )
        {
            std::cerr
                << "Invalid selection.\n";

            return 1;
        }


        SongFolder selectedFolder =
            songs[
                selected - 1
            ];


        // =====================================================
        // AUTO-CONVERT AUDIO
        // =====================================================

        if (
            !ensureWavAudio(
                selectedFolder.infoPath
            )
        )
        {
            std::cerr
                << "Audio preparation failed.\n";

            return 1;
        }


        // =====================================================
        // LOAD SONG
        // =====================================================

        Song song =
            loadSong(
                selectedFolder
                    .infoPath
                    .string()
            );


        std::cout
            << "\nSong: "
            << song.name
            << '\n';


        std::cout
            << "Artist: "
            << song.artist
            << '\n';


        std::cout
            << "BPM: "
            << song.bpm
            << '\n';


        // =====================================================
        // LOAD CHART
        //
        // Expert for now.
        // =====================================================

        const Difficulty difficulty =
    selectDifficulty(
        song
    );


        const std::string chartFile =
            getChartForDifficulty(
                song,
                difficulty
            );


        const std::filesystem::path chartPath =
            selectedFolder.folder /
            chartFile;


        Chart chart =
            loadChart(
                chartPath.string(),
                song.length
            );


        std::cout
            << "Chart: "
            << chart.name
            << '\n';


        // =====================================================
        // RENDERER
        // =====================================================

        Renderer renderer;


        if (
            !renderer.initialize()
        )
        {
            std::cerr
                << "Renderer failed: "
                << SDL_GetError()
                << '\n';

            return 1;
        }


        // =====================================================
        // AUDIO
        // =====================================================

        AudioPlayer audio;


        if (
            !audio.initialize()
        )
        {
            std::cerr
                << "Audio initialization failed.\n";

            renderer.shutdown();

            return 1;
        }


        const std::filesystem::path audioPath =
            selectedFolder.folder /
            song.audioPath;


        if (
            !audio.load(
                audioPath.string()
            )
        )
        {
            std::cerr
                << "Could not load "
                << audioPath
                << '\n';

            renderer.shutdown();

            return 1;
        }


        audio.play();


        // =====================================================
        // GAME LOOP
        // =====================================================

        bool running =
            true;


        while (running)
        {
            SDL_Event event;


            while (
                SDL_PollEvent(
                    &event
                )
            )
            {
                if (
                    event.type ==
                    SDL_EVENT_QUIT
                )
                {
                    running =
                        false;
                }


                if (
                    event.type ==
                    SDL_EVENT_KEY_DOWN
                )
                {
                    if (
                        event.key.key ==
                        SDLK_ESCAPE
                    )
                    {
                        running =
                            false;
                    }


                    // Faster
                    if (
                        event.key.key ==
                        SDLK_EQUALS ||
                        event.key.key ==
                        SDLK_KP_PLUS
                    )
                    {
                        renderer
                            .increaseApproachRate();


                        std::cout
                            << "Approach: "
                            << renderer
                                .getApproachRate()
                            << '\n';
                    }


                    // Slower
                    if (
                        event.key.key ==
                        SDLK_MINUS ||
                        event.key.key ==
                        SDLK_KP_MINUS
                    )
                    {
                        renderer
                            .decreaseApproachRate();


                        std::cout
                            << "Approach: "
                            << renderer
                                .getApproachRate()
                            << '\n';
                    }
                }
            }


            const double songTime =
                audio.getTimeSeconds();


            renderer.beginFrame();


            renderer.drawChart(
                chart,
                songTime
            );


            renderer.endFrame();


            SDL_Delay(1);
        }


        audio.stop();

        renderer.shutdown();
    }

    catch (
        const std::exception& e
    )
    {
        std::cerr
            << "ERROR: "
            << e.what()
            << '\n';

        return 1;
    }


    return 0;
}