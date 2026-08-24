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
        40.0f / 255.0f;

    constexpr float JUMP_G =
        200.0f / 255.0f;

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
        glewResult !=
        GLEW_OK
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

                SPECIAL_DEPTH,

                SPECIAL_Y,

                JUMP_R,
                JUMP_G,
                JUMP_B,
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