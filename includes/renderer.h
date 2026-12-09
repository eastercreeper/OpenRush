#pragma once

#include <SDL3/SDL.h>

#include <vector>

#include "chart.h"
#include "gameplay.h"


class Renderer
{
public:
    bool initialize();
    void shutdown();

    void beginFrame();

    void drawChart(
        const Chart& chart,
        double songTime
    );

    void drawHud(
        const GameplayStats& stats,
        Judgment judgment,
        double judgmentAge,
        bool results,
        bool autoplay
    );

    void endFrame();

    void increaseApproachRate();
    void decreaseApproachRate();

    double getApproachRate() const;


private:
    SDL_Window* window = nullptr;
    SDL_GLContext glContext = nullptr;

    int width = 1280;
    int height = 720;

    double approachRate = 1.5;

    unsigned int shaderProgram = 0;
    unsigned int vao = 0;
    unsigned int vbo = 0;


    bool initializeOpenGL();
    bool createShaders();


    float chartXToWorld(
        float chartX,
        float halfWidth
    ) const;


    float timeToWorldZ(
        double noteTime,
        double songTime
    ) const;


    void drawWorldQuad(
        float x1,
        float z1,

        float x2,
        float z2,

        float x3,
        float z3,

        float x4,
        float z4,

        float y,

        float r,
        float g,
        float b,
        float a
    );


    void drawRectangle(
        float centerX,
        float centerZ,

        float objectWidth,
        float objectDepth,

        float y,

        float r,
        float g,
        float b,
        float a
    );


    void drawLineRibbon(
        const std::vector<const LineNode*>& nodes,
        double songTime
    );


    void drawFloor();

    void drawSpawnWall();
};