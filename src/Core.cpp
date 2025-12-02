#include "../include/Core.hpp"

#include <algorithm>
#include <fstream>
#include <Windows.h>

namespace core {
	const uint32_t randomColor(uint32_t mainCol) {
		uint8_t r = (mainCol >> 16) & 0xFF;
		uint8_t g = (mainCol >> 8) & 0xFF;
		uint8_t b = mainCol & 0xFF;

		constexpr int offset = 35;
		r = clampCanal((int16_t)r + Random::Int(-offset, offset));
		g = clampCanal((int16_t)g + Random::Int(-offset, offset));
		b = clampCanal((int16_t)b + Random::Int(-offset, offset));

		return (255u << 24) | (r << 16u) | (g << 8u) | b;
	}
	
	void moveDown(const int lineFrom) {
		for(auto& block : blocksMap) {
			for (auto& cell : block->getCells()) {
				if (cell.pos.y < lineFrom) {
					cell.pos.y++;
				}
			}
		}

		for (int8_t y = lineFrom - 1; y >= 0; --y) {
			for (uint8_t x = 0; x < 10; ++x) {
				blocksMapStatic[(y + 1) * 10 + x] = blocksMapStatic[y * 10 + x];
			}
		}

		memset(&blocksMapStatic[0], 0, 10 * sizeof(uint8_t));
	}

	void deleteLine(const int line) {
		for (auto& block : blocksMap) {
			auto& cells = block->getCells();

			cells.erase(
				std::remove_if(cells.begin(), cells.end(),
					[line](const Cell c) { return c.pos.y == line; }),
				cells.end()
			);
		}

		memset(&blocksMapStatic[line * 10], 0, 10 * sizeof(uint8_t));
		tryCleanup();
	}

	bool checkLevel(const uint8_t linesCleared) {
		linesClearedCounter += linesCleared;
		linesClearedTotal += linesCleared;
		
		if (linesClearedCounter >= 10) {
			linesClearedCounter -= 10;
			updateLevel();
			return true;
		}

		return false;
	}

	void updateLevel() {
		++level;

		currentColor = colors[level % colors.size()];
		currentSpeed = static_cast<uint16_t>(800.0f * std::pow(0.85f, (float)level));

		currentBlock->setTexture(currentBlock->getTexType(), currentColor);
		nextBlock->setTexture(nextBlock->getTexType(), currentColor);
	}

	void tryCleanup() {
		blocksMap.erase(
			std::remove_if(blocksMap.begin(), blocksMap.end(), [](Block* b) { return b->getCells().empty(); }),
			blocksMap.end()
		);
	}

	std::expected<void, std::string> saveRecord(uint32_t score) {
		try {
			std::filesystem::create_directories(recordPath.parent_path());
		} catch (const std::filesystem::filesystem_error& e) {
			return std::unexpected("Failed to create directories for record file: " + std::string(e.what()));
		}

		std::ofstream file(recordPath, std::ios::binary);

		if (file.is_open()) {
			file.write(reinterpret_cast<const char*>(&score), sizeof(score));
			file.close();

			return {};
		} else {
			return std::unexpected("Failed to open record file for writing");
		}
	}

	std::expected<uint32_t, std::string>  loadRecord() {
		std::ifstream file(recordPath, std::ios::binary);
		uint32_t record = 0;

		if (file.is_open()) {
			file.read(reinterpret_cast<char*>(&record), sizeof(record));
			file.close();
		}

		if (file.good() && file.gcount() == sizeof(record)) {
			return record;
		} else {
			return std::unexpected("Failed to load record from file");
		}
	}

	void resetGame() {
		memset(blocksMapStatic.data(), 0, blocksMapStatic.size() * sizeof(uint8_t));
		blocksMap.clear();
		score = 0;
		level = 0;
		linesClearedCounter = 0;
		linesClearedTotal = 0;
		currentSpeed = 800;
		currentColor = colors[0];
	}
}