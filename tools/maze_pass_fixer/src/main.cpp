#include "pch.h"
#include <filesystem>
#include <iostream>
#include <queue>
#include <vector>
#include <algorithm>
#include <stb_image.h>
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include <stb_image_write.h>

namespace {

	constexpr int32_t kDx[4] = { 0, 0, -1, 1 };
	constexpr int32_t kDy[4] = { -1, 1, 0, 0 };

	// Black (dark) = passable (can be flood-filled); White (bright) = wall (impassable)
	inline bool IsWallPixel(uint8_t const* rgba) {
		return (int32_t(rgba[0]) + int32_t(rgba[1]) + int32_t(rgba[2])) >= 384;
	}

	inline void SetBlackPixel(uint8_t* rgba) {
		rgba[0] = 0;
		rgba[1] = 0;
		rgba[2] = 0;
		rgba[3] = 255;
	}

	// 4-directional flood fill through black (!isWall) pixels, marking reachable = 1
	int32_t FloodFillBlack(int32_t w, int32_t h, std::vector<uint8_t> const& isWall, std::vector<uint8_t>& reachable, std::queue<int32_t>& q) {
		int32_t filled = 0;
		while (!q.empty()) {
			int32_t cur = q.front();
			q.pop();
			int32_t cx = cur % w;
			int32_t cy = cur / w;
			for (int d = 0; d < 4; ++d) {
				int32_t nx = cx + kDx[d];
				int32_t ny = cy + kDy[d];
				if (nx < 0 || nx >= w || ny < 0 || ny >= h) continue;
				int32_t ni = ny * w + nx;
				if (!isWall[ni] && !reachable[ni]) {
					reachable[ni] = 1;
					++filled;
					q.push(ni);
				}
			}
		}
		return filled;
	}

	// Fresh verification: count black pixels NOT reachable from the outermost ring via 4-connected black paths
	int32_t CountDeadPixelsFromBorder(int32_t w, int32_t h, std::vector<uint8_t> const& isWall) {
		int32_t n = w * h;
		std::vector<uint8_t> vis(n, 0);
		std::queue<int32_t> q;

		auto trySeed = [&](int32_t x, int32_t y) {
			int32_t idx = y * w + x;
			if (!isWall[idx] && !vis[idx]) {
				vis[idx] = 1;
				q.push(idx);
			}
		};

		for (int32_t x = 0; x < w; ++x) {
			trySeed(x, 0);
			trySeed(x, h - 1);
		}
		for (int32_t y = 1; y < h - 1; ++y) {
			trySeed(0, y);
			trySeed(w - 1, y);
		}

		FloodFillBlack(w, h, isWall, vis, q);

		int32_t dead = 0;
		for (int32_t i = 0; i < n; ++i) {
			if (!isWall[i] && !vis[i]) {
				++dead;
			}
		}
		return dead;
	}

	struct ProcessStats {
		int32_t w{};
		int32_t h{};
		int32_t initialDeadPixels{};
		int32_t bridgesCarved{};
		int32_t wallPixelsCarved{};
		int32_t remainingDeadPixels{};
	};

	bool ProcessMazePng(std::filesystem::path const& inPath, std::filesystem::path const& outPath, ProcessStats& stats) {
		auto inStr = xx::U8AsString(inPath.u8string());
		int32_t w = 0, h = 0, origComp = 0;
		uint8_t* raw = stbi_load(inStr.c_str(), &w, &h, &origComp, 4);
		if (!raw || w <= 0 || h <= 0) {
			if (raw) stbi_image_free(raw);
			return false;
		}
		auto guard = xx::MakeSimpleScopeGuard([&] { stbi_image_free(raw); });

		stats = {};
		stats.w = w;
		stats.h = h;

		int32_t n = w * h;
		std::vector<uint8_t> isWall(n, 0);
		int32_t totalBlack = 0;
		for (int32_t i = 0; i < n; ++i) {
			if (IsWallPixel(raw + i * 4)) {
				isWall[i] = 1;
			}
			else {
				++totalBlack;
			}
		}

		if (totalBlack == 0) {
			auto outStr = xx::U8AsString(outPath.u8string());
			return stbi_write_png(outStr.c_str(), w, h, 4, raw, w * 4) != 0;
		}

		// Step 1: 4-directional flood fill from all black pixels on the outermost ring
		std::vector<uint8_t> reachable(n, 0);
		std::queue<int32_t> q;
		int32_t reachedBlack = 0;

		auto trySeedBorder = [&](int32_t x, int32_t y) {
			int32_t idx = y * w + x;
			if (!isWall[idx] && !reachable[idx]) {
				reachable[idx] = 1;
				++reachedBlack;
				q.push(idx);
			}
		};

		for (int32_t x = 0; x < w; ++x) {
			trySeedBorder(x, 0);
			trySeedBorder(x, h - 1);
		}
		for (int32_t y = 1; y < h - 1; ++y) {
			trySeedBorder(0, y);
			trySeedBorder(w - 1, y);
		}

		// Edge case: outermost ring is completely white, but there are black pixels inside.
		// Carve the shortest 4-connected tunnel from the nearest border pixel to the closest black pixel.
		if (q.empty()) {
			int32_t bestDist = std::numeric_limits<int32_t>::max();
			int32_t bestIdx = -1;
			int32_t bestBorderX = 0, bestBorderY = 0;
			for (int32_t y = 0; y < h; ++y) {
				for (int32_t x = 0; x < w; ++x) {
					int32_t idx = y * w + x;
					if (isWall[idx]) continue;
					int32_t dl = x, dr = w - 1 - x, dt = y, db = h - 1 - y;
					int32_t dmin = std::min({ dl, dr, dt, db });
					if (dmin < bestDist) {
						bestDist = dmin;
						bestIdx = idx;
						if (dmin == dl) { bestBorderX = 0; bestBorderY = y; }
						else if (dmin == dr) { bestBorderX = w - 1; bestBorderY = y; }
						else if (dmin == dt) { bestBorderX = x; bestBorderY = 0; }
						else { bestBorderX = x; bestBorderY = h - 1; }
					}
				}
			}
			if (bestIdx >= 0) {
				int32_t tx = bestIdx % w, ty = bestIdx / w;
				int32_t x = bestBorderX, y = bestBorderY;
				while (x != tx || y != ty) {
					int32_t idx = y * w + x;
					if (isWall[idx]) {
						isWall[idx] = 0;
						SetBlackPixel(raw + idx * 4);
						++stats.wallPixelsCarved;
						++totalBlack;
					}
					if (!reachable[idx]) {
						reachable[idx] = 1;
						++reachedBlack;
						q.push(idx);
					}
					if (x < tx) ++x;
					else if (x > tx) --x;
					else if (y < ty) ++y;
					else if (y > ty) --y;
				}
				if (!reachable[bestIdx]) {
					reachable[bestIdx] = 1;
					++reachedBlack;
					q.push(bestIdx);
				}
				++stats.bridgesCarved;
			}
		}

		reachedBlack += FloodFillBlack(w, h, isWall, reachable, q);
		stats.initialDeadPixels = totalBlack - reachedBlack;

		// Step 2: Iteratively connect the nearest dead zone to the reachable region
		// via multi-source 4-directional BFS through white walls.
		std::vector<int32_t> dist(n);
		std::vector<int32_t> parent(n);
		std::vector<int32_t> bfsQueue;
		bfsQueue.reserve(n);

		while (reachedBlack < totalBlack) {
			std::fill(dist.begin(), dist.end(), -1);
			std::fill(parent.begin(), parent.end(), -1);
			bfsQueue.clear();

			for (int32_t i = 0; i < n; ++i) {
				if (reachable[i]) {
					dist[i] = 0;
					bfsQueue.push_back(i);
				}
			}

			int32_t foundDeadIdx = -1;
			size_t head = 0;
			while (head < bfsQueue.size() && foundDeadIdx < 0) {
				int32_t cur = bfsQueue[head++];
				int32_t cx = cur % w;
				int32_t cy = cur / w;
				int32_t nd = dist[cur] + 1;

				for (int d = 0; d < 4; ++d) {
					int32_t nx = cx + kDx[d];
					int32_t ny = cy + kDy[d];
					if (nx < 0 || nx >= w || ny < 0 || ny >= h) continue;
					int32_t ni = ny * w + nx;
					if (dist[ni] != -1) continue;
					dist[ni] = nd;
					parent[ni] = cur;
					if (!isWall[ni] && !reachable[ni]) {
						foundDeadIdx = ni;
						break;
					}
					bfsQueue.push_back(ni);
				}
			}

			if (foundDeadIdx < 0) break;

			// Carve the shortest 4-connected path from foundDeadIdx back to reachable region
			int32_t cur = foundDeadIdx;
			while (cur != -1 && !reachable[cur]) {
				if (isWall[cur]) {
					isWall[cur] = 0;
					SetBlackPixel(raw + cur * 4);
					++stats.wallPixelsCarved;
					++totalBlack;
				}
				reachable[cur] = 1;
				++reachedBlack;
				q.push(cur);
				cur = parent[cur];
			}
			++stats.bridgesCarved;

			// Absorb the newly connected dead zone (and any 4-connected neighbors) into reachable
			reachedBlack += FloodFillBlack(w, h, isWall, reachable, q);
		}

		// Step 3: Verify 0 dead zones remain from the outermost ring
		stats.remainingDeadPixels = CountDeadPixelsFromBorder(w, h, isWall);

		auto outStr = xx::U8AsString(outPath.u8string());
		return stbi_write_png(outStr.c_str(), w, h, 4, raw, w * 4) != 0;
	}

}

int main(int argc, char** argv) {
#ifdef _WIN32
	SetConsoleOutputCP(CP_UTF8);
#endif
	bool interactive = (argc <= 1);
	std::filesystem::path workDir = (argc > 1)
		? std::filesystem::path(argv[1])
		: std::filesystem::current_path();

	if (!std::filesystem::exists(workDir) || !std::filesystem::is_directory(workDir)) {
		std::cerr << "directory not found: " << xx::U8AsString(workDir.u8string()) << "\n";
		return 1;
	}

	std::cout << "tool: maze_pass_fixer (*.png -> pass_*.png, remove 4-way dead zones)\n\n"
	          << "working dir: " << xx::U8AsString(workDir.u8string()) << "\n";

	if (interactive) {
		std::cout << "\npress ENTER to continue...";
		std::cin.get();
	}

	std::vector<std::filesystem::path> pngFiles;
	for (auto&& entry : std::filesystem::directory_iterator(workDir)) {
		if (!entry.is_regular_file()) continue;
		auto p = entry.path();
		auto ext = xx::U8AsString(p.extension().u8string());
		std::transform(ext.begin(), ext.end(), ext.begin(), [](unsigned char c) { return (char)std::tolower(c); });
		if (ext != ".png") continue;

		auto fname = xx::U8AsString(p.filename().u8string());
		if (fname.starts_with("pass_")) continue;

		pngFiles.push_back(std::filesystem::absolute(p));
	}
	std::sort(pngFiles.begin(), pngFiles.end());

	if (pngFiles.empty()) {
		std::cout << "no .png files found in working dir.\n";
	}

	int32_t okCount = 0;
	int32_t failCount = 0;
	for (auto const& inPath : pngFiles) {
		auto fname = xx::U8AsString(inPath.filename().u8string());
		auto outPath = inPath.parent_path() / ("pass_" + fname);

		ProcessStats stats;
		if (ProcessMazePng(inPath, outPath, stats)) {
			++okCount;
			std::cout << "[OK] " << fname << " (" << stats.w << "x" << stats.h << ")"
			          << " -> pass_" << fname
			          << " | initialDead=" << stats.initialDeadPixels
			          << ", bridges=" << stats.bridgesCarved
			          << ", carvedWalls=" << stats.wallPixelsCarved
			          << ", remainingDead=" << stats.remainingDeadPixels << "\n";
		}
		else {
			++failCount;
			std::cerr << "[FAIL] " << fname << "\n";
		}
	}

	std::cout << "\nfinished! processed=" << okCount << ", failed=" << failCount << "\n";
	if (interactive) {
		std::cout << "press ENTER to continue...";
		std::cin.get();
	}

	return failCount > 0 ? 1 : 0;
}
