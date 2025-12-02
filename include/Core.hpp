#pragma once

#include "../include/Block.hpp"
#include "../include/Random.hpp"
#include <cstdint>
#include <filesystem>
#include <expected>
#include <cmath>

namespace core {
	inline std::vector<Block*> blocksMap;
	inline auto blocksMapStatic = std::array<uint8_t, 20 * 10>{};

	inline Block* currentBlock;
	inline Block* nextBlock;

	inline uint32_t score = 0;
	inline uint32_t record = 0;
	inline uint8_t level = 0;
	inline uint8_t linesClearedCounter = 0;
	inline uint16_t linesClearedTotal = 0;

	inline uint16_t currentSpeed = 800;

	constexpr std::array<uint32_t, 8> colors{
		0xFFFF0000, // red
		0xFF00FF00, // green
		0xFF0000FF, // blue
		0xFFFFFF00, // yellow
		0xFF00FFFF, // cyan
		0xFFFF00FF, // violet
		0xFFFFA500, // orange
	};
	inline uint32_t currentColor = colors[0];

	inline constexpr uint8_t raw_tex_count = 10;
	inline constexpr uint8_t raw_tex_size_x = 16;
	inline constexpr uint8_t raw_tex_size_y = 16;
	inline uint8_t* raw_tex = nullptr;

	static const auto recordPath = std::filesystem::current_path() / "save" / "record.bin";

	void moveDown(const int lineFrom);
	void deleteLine(const int line);

	const uint32_t randomColor(uint32_t mainCol);

	bool checkLevel(const uint8_t linesCleared);
	void updateLevel();

	void tryCleanup();

	std::expected<void, std::string> saveRecord(uint32_t score);
	std::expected<uint32_t, std::string> loadRecord();

	inline const uint8_t clampCanal(int16_t c) {
		return c < 0 ? (uint8_t)(-c) : (c > 255 ? (uint8_t)(255 - c) : c);
	}

	void resetGame();
}