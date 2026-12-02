#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <limits>
#include <queue>
#include <stdexcept>
#include <utility>
#include <vector>

namespace space_linker {

struct RepairStats {
    std::size_t originalBlackPixels{};
    std::size_t deadZoneCount{};
    std::size_t tunnelCount{};
    std::size_t connectorPixels{};
    std::size_t unreachableBlackPixels{};
};

struct RepairResult {
    RepairStats stats;
    std::vector<std::uint8_t> channelMask;
};

inline void ForEachNeighbor(std::size_t index, int width, int height, auto&& callback) {
    auto const x = index % static_cast<std::size_t>(width);
    auto const y = index / static_cast<std::size_t>(width);
    auto const w = static_cast<std::size_t>(width);
    auto const h = static_cast<std::size_t>(height);

    if (y > 0) callback(index - w);
    if (x > 0) callback(index - 1);
    if (x + 1 < w) callback(index + 1);
    if (y + 1 < h) callback(index + w);
}

inline void FloodBlack(std::vector<std::uint8_t> const& black,
                       std::vector<std::uint8_t>& reached,
                       std::queue<std::size_t>& queue,
                       int width,
                       int height) {
    while (!queue.empty()) {
        auto const current = queue.front();
        queue.pop();
        ForEachNeighbor(current, width, height, [&](std::size_t next) {
            if (black[next] && !reached[next]) {
                reached[next] = 1;
                queue.push(next);
            }
        });
    }
}

inline std::size_t CountDeadZones(std::vector<std::uint8_t> const& black,
                                 std::vector<std::uint8_t> const& reached,
                                 int width,
                                 int height) {
    std::vector<std::uint8_t> visited(black.size());
    std::vector<std::size_t> queue;
    std::size_t count{};

    for (std::size_t start = 0; start < black.size(); ++start) {
        if (!black[start] || reached[start] || visited[start]) continue;
        ++count;
        queue.clear();
        queue.push_back(start);
        visited[start] = 1;
        for (std::size_t cursor = 0; cursor < queue.size(); ++cursor) {
            auto const current = queue[cursor];
            ForEachNeighbor(current, width, height, [&](std::size_t next) {
                if (black[next] && !reached[next] && !visited[next]) {
                    visited[next] = 1;
                    queue.push_back(next);
                }
            });
        }
    }
    return count;
}

inline std::size_t CountUnreachableBlack(std::vector<std::uint8_t> const& black,
                                         int width,
                                         int height) {
    if (width <= 0 || height <= 0) {
        throw std::invalid_argument("image dimensions must be positive");
    }

    auto const w = static_cast<std::size_t>(width);
    auto const h = static_cast<std::size_t>(height);
    if (h > std::numeric_limits<std::size_t>::max() / w || black.size() != w * h) {
        throw std::invalid_argument("black mask size does not match image dimensions");
    }

    std::vector<std::uint8_t> reached(black.size());
    std::queue<std::size_t> queue;
    auto addSeed = [&](std::size_t index) {
        if (black[index] && !reached[index]) {
            reached[index] = 1;
            queue.push(index);
        }
    };

    for (std::size_t x = 0; x < w; ++x) {
        addSeed(x);
        if (h > 1) addSeed((h - 1) * w + x);
    }
    for (std::size_t y = 1; y + 1 < h; ++y) {
        addSeed(y * w);
        if (w > 1) addSeed(y * w + w - 1);
    }

    FloodBlack(black, reached, queue, width, height);

    std::size_t unreachable{};
    for (std::size_t i = 0; i < black.size(); ++i) {
        if (black[i] && !reached[i]) ++unreachable;
    }
    return unreachable;
}

inline RepairResult LinkDeadZones(std::vector<std::uint8_t>& black, int width, int height) {
    if (width <= 0 || height <= 0) {
        throw std::invalid_argument("image dimensions must be positive");
    }

    auto const w = static_cast<std::size_t>(width);
    auto const h = static_cast<std::size_t>(height);
    if (h > std::numeric_limits<std::size_t>::max() / w || black.size() != w * h) {
        throw std::invalid_argument("black mask size does not match image dimensions");
    }

    auto const pixelCount = black.size();
    auto const originalBlack = black;
    RepairResult result;
    result.channelMask.resize(pixelCount);
    for (auto value : originalBlack) {
        if (value) ++result.stats.originalBlackPixels;
    }

    std::vector<std::uint8_t> reached(pixelCount);
    std::queue<std::size_t> floodQueue;
    auto addBlackSeed = [&](std::size_t index) {
        if (originalBlack[index] && !reached[index]) {
            reached[index] = 1;
            floodQueue.push(index);
        }
    };

    for (std::size_t x = 0; x < w; ++x) {
        addBlackSeed(x);
        if (h > 1) addBlackSeed((h - 1) * w + x);
    }
    for (std::size_t y = 1; y + 1 < h; ++y) {
        addBlackSeed(y * w);
        if (w > 1) addBlackSeed(y * w + w - 1);
    }
    FloodBlack(originalBlack, reached, floodQueue, width, height);

    result.stats.deadZoneCount = CountDeadZones(originalBlack, reached, width, height);
    if (result.stats.deadZoneCount == 0) {
        return result;
    }

    auto const noParent = std::numeric_limits<std::size_t>::max();
    std::vector<std::size_t> parent(pixelCount, noParent);
    std::vector<std::size_t> distance(pixelCount, noParent);
    using Node = std::pair<std::size_t, std::size_t>;
    std::priority_queue<Node, std::vector<Node>, std::greater<Node>> frontier;

    auto connectComponent = [&](std::size_t target, std::vector<std::size_t> const& path) {
        std::vector<std::size_t> newSources;
        for (auto index : path) {
            if (!reached[index]) {
                if (!black[index]) {
                    black[index] = 1;
                    result.channelMask[index] = 1;
                    ++result.stats.connectorPixels;
                }
                reached[index] = 1;
                newSources.push_back(index);
            }
        }

        std::vector<std::size_t> componentQueue;
        componentQueue.push_back(target);
        reached[target] = 1;
        newSources.push_back(target);
        for (std::size_t cursor = 0; cursor < componentQueue.size(); ++cursor) {
            auto const current = componentQueue[cursor];
            ForEachNeighbor(current, width, height, [&](std::size_t next) {
                if (originalBlack[next] && !reached[next]) {
                    reached[next] = 1;
                    componentQueue.push_back(next);
                    newSources.push_back(next);
                }
            });
        }

        ++result.stats.tunnelCount;
        for (auto source : newSources) {
            if (distance[source] != 0) {
                distance[source] = 0;
                parent[source] = noParent;
                frontier.emplace(0, source);
            }
        }
    };

    bool hasReachableBlack{};
    for (std::size_t i = 0; i < pixelCount; ++i) {
        if (!reached[i]) continue;
        hasReachableBlack = true;
        distance[i] = 0;
        frontier.emplace(0, i);
    }

    if (!hasReachableBlack) {
        // With a white border, open the single shortest entrance first.
        std::vector<std::uint8_t> seen(pixelCount);
        std::vector<std::size_t> parentFromOutside(pixelCount, noParent);
        std::queue<std::size_t> queue;
        auto addOutside = [&](std::size_t index) {
            if (!seen[index]) {
                seen[index] = 1;
                queue.push(index);
            }
        };
        for (std::size_t x = 0; x < w; ++x) {
            addOutside(x);
            if (h > 1) addOutside((h - 1) * w + x);
        }
        for (std::size_t y = 1; y + 1 < h; ++y) {
            addOutside(y * w);
            if (w > 1) addOutside(y * w + w - 1);
        }

        auto target = noParent;
        std::size_t targetParent = noParent;
        while (!queue.empty() && target == noParent) {
            auto const current = queue.front();
            queue.pop();
            ForEachNeighbor(current, width, height, [&](std::size_t next) {
                if (target != noParent) return;
                if (originalBlack[next] && !reached[next]) {
                    target = next;
                    targetParent = current;
                } else if (!seen[next]) {
                    seen[next] = 1;
                    parentFromOutside[next] = current;
                    queue.push(next);
                }
            });
        }
        if (target == noParent) {
            throw std::runtime_error("could not connect any black component to the outer ring");
        }

        std::vector<std::size_t> path;
        for (auto current = targetParent; current != noParent; current = parentFromOutside[current]) {
            path.push_back(current);
        }
        connectComponent(target, path);
    }

    while (result.stats.tunnelCount < result.stats.deadZoneCount) {
        auto target = noParent;
        std::size_t current{};
        while (!frontier.empty()) {
            auto const [currentDistance, index] = frontier.top();
            frontier.pop();
            if (distance[index] != currentDistance) continue;
            current = index;

            ForEachNeighbor(current, width, height, [&](std::size_t next) {
                if (target == noParent && originalBlack[next] && !reached[next]) {
                    target = next;
                }
            });
            if (target != noParent) break;

            ForEachNeighbor(current, width, height, [&](std::size_t next) {
                if (reached[next] || originalBlack[next]) return;
                auto const nextDistance = currentDistance + 1;
                if (nextDistance < distance[next]) {
                    distance[next] = nextDistance;
                    parent[next] = current;
                    frontier.emplace(nextDistance, next);
                }
            });
        }

        if (target == noParent) {
            throw std::runtime_error("could not connect a black dead zone to the reachable area");
        }

        std::vector<std::size_t> path;
        for (auto index = current; index != noParent; index = parent[index]) {
            path.push_back(index);
        }
        connectComponent(target, path);
    }

    result.stats.unreachableBlackPixels = CountUnreachableBlack(black, width, height);
    return result;
}

} // namespace space_linker
