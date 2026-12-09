#pragma once

#include <string>
#include <vector>

struct SphereNote
{
    int noteOrder{};

    double timeNormalized{};
    double timeSeconds{};

    float x{};
    float y{};

    int type{};
    bool judged{false};
};

struct LineNode
{
    int noteOrder{};

    double timeNormalized{};
    double timeSeconds{};

    float x{};
    float y{};

    int type{};

    int lineGroupId{-1};
    int indexInLine{-1};
};

struct RoadBlockNode
{
    int noteOrder{};

    double timeNormalized{};
    double timeSeconds{};

    float x{};
    float y{};

    int type{};
    bool judged{false};
};

struct Chart
{
    std::string name;

    std::vector<SphereNote> sphereNotes;
    std::vector<LineNode> lineNodes;
    std::vector<RoadBlockNode> roadBlocks;
};

Chart loadChart(
    const std::string& chartPath,
    double songLength
);