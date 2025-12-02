#include "../include/Block.hpp"

#include "../include/Core.hpp"
#include <ppl.h>

Block::Block(const Type t) : texType(Random::Int(0, core::raw_tex_count - 1)) {
	switch (t) {
	case I: 
		cells = { Cell{Point(3,1)}, Cell{Point(4,1)}, Cell{Point(5,1)}, Cell{Point(6,1)} };
		pivot = PointF(4.5f, 1.5f);
		break;
	case O:
		cells = { Cell{Point(4,0)}, Cell{Point(5,0)}, Cell{Point(4,1)}, Cell{Point(5,1)} };
		pivot = PointF(4.5f, 0.5f);
		break;
	case T:
		cells = { Cell{Point(5,0)}, Cell{Point(4,1)}, Cell{Point(5,1)}, Cell{Point(6,1)} };
		pivot = PointF(5.0f, 1.0f);
		break;
	case L:
		cells = { Cell{Point(6,0)}, Cell{Point(4,1)}, Cell{Point(5,1)}, Cell{Point(6,1)} };
		pivot = PointF(5.0f, 1.0f);
		break;
	case J:
		cells = { Cell{Point(4,0)}, Cell{Point(4,1)}, Cell{Point(5,1)}, Cell{Point(6,1)} };
		pivot = PointF(5.0f, 1.0f);
		break;
	case S:
		cells = { Cell{Point(5,0)}, Cell{Point(6,0)}, Cell{Point(4,1)}, Cell{Point(5,1)} };
		pivot = PointF(5.0f, 1.0f);
		break;
	case Z:
		cells = { Cell{Point(4,0)}, Cell{Point(5,0)}, Cell{Point(5,1)}, Cell{Point(6,1)} };
		pivot = PointF(5.0f, 1.0f);
		break;
	}

	setTexture(Random::Int(0, core::raw_tex_count - 1), core::randomColor(core::currentColor));
}

Block::Block() : Block((Type)Random::Int(0, 6)) {}

void Block::rotate() {
	std::vector<Point> newPositions;
	newPositions.reserve(cells.size());

	for (const auto& cell : cells) {
		PointF relativePos = PointF(
			static_cast<float>(cell.pos.x) - pivot.x,
			static_cast<float>(cell.pos.y) - pivot.y
		);

		PointF rotatedPos = relativePos.rotate90();
		PointF newPos = rotatedPos + pivot;
		
		newPositions.emplace_back(
			static_cast<uint8_t>(std::round(newPos.x)),
			static_cast<uint8_t>(std::round(newPos.y))
		);
	}

	for (const auto& newPos : newPositions) {
		if (newPos.x >= 10 || newPos.y >= 20 || core::blocksMapStatic[newPos.y * 10 + newPos.x] == 1) {
			return;
		}
	}

	for (uint8_t i = 0; i < cells.size(); ++i) {
		cells[i].pos = newPositions[i];
	}
}

bool Block::down() {
	for (auto& cell : cells) {
		const uint8_t newY = cell.pos.y + 1;
		if (newY >= 20 || core::blocksMapStatic[newY * 10 + cell.pos.x] == 1) {
			return false;
		}
	}

	pivot.y += 1.0f;
	for (auto& cell : cells) {
		++cell.pos.y;
	}

	return true;
}

void Block::left() {
	for (auto& cell : cells) {
		const int8_t newX = cell.pos.x - 1;

		if (newX < 0 || core::blocksMapStatic[cell.pos.y * 10 + newX] == 1) {
			return;
		} 
	}

	pivot.x -= 1.0f;
	for (auto& cell : cells) {
		--cell.pos.x;
	}
}

void Block::right() {
	for (auto& cell : cells) {
		const uint8_t newX = cell.pos.x + 1;
		if (newX >= 10 || core::blocksMapStatic[cell.pos.y * 10 + newX] == 1) {
			return;
		}
	}

	pivot.x += 1.0f;
	for (auto& cell : cells) {
		++cell.pos.x;
	}
}

void Block::setTexture(const uint8_t texType, const uint32_t color) {
	this->color = color;
	this->texType = texType;

	concurrency::parallel_for(size_t(0), (size_t)core::raw_tex_size_y * core::raw_tex_size_x, [&](size_t i) {
		const size_t tex_size = (size_t)core::raw_tex_size_y * core::raw_tex_size_x;
		uint8_t* src = core::raw_tex + texType * tex_size;
		float intensity = src[i] / 255.0f;

		uint8_t r = (uint8_t)(intensity * ((color >> 16) & 0xFF));
		uint8_t g = (uint8_t)(intensity * ((color >> 8) & 0xFF));
		uint8_t b = (uint8_t)(intensity * (color & 0xFF));

		texture[i] = (255 << 24) | (r << 16) | (g << 8) | b;
	});
}

const bool Block::isStuck() const noexcept {
	return std::any_of(cells.begin(), cells.end(), [&](const Cell& cell) {
		return core::blocksMapStatic[cell.pos.y * 10 + cell.pos.x];
	});
}