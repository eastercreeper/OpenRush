#include "renderer.h"

#include <GL/glew.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <algorithm>
#include <cmath>
#include <iostream>
#include <map>
#include <vector>
#include <array>
#include <string_view>


namespace
{
    // =========================================================
    // NOTE TYPES
    // =========================================================

    constexpr int NOTE_LEFT  = 8;
    constexpr int NOTE_RIGHT = 9;

    constexpr int LINE_LEFT  = 12;
    constexpr int LINE_RIGHT = 13;


    // =========================================================
    // PLAYFIELD
    // =========================================================

    constexpr float PLAYFIELD_WIDTH =
        6.0f;

    constexpr float PLAYFIELD_HALF_WIDTH =
        PLAYFIELD_WIDTH * 0.5f;


    /*
     * The playable highway.
     *
     * Judgment line:
     *     z = 0
     *
     * Spawn:
     *     z = -ROAD_LENGTH
     */
    constexpr float ROAD_LENGTH =
        20.0f;


    // =========================================================
    // NOTE SIZES
    // =========================================================

    constexpr float NOTE_WIDTH =
        1.30f;

    constexpr float NOTE_DEPTH =
        0.22f;


    constexpr float LINE_WIDTH =
        1.15f;


    /*
     * Horizontal line pieces need actual depth so they look
     * like thick bars instead of a tiny line.
     *
     * Previous value:
     *     0.12
     *
     * New:
     *     0.40
     */
    constexpr float HORIZONTAL_LINE_DEPTH =
        1.00f;


    constexpr float SPECIAL_DEPTH =
        0.22f;

    constexpr float JUMP_DEPTH =
        0.58f;

    // =========================================================
    // OBJECT HEIGHTS
    //
    // Tiny Y offsets prevent z-fighting.
    // =========================================================

    constexpr float FLOOR_Y =
        0.0f;

    constexpr float GRID_Y =
        0.004f;

    constexpr float SLIDE_Y =
        0.015f;

    constexpr float NOTE_Y =
        0.030f;

    constexpr float SPECIAL_Y =
        0.040f;


    // =========================================================
    // SPAWN WALL
    // =========================================================

    /*
     * Notes spawn at approximately:
     *
     * z = -11
     *
     * Wall sits closer to camera:
     *
     * z = -10.45
     *
     * This gives the notes some hidden travel distance
     * before they emerge.
     */
    constexpr float SPAWN_WALL_Z =
        -ROAD_LENGTH + 0.55f;


    constexpr float SPAWN_WALL_HEIGHT =
        3.00f;


    // =========================================================
    // COLORS
    // =========================================================

    constexpr float LEFT_R =
        1.0f;

    constexpr float LEFT_G =
        140.0f / 255.0f;

    constexpr float LEFT_B =
        40.0f / 255.0f;


    constexpr float RIGHT_R =
        60.0f / 255.0f;

    constexpr float RIGHT_G =
        160.0f / 255.0f;

    constexpr float RIGHT_B =
        1.0f;


    constexpr float DOWN_R =
        1.0f;

    constexpr float DOWN_G =
        220.0f / 255.0f;

    constexpr float DOWN_B =
        40.0f / 255.0f;


    constexpr float JUMP_R =
        70.0f / 255.0f;

    constexpr float JUMP_G =
        235.0f / 255.0f;

    constexpr float JUMP_B =
        1.0f;


    // =========================================================
    // SHADERS
    // =========================================================

    constexpr const char* vertexShaderSource = R"(
        #version 330 core

        layout(location = 0) in vec3 aPosition;
        layout(location = 1) in vec4 aColor;

        out vec4 vertexColor;

        uniform mat4 uMVP;

        void main()
        {
            gl_Position =
                uMVP *
                vec4(aPosition, 1.0);

            vertexColor =
                aColor;
        }
    )";


    constexpr const char* fragmentShaderSource = R"(
        #version 330 core

        in vec4 vertexColor;

        out vec4 FragColor;

        void main()
        {
            FragColor =
                vertexColor;
        }
    )";
}


// =============================================================
// INITIALIZE
// =============================================================

bool Renderer::initialize()
{
    if (!SDL_Init(SDL_INIT_VIDEO))
    {
        std::cerr
            << "SDL_Init failed: "
            << SDL_GetError()
            << '\n';

        return false;
    }


    SDL_GL_SetAttribute(
        SDL_GL_CONTEXT_MAJOR_VERSION,
        3
    );


    SDL_GL_SetAttribute(
        SDL_GL_CONTEXT_MINOR_VERSION,
        3
    );


    SDL_GL_SetAttribute(
        SDL_GL_CONTEXT_PROFILE_MASK,
        SDL_GL_CONTEXT_PROFILE_CORE
    );


    SDL_GL_SetAttribute(
        SDL_GL_DOUBLEBUFFER,
        1
    );


    SDL_GL_SetAttribute(
        SDL_GL_DEPTH_SIZE,
        24
    );


    window =
        SDL_CreateWindow(
            "OpenRush",

            width,
            height,

            SDL_WINDOW_OPENGL |
            SDL_WINDOW_RESIZABLE |
            SDL_WINDOW_HIGH_PIXEL_DENSITY
        );


    if (!window)
    {
        std::cerr
            << "Window creation failed: "
            << SDL_GetError()
            << '\n';

        return false;
    }


    glContext =
        SDL_GL_CreateContext(
            window
        );


    if (!glContext)
    {
        std::cerr
            << "OpenGL context failed: "
            << SDL_GetError()
            << '\n';

        return false;
    }


    if (
        !SDL_GL_MakeCurrent(
            window,
            glContext
        )
    )
    {
        std::cerr
            << "SDL_GL_MakeCurrent failed: "
            << SDL_GetError()
            << '\n';

        return false;
    }


    SDL_GL_SetSwapInterval(1);


    return
        initializeOpenGL();
}


// =============================================================
// OPENGL SETUP
// =============================================================

bool Renderer::initializeOpenGL()
{
    glewExperimental =
        GL_TRUE;


    const GLenum glewResult =
        glewInit();


    if (
        glewResult != GLEW_OK &&
        glewResult != GLEW_ERROR_NO_GLX_DISPLAY
    )
    {
        std::cerr
            << "GLEW failed: "
            << glewGetErrorString(
                glewResult
            )
            << '\n';

        return false;
    }


    glGetError();


    // =========================================================
    // DEPTH
    // =========================================================

    glEnable(
        GL_DEPTH_TEST
    );


    glDepthFunc(
        GL_LEQUAL
    );


    // =========================================================
    // TRANSPARENCY
    // =========================================================

    glEnable(
        GL_BLEND
    );


    glBlendFunc(
        GL_SRC_ALPHA,
        GL_ONE_MINUS_SRC_ALPHA
    );


    /*
     * Keep culling DISABLED.
     *
     * Our gameplay quads are intentionally simple and
     * double-sided for now.
     */
    glDisable(
        GL_CULL_FACE
    );


    // =========================================================
    // VERTEX ARRAY
    // =========================================================

    glGenVertexArrays(
        1,
        &vao
    );


    glGenBuffers(
        1,
        &vbo
    );


    glBindVertexArray(
        vao
    );


    glBindBuffer(
        GL_ARRAY_BUFFER,
        vbo
    );


    /*
     * Vertex format:
     *
     * x y z
     * r g b a
     */
    glVertexAttribPointer(
        0,
        3,
        GL_FLOAT,
        GL_FALSE,

        7 * sizeof(float),

        reinterpret_cast<void*>(
            0
        )
    );


    glEnableVertexAttribArray(
        0
    );


    glVertexAttribPointer(
        1,
        4,
        GL_FLOAT,
        GL_FALSE,

        7 * sizeof(float),

        reinterpret_cast<void*>(
            3 * sizeof(float)
        )
    );


    glEnableVertexAttribArray(
        1
    );


    glBindVertexArray(
        0
    );


    return
        createShaders();
}


// =============================================================
// SHADERS
// =============================================================

bool Renderer::createShaders()
{
    auto compileShader =
        [](
            GLenum type,
            const char* source
        ) -> GLuint
    {
        GLuint shader =
            glCreateShader(
                type
            );


        glShaderSource(
            shader,
            1,
            &source,
            nullptr
        );


        glCompileShader(
            shader
        );


        GLint success =
            GL_FALSE;


        glGetShaderiv(
            shader,
            GL_COMPILE_STATUS,
            &success
        );


        if (!success)
        {
            char log[2048]{};


            glGetShaderInfoLog(
                shader,
                sizeof(log),
                nullptr,
                log
            );


            std::cerr
                << "Shader compile error:\n"
                << log
                << '\n';


            glDeleteShader(
                shader
            );


            return 0;
        }


        return shader;
    };


    const GLuint vertexShader =
        compileShader(
            GL_VERTEX_SHADER,
            vertexShaderSource
        );


    if (!vertexShader)
    {
        return false;
    }


    const GLuint fragmentShader =
        compileShader(
            GL_FRAGMENT_SHADER,
            fragmentShaderSource
        );


    if (!fragmentShader)
    {
        glDeleteShader(
            vertexShader
        );

        return false;
    }


    shaderProgram =
        glCreateProgram();


    glAttachShader(
        shaderProgram,
        vertexShader
    );


    glAttachShader(
        shaderProgram,
        fragmentShader
    );


    glLinkProgram(
        shaderProgram
    );


    GLint success =
        GL_FALSE;


    glGetProgramiv(
        shaderProgram,
        GL_LINK_STATUS,
        &success
    );


    glDeleteShader(
        vertexShader
    );


    glDeleteShader(
        fragmentShader
    );


    if (!success)
    {
        char log[2048]{};


        glGetProgramInfoLog(
            shaderProgram,
            sizeof(log),
            nullptr,
            log
        );


        std::cerr
            << "Shader link error:\n"
            << log
            << '\n';


        return false;
    }


    return true;
}


// =============================================================
// SHUTDOWN
// =============================================================

void Renderer::shutdown()
{
    if (vbo)
    {
        glDeleteBuffers(
            1,
            &vbo
        );

        vbo = 0;
    }


    if (vao)
    {
        glDeleteVertexArrays(
            1,
            &vao
        );

        vao = 0;
    }


    if (shaderProgram)
    {
        glDeleteProgram(
            shaderProgram
        );

        shaderProgram = 0;
    }


    if (glContext)
    {
        SDL_GL_DestroyContext(
            glContext
        );

        glContext = nullptr;
    }


    if (window)
    {
        SDL_DestroyWindow(
            window
        );

        window = nullptr;
    }


    SDL_Quit();
}


// =============================================================
// BEGIN FRAME
// =============================================================

void Renderer::beginFrame()
{
    int pixelWidth =
        width;

    int pixelHeight =
        height;


    SDL_GetWindowSizeInPixels(
        window,
        &pixelWidth,
        &pixelHeight
    );


    width =
        pixelWidth;

    height =
        pixelHeight;


    glViewport(
        0,
        0,
        width,
        height
    );


    glClearColor(
        0.047f,
        0.047f,
        0.070f,
        1.0f
    );


    glClear(
        GL_COLOR_BUFFER_BIT |
        GL_DEPTH_BUFFER_BIT
    );
}


// =============================================================
// END FRAME
// =============================================================

void Renderer::endFrame()
{
    SDL_GL_SwapWindow(
        window
    );
}


// =============================================================
// CHART X -> WORLD X
// =============================================================

float Renderer::chartXToWorld(
    float chartX,
    float halfWidth
) const
{
    constexpr float chartMin =
        2.0f;

    constexpr float chartMax =
        8.0f;


    float normalized =
        (
            chartX -
            chartMin
        ) /
        (
            chartMax -
            chartMin
        );


    normalized =
        std::clamp(
            normalized,
            0.0f,
            1.0f
        );


    /*
     * Restrict the CENTER based on the object's half-width.
     *
     * That means the object itself cannot extend beyond
     * the left/right floor edges.
     */
    const float left =
        -PLAYFIELD_HALF_WIDTH +
        halfWidth;


    const float right =
        PLAYFIELD_HALF_WIDTH -
        halfWidth;


    return
        left +
        normalized *
        (
            right -
            left
        );
}


// =============================================================
// NOTE TIME -> WORLD Z
// =============================================================

float Renderer::timeToWorldZ(
    double noteTime,
    double songTime
) const
{
    const double timeUntil =
        noteTime -
        songTime;


    return
        static_cast<float>(
            -(
                timeUntil /
                approachRate
            ) *
            ROAD_LENGTH
        );
}


// =============================================================
// GENERIC QUAD
// =============================================================

void Renderer::drawWorldQuad(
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
)
{
    const float vertices[] = {

        x1, y, z1,
        r, g, b, a,

        x2, y, z2,
        r, g, b, a,

        x3, y, z3,
        r, g, b, a,


        x1, y, z1,
        r, g, b, a,

        x3, y, z3,
        r, g, b, a,

        x4, y, z4,
        r, g, b, a
    };


    glBindVertexArray(
        vao
    );


    glBindBuffer(
        GL_ARRAY_BUFFER,
        vbo
    );


    glBufferData(
        GL_ARRAY_BUFFER,
        sizeof(vertices),
        vertices,
        GL_DYNAMIC_DRAW
    );


    glDrawArrays(
        GL_TRIANGLES,
        0,
        6
    );
}


// =============================================================
// RECTANGLE
// =============================================================

void Renderer::drawRectangle(
    float centerX,
    float centerZ,

    float objectWidth,
    float objectDepth,

    float y,

    float r,
    float g,
    float b,
    float a
)
{
    const float halfW =
        objectWidth *
        0.5f;


    const float halfD =
        objectDepth *
        0.5f;


    drawWorldQuad(
        centerX - halfW,
        centerZ - halfD,

        centerX + halfW,
        centerZ - halfD,

        centerX + halfW,
        centerZ + halfD,

        centerX - halfW,
        centerZ + halfD,

        y,

        r,
        g,
        b,
        a
    );
}


// =============================================================
// FLOOR
// =============================================================

void Renderer::drawFloor()
{
    // =========================================================
    // FLOOR BACKGROUND
    // =========================================================

    drawWorldQuad(
        -PLAYFIELD_HALF_WIDTH,
        -ROAD_LENGTH,

        PLAYFIELD_HALF_WIDTH,
        -ROAD_LENGTH,

        PLAYFIELD_HALF_WIDTH,
        0.35f,

        -PLAYFIELD_HALF_WIDTH,
        0.35f,

        FLOOR_Y,

        0.065f,
        0.065f,
        0.095f,
        1.0f
    );


    // =========================================================
    // HORIZONTAL GRID
    // =========================================================

    constexpr int gridCount =
        12;


    for (
        int i = 0;
        i <= gridCount;
        ++i
    )
    {
        const float t =
            static_cast<float>(i) /
            static_cast<float>(
                gridCount
            );


        const float z =
            -ROAD_LENGTH +
            t *
            ROAD_LENGTH;


        drawRectangle(
            0.0f,
            z,

            PLAYFIELD_WIDTH,
            0.025f,

            GRID_Y,

            0.18f,
            0.18f,
            0.24f,
            1.0f
        );
    }


    // =========================================================
    // CENTER GUIDE
    // =========================================================

    drawRectangle(
        0.0f,
        -ROAD_LENGTH *
        0.5f,

        0.025f,
        ROAD_LENGTH,

        GRID_Y,

        0.12f,
        0.12f,
        0.17f,
        1.0f
    );


    // =========================================================
    // LEFT BORDER
    // =========================================================

    drawRectangle(
        -PLAYFIELD_HALF_WIDTH,
        -ROAD_LENGTH *
        0.5f,

        0.045f,
        ROAD_LENGTH,

        GRID_Y,

        0.35f,
        0.35f,
        0.45f,
        1.0f
    );


    // =========================================================
    // RIGHT BORDER
    // =========================================================

    drawRectangle(
        PLAYFIELD_HALF_WIDTH,
        -ROAD_LENGTH *
        0.5f,

        0.045f,
        ROAD_LENGTH,

        GRID_Y,

        0.35f,
        0.35f,
        0.45f,
        1.0f
    );


    // =========================================================
    // JUDGMENT LINE
    // =========================================================

    drawRectangle(
        0.0f,
        0.0f,

        PLAYFIELD_WIDTH,
        0.075f,

        NOTE_Y,

        1.0f,
        1.0f,
        1.0f,
        1.0f
    );
}


// =============================================================
// SPAWN WALL
//
// Vertical quad at the far side of the playfield.
//
// Anything traveling behind this wall is hidden by the
// depth buffer and appears naturally when it crosses it.
// =============================================================

void Renderer::drawSpawnWall()
{
    const float wallLeft =
        -PLAYFIELD_HALF_WIDTH;


    const float wallRight =
        PLAYFIELD_HALF_WIDTH;


    const float wallBottom =
        FLOOR_Y;


    const float wallTop =
        SPAWN_WALL_HEIGHT;


    const float z =
        SPAWN_WALL_Z;


    const float vertices[] = {

        // Bottom left
        wallLeft,
        wallBottom,
        z,

        0.09f,
        0.09f,
        0.14f,
        1.0f,


        // Bottom right
        wallRight,
        wallBottom,
        z,

        0.09f,
        0.09f,
        0.14f,
        1.0f,


        // Top right
        wallRight,
        wallTop,
        z,

        0.09f,
        0.09f,
        0.14f,
        1.0f,


        // Bottom left
        wallLeft,
        wallBottom,
        z,

        0.09f,
        0.09f,
        0.14f,
        1.0f,


        // Top right
        wallRight,
        wallTop,
        z,

        0.09f,
        0.09f,
        0.14f,
        1.0f,


        // Top left
        wallLeft,
        wallTop,
        z,

        0.09f,
        0.09f,
        0.14f,
        1.0f
    };


    glBindVertexArray(
        vao
    );


    glBindBuffer(
        GL_ARRAY_BUFFER,
        vbo
    );


    glBufferData(
        GL_ARRAY_BUFFER,
        sizeof(vertices),
        vertices,
        GL_DYNAMIC_DRAW
    );


    glDrawArrays(
        GL_TRIANGLES,
        0,
        6
    );
}


// =============================================================
// SLIDES
// =============================================================

void Renderer::drawLineRibbon(
    const std::vector<const LineNode*>& nodes,
    double songTime
)
{
    if (nodes.size() < 2)
    {
        return;
    }


    constexpr float halfWidth =
        LINE_WIDTH *
        0.5f;


    for (
        std::size_t i = 0;
        i + 1 < nodes.size();
        ++i
    )
    {
        const LineNode& a =
            *nodes[i];


        const LineNode& b =
            *nodes[i + 1];


        const double timeA =
            a.timeSeconds -
            songTime;


        const double timeB =
            b.timeSeconds -
            songTime;


        // =====================================================
        // VISIBILITY
        // =====================================================

        if (
            timeA > approachRate &&
            timeB > approachRate
        )
        {
            continue;
        }


        if (
            timeA < -0.10 &&
            timeB < -0.10
        )
        {
            continue;
        }


        // =====================================================
        // WORLD POSITIONS
        // =====================================================

        const float zA =
            timeToWorldZ(
                a.timeSeconds,
                songTime
            );


        const float zB =
            timeToWorldZ(
                b.timeSeconds,
                songTime
            );


        const float xA =
            chartXToWorld(
                a.x,
                halfWidth
            );


        const float xB =
            chartXToWorld(
                b.x,
                halfWidth
            );


        // =====================================================
        // COLOR
        // =====================================================

        float r =
            0.7f;

        float g =
            0.7f;

        float blue =
            0.7f;


        if (
            a.type ==
            LINE_LEFT
        )
        {
            r =
                LEFT_R;

            g =
                LEFT_G;

            blue =
                LEFT_B;
        }
        else if (
            a.type ==
            LINE_RIGHT
        )
        {
            r =
                RIGHT_R;

            g =
                RIGHT_G;

            blue =
                RIGHT_B;
        }


        // =====================================================
        // SAME-TIME HORIZONTAL SLIDE
        //
        // This now has 0.40 world units of depth.
        // =====================================================

        if (
            std::abs(
                zA -
                zB
            ) <
            0.001f
        )
        {
            const float minX =
                std::min(
                    xA,
                    xB
                );


            const float maxX =
                std::max(
                    xA,
                    xB
                );


            drawRectangle(
                (
                    minX +
                    maxX
                ) *
                0.5f,

                zA,

                (
                    maxX -
                    minX
                ) +
                LINE_WIDTH,

                HORIZONTAL_LINE_DEPTH,

                SLIDE_Y,

                r,
                g,
                blue,
                1.0f
            );


            continue;
        }


        // =====================================================
        // NORMAL SLIDE SEGMENT
        // =====================================================

        drawWorldQuad(
            xA -
            halfWidth,

            zA,


            xA +
            halfWidth,

            zA,


            xB +
            halfWidth,

            zB,


            xB -
            halfWidth,

            zB,


            SLIDE_Y,

            r,
            g,
            blue,
            1.0f
        );
    }
}


// =============================================================
// DRAW CHART
// =============================================================

void Renderer::drawChart(
    const Chart& chart,
    double songTime
)
{
    // =========================================================
    // CAMERA
    // =========================================================

    const float aspect =
        static_cast<float>(
            width
        ) /
        static_cast<float>(
            std::max(
                height,
                1
            )
        );


    const glm::vec3 cameraPosition{
        0.0f,
        4.8f,
        4.2f
    };


    const glm::vec3 cameraTarget{
        0.0f,
        0.0f,
        -5.0f
    };


    const glm::mat4 projection =
        glm::perspective(
            glm::radians(
                48.0f
            ),

            aspect,

            0.1f,
            100.0f
        );


    const glm::mat4 view =
        glm::lookAt(
            cameraPosition,
            cameraTarget,

            glm::vec3{
                0.0f,
                1.0f,
                0.0f
            }
        );


    const glm::mat4 model =
        glm::mat4(
            1.0f
        );


    const glm::mat4 mvp =
        projection *
        view *
        model;


    glUseProgram(
        shaderProgram
    );


    const GLint mvpLocation =
        glGetUniformLocation(
            shaderProgram,
            "uMVP"
        );


    glUniformMatrix4fv(
        mvpLocation,
        1,
        GL_FALSE,
        glm::value_ptr(
            mvp
        )
    );


    // =========================================================
    // FLOOR
    // =========================================================

    drawFloor();


    // =========================================================
    // GROUP SLIDES
    // =========================================================

    std::map<
        int,
        std::vector<const LineNode*>
    > lineGroups;


    for (
        const LineNode& node :
        chart.lineNodes
    )
    {
        lineGroups[
            node.lineGroupId
        ].push_back(
            &node
        );
    }


    // =========================================================
    // SLIDES
    // =========================================================

    for (
        auto& [groupId, nodes] :
        lineGroups
    )
    {
        std::sort(
            nodes.begin(),
            nodes.end(),

            [](
                const LineNode* a,
                const LineNode* b
            )
            {
                return
                    a->indexInLine <
                    b->indexInLine;
            }
        );


        drawLineRibbon(
            nodes,
            songTime
        );
    }


    // =========================================================
    // DOWN / JUMP
    // =========================================================

    for (
        const RoadBlockNode& block :
        chart.roadBlocks
    )
    {
        if (block.judged)
            continue;

        const double timeUntil =
            block.timeSeconds -
            songTime;


        if (
            timeUntil >
            approachRate
        )
        {
            continue;
        }


        if (
            timeUntil <
            -0.10
        )
        {
            continue;
        }


        const float z =
            timeToWorldZ(
                block.timeSeconds,
                songTime
            );


        // =====================================================
        // JUMP
        // =====================================================

        if (
            block.y <
            0.0f
        )
        {
            drawRectangle(
                0.0f,
                z,

                PLAYFIELD_WIDTH -
                0.12f,

                JUMP_DEPTH,

                SPECIAL_Y,

                JUMP_R,
                JUMP_G,
                JUMP_B,
                1.0f
            );

            drawRectangle(
                0.0f,
                z,

                PLAYFIELD_WIDTH -
                0.45f,

                0.10f,

                SPECIAL_Y + 0.006f,

                0.72f,
                0.95f,
                1.0f,
                1.0f
            );
        }


        // =====================================================
        // DOWN
        // =====================================================

        else
        {
            drawRectangle(
                0.0f,
                z,

                PLAYFIELD_WIDTH -
                0.12f,

                SPECIAL_DEPTH,

                SPECIAL_Y,

                DOWN_R,
                DOWN_G,
                DOWN_B,
                1.0f
            );
        }
    }


    // =========================================================
    // NORMAL NOTES
    // =========================================================

    for (
        const SphereNote& note :
        chart.sphereNotes
    )
    {
        if (note.judged)
            continue;

        const double timeUntil =
            note.timeSeconds -
            songTime;


        if (
            timeUntil >
            approachRate
        )
        {
            continue;
        }


        if (
            timeUntil <
            -0.10
        )
        {
            continue;
        }


        const float z =
            timeToWorldZ(
                note.timeSeconds,
                songTime
            );


        const float x =
            chartXToWorld(
                note.x,

                NOTE_WIDTH *
                0.5f
            );


        // =====================================================
        // LEFT
        // =====================================================

        if (
            note.type ==
            NOTE_LEFT
        )
        {
            drawRectangle(
                x,
                z,

                NOTE_WIDTH,
                NOTE_DEPTH,

                NOTE_Y,

                LEFT_R,
                LEFT_G,
                LEFT_B,
                1.0f
            );
        }


        // =====================================================
        // RIGHT
        // =====================================================

        else if (
            note.type ==
            NOTE_RIGHT
        )
        {
            drawRectangle(
                x,
                z,

                NOTE_WIDTH,
                NOTE_DEPTH,

                NOTE_Y,

                RIGHT_R,
                RIGHT_G,
                RIGHT_B,
                1.0f
            );
        }


        // =====================================================
        // UNKNOWN
        // =====================================================

        else
        {
            drawRectangle(
                x,
                z,

                NOTE_WIDTH,
                NOTE_DEPTH,

                NOTE_Y,

                0.85f,
                0.85f,
                0.85f,
                1.0f
            );
        }
    }


    // =========================================================
    // SPAWN WALL
    //
    // Draw last. Depth testing makes it hide notes/slides
    // that are still behind it.
    // =========================================================

    drawSpawnWall();
}

namespace
{
std::array<std::string_view, 7> glyph(char c)
{
    switch (c)
    {
        case 'A': return {"01110","10001","10001","11111","10001","10001","10001"};
        case 'B': return {"11110","10001","10001","11110","10001","10001","11110"};
        case 'C': return {"01111","10000","10000","10000","10000","10000","01111"};
        case 'D': return {"11110","10001","10001","10001","10001","10001","11110"};
        case 'E': return {"11111","10000","10000","11110","10000","10000","11111"};
        case 'F': return {"11111","10000","10000","11110","10000","10000","10000"};
        case 'G': return {"01111","10000","10000","10111","10001","10001","01111"};
        case 'J': return {"00111","00010","00010","00010","10010","10010","01100"};
        case 'L': return {"10000","10000","10000","10000","10000","10000","11111"};
        case 'M': return {"10001","11011","10101","10101","10001","10001","10001"};
        case 'N': return {"10001","11001","10101","10011","10001","10001","10001"};
        case 'O': return {"01110","10001","10001","10001","10001","10001","01110"};
        case 'P': return {"11110","10001","10001","11110","10000","10000","10000"};
        case 'R': return {"11110","10001","10001","11110","10100","10010","10001"};
        case 'S': return {"01111","10000","10000","01110","00001","00001","11110"};
        case 'T': return {"11111","00100","00100","00100","00100","00100","00100"};
        case 'U': return {"10001","10001","10001","10001","10001","10001","01110"};
        case 'V': return {"10001","10001","10001","10001","10001","01010","00100"};
        case 'X': return {"10001","10001","01010","00100","01010","10001","10001"};
        case 'Y': return {"10001","10001","01010","00100","00100","00100","00100"};
        case '0': return {"01110","10001","10011","10101","11001","10001","01110"};
        case '1': return {"00100","01100","00100","00100","00100","00100","01110"};
        case '2': return {"01110","10001","00001","00010","00100","01000","11111"};
        case '3': return {"11110","00001","00001","01110","00001","00001","11110"};
        case '4': return {"00010","00110","01010","10010","11111","00010","00010"};
        case '5': return {"11111","10000","10000","11110","00001","00001","11110"};
        case '6': return {"01110","10000","10000","11110","10001","10001","01110"};
        case '7': return {"11111","00001","00010","00100","01000","01000","01000"};
        case '8': return {"01110","10001","10001","01110","10001","10001","01110"};
        case '9': return {"01110","10001","10001","01111","00001","00001","01110"};
        case ':': return {"00000","00100","00100","00000","00100","00100","00000"};
        case '%': return {"11001","11010","00010","00100","01000","01011","10011"};
        case '.': return {"00000","00000","00000","00000","00000","00110","00110"};
        case '-': return {"00000","00000","00000","11111","00000","00000","00000"};
        case ' ': return {"00000","00000","00000","00000","00000","00000","00000"};
        default: return {"11111","10001","00100","00100","00100","00000","00100"};
    }
}
}

void Renderer::drawHud(
    const GameplayStats& stats,
    Judgment judgment,
    double judgmentAge,
    bool results,
    bool autoplay
)
{
    glDisable(GL_DEPTH_TEST);
    const glm::mat4 hud = glm::ortho(
        0.0f, static_cast<float>(width),
        static_cast<float>(height), 0.0f);
    glUniformMatrix4fv(
        glGetUniformLocation(shaderProgram, "uMVP"), 1, GL_FALSE,
        glm::value_ptr(hud));

    auto quad = [this](float x, float y, float w, float h,
                       float r, float g, float b, float a)
    {
        const float vertices[] = {
            x,y,0,r,g,b,a, x+w,y,0,r,g,b,a, x+w,y+h,0,r,g,b,a,
            x,y,0,r,g,b,a, x+w,y+h,0,r,g,b,a, x,y+h,0,r,g,b,a
        };
        glBindVertexArray(vao);
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_DYNAMIC_DRAW);
        glDrawArrays(GL_TRIANGLES, 0, 6);
    };

    auto text = [&](std::string_view value, float x, float y, float scale,
                    float r, float g, float b, float alpha)
    {
        for (char c : value)
        {
            const auto rows = glyph(c);
            for (int row = 0; row < 7; ++row)
                for (int col = 0; col < 5; ++col)
                    if (rows[row][col] == '1')
                        quad(x + col * scale, y + row * scale,
                             scale, scale, r, g, b, alpha);
            x += 6.0f * scale;
        }
    };

    const float panelAlpha = results ? 0.92f : 0.72f;
    quad(18, 18, results ? 460.0f : 270.0f, results ? 610.0f : 310.0f,
         0.02f, 0.025f, 0.06f, panelAlpha);

    const auto number = [](int value) { return std::to_string(value); };
    if (results)
    {
        text("RESULTS", 55, 55, 6, 0.3f, 0.85f, 1.0f, 1.0f);
        text("SCORE " + number(stats.score), 55, 120, 4, 1, 1, 1, 1);
        text("ACCURACY " + number(static_cast<int>(stats.accuracy())) + "%", 55, 165, 4, 1, 1, 1, 1);
        text("MAX COMBO " + number(stats.maxCombo), 55, 210, 4, 1, 0.85f, 0.25f, 1);
        text("HIT " + number(stats.marvelous + stats.perfect + stats.great + stats.good), 55, 245, 4, 1, 1, 1, 1);
        text("MARVELOUS " + number(stats.marvelous), 55, 275, 4, 1, 0.35f, 0.8f, 1);
        text("PERFECT " + number(stats.perfect), 55, 315, 4, 0.3f, 0.8f, 1, 1);
        text("GREAT " + number(stats.great), 55, 355, 4, 0.4f, 1, 0.45f, 1);
        text("GOOD " + number(stats.good), 55, 395, 4, 1, 0.8f, 0.25f, 1);
        text("MISS " + number(stats.misses), 55, 435, 4, 1, 0.25f, 0.3f, 1);
        text("ESCAPE TO EXIT", 55, 535, 4, 0.7f, 0.7f, 0.8f, 1);
    }
    else
    {
        text("COMBO " + number(stats.combo), 35, 35, 5, 1, 0.82f, 0.2f, 1);
        text("MAX " + number(stats.maxCombo), 35, 72, 3, 0.7f, 0.75f, 0.9f, 1);
        text("SCORE " + number(stats.score), 35, 100, 3, 0.9f, 0.9f, 1, 1);
        text("ACC " + number(static_cast<int>(stats.accuracy())) + "%", 35, 128, 3, 0.9f, 0.9f, 1, 1);
        text("MARV " + number(stats.marvelous), 35, 164, 3, 1, 0.35f, 0.8f, 1);
        text("PERF " + number(stats.perfect), 35, 188, 3, 0.3f, 0.8f, 1, 1);
        text("GREAT " + number(stats.great), 35, 212, 3, 0.4f, 1, 0.45f, 1);
        text("GOOD " + number(stats.good), 35, 236, 3, 1, 0.8f, 0.25f, 1);
        text("MISS " + number(stats.misses), 145, 164, 3, 1, 0.25f, 0.3f, 1);
        text(autoplay ? "AUTO PLAY ON" : "AUTO PLAY OFF",
             35, 258, 3, autoplay ? 0.25f : 0.65f,
             autoplay ? 1.0f : 0.65f, autoplay ? 0.45f : 0.75f, 1);
        text("SPACE JUMP", 35, 282, 3, 0.72f, 0.95f, 1.0f, 1);
        if (judgment != Judgment::None && judgmentAge < 0.9)
        {
            float r = 1, g = 1, b = 1;
            if (judgment == Judgment::Marvelous) { r=1; g=.3f; b=.8f; }
            else if (judgment == Judgment::Perfect) { r=.3f; g=.8f; b=1; }
            else if (judgment == Judgment::Great) { r=.4f; g=1; b=.45f; }
            else if (judgment == Judgment::Good) { r=1; g=.8f; b=.25f; }
            else if (judgment == Judgment::Miss) { r=1; g=.25f; b=.3f; }
            const float alpha = static_cast<float>(std::max(0.0, 1.0 - judgmentAge));
            text(GameplayManager::name(judgment), 420, 560, 7, r, g, b, alpha);
        }
    }
    glEnable(GL_DEPTH_TEST);
}


// =============================================================
// APPROACH RATE
// =============================================================

void Renderer::increaseApproachRate()
{
    approachRate -=
        0.1;


    if (
        approachRate <
        0.5
    )
    {
        approachRate =
            0.5;
    }
}


void Renderer::decreaseApproachRate()
{
    approachRate +=
        0.1;


    if (
        approachRate >
        5.0
    )
    {
        approachRate =
            5.0;
    }
}


double Renderer::getApproachRate() const
{
    return approachRate;
}