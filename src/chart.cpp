#include "chart.h"

#include <fstream>
#include <stdexcept>

#include <nlohmann/json.hpp>

using json = nlohmann::json;

Chart loadChart(
    const std::string& chartPath,
    double songLength
)
{
    std::ifstream file(chartPath);

    if (!file.is_open())
    {
        throw std::runtime_error(
            "Could not open chart: " + chartPath
        );
    }

    json root;
    file >> root;

    if (!root.contains("data"))
    {
        throw std::runtime_error(
            "Chart does not contain a data object"
        );
    }

    const auto& data = root["data"];

    Chart chart;

    if (data.contains("name"))
    {
        chart.name =
            data["name"].get<std::string>();
    }

    // -------------------------
    // Sphere notes
    // -------------------------

    if (data.contains("sphereNodes"))
    {
        for (const auto& n : data["sphereNodes"])
        {
            SphereNote note;

            note.noteOrder =
                n["noteOrder"].get<int>();

            note.timeNormalized =
                n["time"].get<double>();

            note.timeSeconds =
                note.timeNormalized * songLength;

            note.x =
                n["position"]["x"].get<float>();

            note.y =
                n["position"]["y"].get<float>();

            note.type =
                n["noteType"].get<int>();

            chart.sphereNotes.push_back(note);
        }
    }

    // -------------------------
    // Line nodes
    // -------------------------

    if (data.contains("lineNodes"))
    {
        for (const auto& n : data["lineNodes"])
        {
            LineNode node;

            node.noteOrder =
                n["noteOrder"].get<int>();

            node.timeNormalized =
                n["time"].get<double>();

            node.timeSeconds =
                node.timeNormalized * songLength;

            node.x =
                n["position"]["x"].get<float>();

            node.y =
                n["position"]["y"].get<float>();

            node.type =
                n["noteType"].get<int>();

            if (n.contains("lineGroupId") &&
                !n["lineGroupId"].is_null())
            {
                node.lineGroupId =
                    n["lineGroupId"].get<int>();
            }

            if (n.contains("indexInLine") &&
                !n["indexInLine"].is_null())
            {
                node.indexInLine =
                    n["indexInLine"].get<int>();
            }

            chart.lineNodes.push_back(node);
        }
    }

    // -------------------------
    // Road blocks
    // -------------------------

    if (data.contains("roadBlockNodes"))
    {
        for (const auto& n : data["roadBlockNodes"])
        {
            RoadBlockNode block;

            block.noteOrder =
                n["noteOrder"].get<int>();

            block.timeNormalized =
                n["time"].get<double>();

            block.timeSeconds =
                block.timeNormalized * songLength;

            block.x =
                n["position"]["x"].get<float>();

            block.y =
                n["position"]["y"].get<float>();

            block.type =
                n["noteType"].get<int>();

            chart.roadBlocks.push_back(block);
        }
    }

    return chart;
}