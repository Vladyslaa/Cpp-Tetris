#pragma once

#include <vector>
#include <cstdint>

enum Type : uint8_t { I, O, T, L, J, S, Z };

typedef struct Point {
	uint8_t x;
	uint8_t y;

	Point() : x(0), y(0) {}
	Point(uint8_t x, uint8_t y) : x(x), y(y) {}

	inline Point operator+(const Point pnt) const noexcept  { return Point(x + pnt.x, y + pnt.y); }
	inline Point operator-(const Point pnt) const noexcept  { return Point(x - pnt.x, y - pnt.y); }
	inline Point operator*(const Point pnt) const noexcept  { return Point(x * pnt.x, y * pnt.y); }
	inline Point operator/(const Point pnt) const noexcept  { return Point(x / pnt.x, y / pnt.y); }

} Point;

typedef struct PointF {
	float x;
	float y;

	PointF() : x(0), y(0) {}
	PointF(float x, float y) : x(x), y(y) {}

	inline PointF operator+(const PointF pnt) const noexcept { return PointF(x + pnt.x, y + pnt.y); }
	inline PointF operator-(const PointF pnt) const noexcept { return PointF(x - pnt.x, y - pnt.y); }
	inline PointF operator*(const PointF pnt) const noexcept { return PointF(x * pnt.x, y * pnt.y); }
	inline PointF operator/(const PointF pnt) const noexcept { return PointF(x / pnt.x, y / pnt.y); }

	inline PointF rotate90() const noexcept { return PointF(y, -x); }
} PointF;

typedef struct Cell {
	Point pos;

	Cell() : pos() {}
	Cell(Point p) : pos(p) {}
} Cell;

class Block {
private:
	uint32_t color;
	std::vector<Cell> cells;
	PointF pivot;
	uint8_t texType;
	uint32_t texture[16 * 16] = {0};

public:
	Block(const Type t);
	Block();

	void rotate();

	bool down();
	void left();
	void right();

	inline const uint32_t* getTexture() const noexcept { return texture; }
	inline const uint8_t getTexType() const noexcept { return texType; }
	inline const uint32_t getColor() const noexcept { return color; }
	inline std::vector<Cell>& getCells() noexcept { return cells; }

	void setTexture(const uint8_t texType, const uint32_t color);

	const bool isStuck() const noexcept;
};