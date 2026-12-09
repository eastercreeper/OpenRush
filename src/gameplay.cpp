#include "gameplay.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <map>

namespace
{
constexpr int LEFT_NOTE = 8;
constexpr int RIGHT_NOTE = 9;
constexpr int LINE_LEFT = 12;
constexpr int LINE_RIGHT = 13;
constexpr int ROAD_BLOCK = 14;
}

double GameplayStats::accuracy() const
{
    if (totalNotes == 0)
        return 0.0;

    const double maximum = static_cast<double>(totalNotes);
    const double earned =
        marvelous * 1.0 +
        perfect * 0.98 +
        great * 0.80 +
        good * 0.50;
    return earned / maximum * 100.0;
}

GameplayManager::GameplayManager(GameplayConfig configValue)
    : config(configValue)
{
}

void GameplayManager::reset(Chart& chart)
{
    gameplayStats = {};
    earnedPoints = 0.0;
    recentJudgment = Judgment::None;
    recentJudgmentTime = -100.0;
    gameplayStats.totalNotes = static_cast<int>(
        chart.sphereNotes.size() + chart.roadBlocks.size());
    for (auto& note : chart.sphereNotes)
        note.judged = false;
    for (auto& note : chart.roadBlocks)
        note.judged = false;
}

Judgment GameplayManager::press(
    Chart& chart,
    GameplayInput input,
    double songTime
)
{
    bool sphereInput = input == GameplayInput::Left ||
                       input == GameplayInput::Right;
    const int wantedType = input == GameplayInput::Left ? LEFT_NOTE : RIGHT_NOTE;
    const bool wantsJump = input == GameplayInput::Jump;
    SphereNote* closestSphere = nullptr;
    RoadBlockNode* closestBlock = nullptr;
    double closestError = std::numeric_limits<double>::max();
    const double adjustedTime = songTime + config.inputOffsetSeconds;

    if (sphereInput)
    {
        for (auto& note : chart.sphereNotes)
        {
            if (note.judged || note.type != wantedType)
                continue;

            const double error = std::abs(adjustedTime - note.timeSeconds);
            if (error <= config.goodWindowSeconds && error < closestError)
            {
                closestSphere = &note;
                closestError = error;
            }
        }
    }
    else
    {
        for (auto& block : chart.roadBlocks)
        {
            if (block.judged || block.type != ROAD_BLOCK ||
                (block.y < 0.0f) != wantsJump)
                continue;

            const double error = std::abs(adjustedTime - block.timeSeconds);
            if (error <= config.goodWindowSeconds && error < closestError)
            {
                closestBlock = &block;
                closestError = error;
            }
        }
    }

    if (!closestSphere && !closestBlock)
        return Judgment::None;

    if (closestSphere)
        closestSphere->judged = true;
    else
        closestBlock->judged = true;

    Judgment judgment = Judgment::Good;
    if (closestError <= config.marvelousWindowSeconds)
        judgment = Judgment::Marvelous;
    else if (closestError <= config.perfectWindowSeconds)
        judgment = Judgment::Perfect;
    else if (closestError <= config.greatWindowSeconds)
        judgment = Judgment::Great;

    applyJudgment(judgment);
    recentJudgment = judgment;
    recentJudgmentTime = songTime;
    return judgment;
}

void GameplayManager::updateMisses(Chart& chart, double songTime)
{
    for (auto& note : chart.sphereNotes)
    {
        if (!note.judged &&
            songTime + config.inputOffsetSeconds -
                note.timeSeconds > config.goodWindowSeconds)
        {
            note.judged = true;
            applyJudgment(Judgment::Miss);
            recentJudgment = Judgment::Miss;
            recentJudgmentTime = songTime;
        }
    }
    for (auto& block : chart.roadBlocks)
    {
        if (!block.judged && block.type == ROAD_BLOCK &&
            songTime + config.inputOffsetSeconds -
                block.timeSeconds > config.goodWindowSeconds)
        {
            block.judged = true;
            applyJudgment(Judgment::Miss);
            recentJudgment = Judgment::Miss;
            recentJudgmentTime = songTime;
        }
    }
}

std::vector<AutoplayHit> GameplayManager::processAutoplay(
    Chart& chart,
    double songTime
)
{
    std::vector<std::pair<double, GameplayInput>> dueNotes;
    for (const auto& note : chart.sphereNotes)
    {
        if (note.judged)
            continue;
        if (note.type == LEFT_NOTE)
            dueNotes.emplace_back(note.timeSeconds, GameplayInput::Left);
        else if (note.type == RIGHT_NOTE)
            dueNotes.emplace_back(note.timeSeconds, GameplayInput::Right);
    }
    for (const auto& block : chart.roadBlocks)
    {
        if (block.judged || block.type != ROAD_BLOCK)
            continue;
        dueNotes.emplace_back(
            block.timeSeconds,
            block.y < 0.0f ? GameplayInput::Jump : GameplayInput::Down);
    }
    std::stable_sort(
        dueNotes.begin(),
        dueNotes.end(),
        [](const auto& left, const auto& right)
        {
            return left.first < right.first;
        });

    std::vector<AutoplayHit> hits;
    for (const auto& [targetTime, input] : dueNotes)
    {
        if (targetTime - config.inputOffsetSeconds > songTime)
            break;
        const Judgment judgment =
            press(chart, input, targetTime - config.inputOffsetSeconds);
        if (judgment != Judgment::None)
            hits.push_back({input, judgment});
    }
    return hits;
}

bool GameplayManager::holdActive(
    const Chart& chart,
    bool left,
    double songTime
) const
{
    const int wantedType = left ? LINE_LEFT : LINE_RIGHT;
    std::map<int, std::pair<double, double>> groups;
    for (const auto& node : chart.lineNodes)
    {
        if (node.type != wantedType)
            continue;
        auto [it, inserted] = groups.try_emplace(
            node.lineGroupId, std::pair{node.timeSeconds, node.timeSeconds});
        if (!inserted)
        {
            it->second.first = std::min(it->second.first, node.timeSeconds);
            it->second.second = std::max(it->second.second, node.timeSeconds);
        }
    }
    for (const auto& [id, interval] : groups)
    {
        (void)id;
        if (songTime >= interval.first && songTime <= interval.second)
            return true;
    }
    return false;
}

bool GameplayManager::ninetyDegreeSlideAt(
    const Chart& chart,
    double songTime
) const
{
    std::map<int, std::vector<const LineNode*>> groups;
    for (const auto& node : chart.lineNodes)
        groups[node.lineGroupId].push_back(&node);

    for (auto& [id, nodes] : groups)
    {
        (void)id;
        std::sort(nodes.begin(), nodes.end(),
                  [](const LineNode* a, const LineNode* b)
                  { return a->indexInLine < b->indexInLine; });
        for (std::size_t i = 0; i + 1 < nodes.size(); ++i)
        {
            const auto& from = *nodes[i];
            const auto& to = *nodes[i + 1];
            const bool sameTime =
                std::abs(from.timeSeconds - to.timeSeconds) < 0.001;
            if (sameTime && std::abs(to.x - from.x) > 0.001f &&
                std::abs(songTime - from.timeSeconds) <=
                    config.goodWindowSeconds)
                return true;
        }
    }
    return false;
}

std::vector<double> GameplayManager::ninetyDegreeSlideTimes(
    const Chart& chart
) const
{
    std::map<int, std::vector<const LineNode*>> groups;
    for (const auto& node : chart.lineNodes)
        groups[node.lineGroupId].push_back(&node);

    std::vector<double> times;
    for (auto& [id, nodes] : groups)
    {
        (void)id;
        std::sort(nodes.begin(), nodes.end(),
                  [](const LineNode* a, const LineNode* b)
                  { return a->indexInLine < b->indexInLine; });
        for (std::size_t i = 0; i + 1 < nodes.size(); ++i)
        {
            const auto& from = *nodes[i];
            const auto& to = *nodes[i + 1];
            if (std::abs(from.timeSeconds - to.timeSeconds) < 0.001 &&
                std::abs(to.x - from.x) > 0.001f)
                times.push_back(from.timeSeconds);
        }
    }
    std::sort(times.begin(), times.end());
    return times;
}

const GameplayStats& GameplayManager::stats() const
{
    return gameplayStats;
}

Judgment GameplayManager::lastJudgment() const
{
    return recentJudgment;
}

double GameplayManager::lastJudgmentTime() const
{
    return recentJudgmentTime;
}

const char* GameplayManager::name(Judgment judgment)
{
    switch (judgment)
    {
        case Judgment::Marvelous: return "MARVELOUS";
        case Judgment::Perfect: return "PERFECT";
        case Judgment::Great: return "GREAT";
        case Judgment::Good: return "GOOD";
        case Judgment::Miss: return "MISS";
        default: return "";
    }
}

void GameplayManager::applyJudgment(Judgment judgment)
{
    const std::size_t index = static_cast<std::size_t>(judgment);
    earnedPoints += config.weights[index];
    switch (judgment)
    {
        case Judgment::Marvelous: ++gameplayStats.marvelous; ++gameplayStats.combo; break;
        case Judgment::Perfect: ++gameplayStats.perfect; ++gameplayStats.combo; break;
        case Judgment::Great: ++gameplayStats.great; ++gameplayStats.combo; break;
        case Judgment::Good: ++gameplayStats.good; ++gameplayStats.combo; break;
        case Judgment::Miss: ++gameplayStats.misses; gameplayStats.combo = 0; break;
        default: return;
    }
    gameplayStats.maxCombo = std::max(gameplayStats.maxCombo, gameplayStats.combo);
    gameplayStats.score = static_cast<int>(std::lround(earnedPoints * 1000.0));
}
