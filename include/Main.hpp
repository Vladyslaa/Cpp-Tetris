#pragma once

#include "../resource.h"
#include "../include/Core.hpp"

#define NOMINMAX
#include <Windows.h>

constexpr size_t MAX_LOADSTRING = 100;

constexpr UINT IDT_WINDOW_TIMER = 1;
constexpr UINT IDT_GAME_TIMER = 2;

constexpr UINT IDP_DECO_GAME_FRAME = 2000;
constexpr UINT IDP_DECO_PREWIEW_FRAME = 2001;
constexpr UINT IDP_DECO_SCORE_FRAME = 2002;
constexpr UINT IDP_DECO_LEVEL_FRAME = 2003;

constexpr UINT WM_UPDATE_TIMER = WM_USER + 1;
constexpr UINT WM_UPDATE_PREWIEW = WM_USER + 2;
constexpr UINT WM_GAME_OVER = WM_USER + 3;

constexpr int WINDOW_WIDTH = 960;
constexpr int WINDOW_HEIGHT = 1080;

struct Font {
	HFONT* hFont;
	UINT size;
};

HFONT hLogo1Font;
HFONT hLogo2Font;
HFONT hScoreFont;
HFONT hGameOverFont;

constexpr RECT LOGO1_RECT = { 580, 25, 900, 100 };
constexpr RECT LOGO2_RECT = { 580, 100, 900, 150 };

constexpr RECT SCORE_RECT = { 580, 175, 900, 225 };
constexpr RECT SCORE_RECORD_RECT = { 580, 275, 900, 325 };

constexpr RECT LEVEL_RECT = { 580, 400, 900, 450 };
constexpr RECT LINES_RECT = { 580, 500, 900, 550 };

constexpr RECT NEXT_RECT = { 580, 620, 900, 675 };

constexpr RECT GAME_OVER_RECT = { 30, 445, 530, 595 };
bool isGameOver = false;

Font allFonts[] = {
	{ &hScoreFont, 48 },
	{ &hLogo1Font, 72 },
	{ &hLogo2Font, 36 },
	{ &hGameOverFont, 96 },
	{ NULL }
};

HINSTANCE hInst;
WCHAR szTitle[MAX_LOADSTRING];
WCHAR szWindowClass[MAX_LOADSTRING];
HWND hMainWnd;

ATOM MyRegisterClass(HINSTANCE hInstance);
BOOL InitInstance(HINSTANCE, int);
LRESULT CALLBACK WndProc(HWND, UINT, WPARAM, LPARAM);
INT_PTR CALLBACK ControlsDlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam);

constexpr uint16_t GAME_WIDTH = 10 * 16;
constexpr uint16_t GAME_HEIGHT = 20 * 16;
HBITMAP hBitmapGame;
uint32_t* pixelsGame;
BITMAPINFO bmiGame;

constexpr uint8_t PREWIEW_WIDTH = 5 * 16;
constexpr uint8_t PREWIEW_HEIGHT = 5 * 16;
HBITMAP hBitmapPrewiew;
uint32_t* pixelsPrewiew;
BITMAPINFO bmiPrewiew;



bool isPaused = false;

inline void checkLines() {
	std::vector<uint8_t> fullLines = {};

	for (int8_t y = 0; y < 20; ++y) {
		bool isFull = true;
		for (uint8_t x = 0; x < 10; ++x) {
			if (core::blocksMapStatic[y * 10 + x] == 0) {
				isFull = false;
				break;
			}
		}
		if (isFull) fullLines.push_back(y);
	}

	switch (fullLines.size()) {
	case 1:
		core::score += 100;
		break;
	case 2:
		core::score += 300;
		break;
	case 3:
		core::score += 500;
		break;
	case 4:
		core::score += 800;
		break;
	default:
		break;
	}

	if (core::checkLevel(fullLines.size())) { PostMessage(hMainWnd, WM_UPDATE_TIMER, 0, 0); }

	for (const auto line : fullLines) {
		core::deleteLine(line);
		core::moveDown(line);
	}
}

inline void lockBlock() {
	core::blocksMap.push_back(core::currentBlock);

	if (core::currentBlock->isStuck()) {
		PostMessage(hMainWnd, WM_GAME_OVER, 0, 0);
		return;
	}

	for(auto& cell : core::currentBlock->getCells()) {
		const uint8_t x = cell.pos.x;
		const uint8_t y = cell.pos.y;
		core::blocksMapStatic[y * 10 + x] = 1;
	}

	core::currentBlock = core::nextBlock;
	core::nextBlock = new Block();

	PostMessage(hMainWnd, WM_UPDATE_PREWIEW, 0, 0);
	checkLines();
}

inline void drawBlock(Block& block) {
	const auto texture = block.getTexture();
	for (auto& cell : block.getCells()) {
		const uint16_t x = cell.pos.x * 16;
		const uint16_t y = cell.pos.y * 16;
		if (y >= GAME_HEIGHT) continue;

		for (uint8_t i = 0; i < 16; ++i) {
			uint32_t* dst = &pixelsGame[(y + i) * GAME_WIDTH + x];
			const uint32_t* src = &texture[i * 16];

			memcpy(dst, src, 16 * sizeof(uint32_t));
		}
	}
}

inline void eraseBlock(Block& block) {
	for (auto& cell : block.getCells()) {
		const uint16_t x = cell.pos.x * 16;
		const uint16_t y = cell.pos.y * 16;
		if (y >= GAME_HEIGHT) continue;
		for (uint8_t i = 0; i < 16; ++i) {
			for (uint8_t j = 0; j < 16; ++j) {
				pixelsGame[(y + j) * GAME_WIDTH + (x + i)] = 0x00000000;
			}
		}
	}
}

inline void drawPrewiew(Block& block) {
	memset(pixelsPrewiew, 0, PREWIEW_WIDTH * PREWIEW_HEIGHT * sizeof(uint32_t));

	const auto texture = block.getTexture();
	for (auto& cell : block.getCells()) {
		const uint16_t x = cell.pos.x * 16 + (16 * 2);
		const uint16_t y = cell.pos.y * 16 + (16);

		for (uint8_t i = 0; i < 16; ++i) {
			uint32_t* dst = &pixelsPrewiew[(y + i) * PREWIEW_WIDTH + x];
			const uint32_t* src = &texture[i * 16];

			memcpy(dst, src, 16 * sizeof(uint32_t));
		}
	}
}