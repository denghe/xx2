#include "space_linker.h"

#include <cstdint>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

void Require(bool condition, std::string const& message) {
    if (!condition) throw std::runtime_error(message);
}

std::vector<std::uint8_t> MakeGrid(int width, int height, bool borderBlack) {
    std::vector<std::uint8_t> black(static_cast<std::size_t>(width) * height);
    if (!borderBlack) return black;
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            if (x == 0 || y == 0 || x == width - 1 || y == height - 1) {
                black[static_cast<std::size_t>(y) * width + x] = 1;
            }
        }
    }
    return black;
}

void TestSingleDeadZoneGetsShortestTunnel() {
    auto black = MakeGrid(7, 7, true);
    black[3 * 7 + 3] = 1;

    auto result = space_linker::LinkDeadZones(black, 7, 7);
    Require(result.stats.deadZoneCount == 1, "expected one dead zone");
    Require(result.stats.tunnelCount == 1, "expected one tunnel");
    Require(result.stats.connectorPixels == 2, "expected the shortest two-pixel tunnel");
    Require(result.stats.unreachableBlackPixels == 0, "dead zone remains unreachable");
    Require(space_linker::CountUnreachableBlack(black, 7, 7) == 0, "tunnel does not connect to border");
}

void TestDiagonalPixelsAreSeparateComponents() {
    auto black = MakeGrid(7, 7, true);
    black[3 * 7 + 3] = 1;
    black[4 * 7 + 4] = 1;

    auto result = space_linker::LinkDeadZones(black, 7, 7);
    Require(result.stats.deadZoneCount == 2, "diagonal pixels must be separate with four-way adjacency");
    Require(result.stats.tunnelCount == 2, "expected a tunnel for each dead zone");
    Require(result.stats.unreachableBlackPixels == 0, "diagonal dead zones remain unreachable");
}

void TestEachDeadZoneUsesCurrentReachableRegion() {
    auto black = MakeGrid(9, 9, true);
    black[2 * 9 + 4] = 1;
    black[4 * 9 + 4] = 1;

    auto result = space_linker::LinkDeadZones(black, 9, 9);
    Require(result.stats.deadZoneCount == 2, "expected two separate dead zones");
    Require(result.stats.tunnelCount == 2, "expected each dead zone to be connected");
    Require(result.stats.connectorPixels == 2, "second dead zone should use the newly reachable first zone");
    Require(result.stats.unreachableBlackPixels == 0, "dynamic tunnels left black pixels unreachable");
}

void TestAllWhiteBorderUsesVirtualOutsideSource() {
    auto black = MakeGrid(5, 5, false);
    black[2 * 5 + 2] = 1;

    auto result = space_linker::LinkDeadZones(black, 5, 5);
    Require(result.stats.deadZoneCount == 1, "expected one enclosed pixel");
    Require(result.stats.connectorPixels == 2, "expected a shortest path to the outer ring");
    Require(result.stats.unreachableBlackPixels == 0, "virtual outside path did not connect the pixel");
    Require(black[2] == 1 || black[2 * 5] == 1 || black[2 * 5 + 4] == 1 || black[4 * 5 + 2] == 1,
            "the opened path does not touch the outer ring");
}

void TestSolidAndEmptyImages() {
    auto solid = MakeGrid(4, 3, true);
    auto solidResult = space_linker::LinkDeadZones(solid, 4, 3);
    Require(solidResult.stats.deadZoneCount == 0, "solid black image has a dead zone");
    Require(solidResult.stats.connectorPixels == 0, "solid black image should not need a tunnel");

    std::vector<std::uint8_t> empty(4 * 3);
    auto emptyResult = space_linker::LinkDeadZones(empty, 4, 3);
    Require(emptyResult.stats.originalBlackPixels == 0, "white image unexpectedly contains black pixels");
    Require(emptyResult.stats.unreachableBlackPixels == 0, "white image has unreachable black pixels");
}

void TestSingleRowAndColumn() {
    std::vector<std::uint8_t> row{1, 0, 1, 0, 1};
    auto rowResult = space_linker::LinkDeadZones(row, 5, 1);
    Require(rowResult.stats.deadZoneCount == 0, "single row has black pixels away from the border");

    std::vector<std::uint8_t> column{1, 0, 1, 0, 1};
    auto columnResult = space_linker::LinkDeadZones(column, 1, 5);
    Require(columnResult.stats.deadZoneCount == 0, "single column has black pixels away from the border");
}

void TestChannelMaskOnlyMarksNewPixels() {
    auto black = MakeGrid(5, 5, true);
    black[2 * 5 + 2] = 1;

    auto result = space_linker::LinkDeadZones(black, 5, 5);
    std::size_t marked{};
    for (auto value : result.channelMask) marked += value != 0;
    Require(marked == result.stats.connectorPixels, "channel mask count does not match connector count");
    Require(!result.channelMask[2 * 5 + 2], "original black pixel was marked as a new channel");
}

} // namespace

int main() {
    try {
        TestSingleDeadZoneGetsShortestTunnel();
        TestDiagonalPixelsAreSeparateComponents();
        TestEachDeadZoneUsesCurrentReachableRegion();
        TestAllWhiteBorderUsesVirtualOutsideSource();
        TestSolidAndEmptyImages();
        TestSingleRowAndColumn();
        TestChannelMaskOnlyMarksNewPixels();
        std::cout << "space_linker tests passed\n";
        return 0;
    } catch (std::exception const& e) {
        std::cerr << "space_linker tests failed: " << e.what() << '\n';
        return 1;
    }
}
