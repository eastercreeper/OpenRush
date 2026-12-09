#include <SDL3/SDL.h>

#include <algorithm>
#include <cmath>
#include <iostream>
#include <string>
#include <vector>

#include "audio.h"
#include "chart.h"
#include "gameplay.h"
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

        audio.loadHitSounds("assets/sounds/hits");
        if (!audio.loadGameSounds("assets/sfx"))
            std::cerr << "Gameplay SFX not loaded; using judgment sounds where available.\n";
        GameplayManager gameplay;
        gameplay.reset(chart);

        audio.play();


        // =====================================================
        // GAME LOOP
        // =====================================================

        bool running =
            true;
        bool results = false;
        bool autoplay = false;
        const std::vector<ChartSlideEvent> chartSlideEvents =
            gameplay.slideSoundEvents(chart);
        std::vector<bool> chartSlideEventsPlayed(chartSlideEvents.size(), false);
        auto playInputSound = [&](GameplayInput input, Judgment judgment)
        {
            GameSoundEffect soundEffect = GameSoundEffect::Left;
            switch (input)
            {
                case GameplayInput::Left:
                    soundEffect = GameSoundEffect::Left;
                    break;
                case GameplayInput::Right:
                    soundEffect = GameSoundEffect::Right;
                    break;
                case GameplayInput::Down:
                    soundEffect = GameSoundEffect::Down;
                    break;
                case GameplayInput::Jump:
                    soundEffect = GameSoundEffect::Jump;
                    break;
            }
            if (!audio.playGameSound(soundEffect))
                audio.playHitSound(static_cast<int>(judgment));
        };
        auto registerGameplayInput = [&](GameplayInput input,
                                         GameSoundEffect soundEffect)
        {
            const Judgment judgment =
                gameplay.press(chart, input, audio.getTimeSeconds());
            if (judgment == Judgment::None)
                return false;
            if (!audio.playGameSound(soundEffect))
                audio.playHitSound(static_cast<int>(judgment));
            return true;
        };
        auto handleManualInput = [&](GameplayInput input,
                                     GameSoundEffect soundEffect)
        {
            const double inputTime = audio.getTimeSeconds();
            const bool hitTap = registerGameplayInput(input, soundEffect);
            for (std::size_t i = 0; i < chartSlideEvents.size(); ++i)
            {
                const ChartSlideEvent& slideEvent = chartSlideEvents[i];
                if (chartSlideEventsPlayed[i] ||
                    slideEvent.input != input ||
                    std::abs(inputTime - slideEvent.timeSeconds) > 0.15)
                    continue;

                chartSlideEventsPlayed[i] = true;
                if (slideEvent.rightAngle)
                    audio.playGameSound(GameSoundEffect::Slide);
                else if (!hitTap)
                    audio.playGameSound(soundEffect);
            }
        };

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
                    if (event.key.repeat)
                        continue;

                    if (
                        event.key.key ==
                        SDLK_ESCAPE
                    )
                    {
                        running =
                            false;
                    }

                    if (!results && event.key.key == SDLK_T)
                    {
                        autoplay = !autoplay;
                        std::cout << "Autoplay "
                                  << (autoplay ? "enabled\n" : "disabled\n");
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

                    if (!results && event.key.key == SDLK_A)
                    {
                        handleManualInput(
                            GameplayInput::Left, GameSoundEffect::Left);
                    }
                    else if (!results && event.key.key == SDLK_D)
                    {
                        handleManualInput(
                            GameplayInput::Right, GameSoundEffect::Right);
                    }
                    else if (!results &&
                             (event.key.key == SDLK_DOWN ||
                              event.key.key == SDLK_S))
                        handleManualInput(
                            GameplayInput::Down, GameSoundEffect::Down);
                    else if (!results && event.key.key == SDLK_SPACE)
                        handleManualInput(
                            GameplayInput::Jump, GameSoundEffect::Jump);

                    if (results && event.key.key == SDLK_RETURN)
                        running = false;
                }
            }

            const double songTime =
                audio.getTimeSeconds();

            const bool* keyboard = SDL_GetKeyboardState(nullptr);
            const bool leftHeld =
                (keyboard[SDL_SCANCODE_A] || autoplay) &&
                gameplay.holdActive(chart, true, songTime);
            const bool rightHeld =
                (keyboard[SDL_SCANCODE_D] || autoplay) &&
                gameplay.holdActive(chart, false, songTime);
            audio.setGameSoundLooping(GameSoundEffect::LeftSlide, leftHeld);
            audio.setGameSoundLooping(GameSoundEffect::RightSlide, rightHeld);

            if (!results)
            {
                if (autoplay)
                {
                    const std::vector<AutoplayHit> autoplayHits =
                        gameplay.processAutoplay(chart, songTime);
                    for (const AutoplayHit& hit : autoplayHits)
                        playInputSound(hit.input, hit.judgment);

                    for (std::size_t i = 0; i < chartSlideEvents.size(); ++i)
                    {
                        const ChartSlideEvent& slideEvent =
                            chartSlideEvents[i];
                        if (chartSlideEventsPlayed[i] ||
                            slideEvent.timeSeconds >
                                songTime + gameplay.autoplayLeadSeconds())
                            continue;

                        chartSlideEventsPlayed[i] = true;
                        if (songTime - slideEvent.timeSeconds > 0.15)
                            continue;
                        if (slideEvent.rightAngle)
                            audio.playGameSound(GameSoundEffect::Slide);
                        else
                        {
                            const bool tapAlreadyPlayed = std::any_of(
                                autoplayHits.begin(),
                                autoplayHits.end(),
                                [&](const AutoplayHit& hit)
                                {
                                    return hit.input == slideEvent.input &&
                                           std::abs(hit.timeSeconds -
                                                    slideEvent.timeSeconds) <
                                               0.001;
                                });
                            if (tapAlreadyPlayed)
                                continue;
                            audio.playGameSound(
                                slideEvent.input == GameplayInput::Left
                                    ? GameSoundEffect::Left
                                    : GameSoundEffect::Right);
                        }
                    }
                }

                const int missesBefore = gameplay.stats().misses;
                gameplay.updateMisses(chart, songTime);
                if (gameplay.stats().misses > missesBefore)
                    audio.playHitSound(static_cast<int>(Judgment::Miss));
                if (!audio.isPlaying() && songTime > 0.25)
                {
                    const int finalMissesBefore = gameplay.stats().misses;
                    gameplay.updateMisses(chart, songTime + 1.0);
                    if (gameplay.stats().misses > finalMissesBefore)
                        audio.playHitSound(static_cast<int>(Judgment::Miss));
                    results = true;
                }
            }

            renderer.beginFrame();


            renderer.drawChart(
                chart,
                songTime
            );

            renderer.drawHud(
                gameplay.stats(),
                gameplay.lastJudgment(),
                songTime - gameplay.lastJudgmentTime(),
                results,
                autoplay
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