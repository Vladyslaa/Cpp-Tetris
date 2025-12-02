#include "../include/Main.hpp"

#include <string>
#include <ppl.h>

int APIENTRY wWinMain(
    _In_ HINSTANCE hInstance,
    _In_opt_ HINSTANCE hPrevInstance,
    _In_ LPWSTR lpCmdLine,
    _In_ int nCmdShow
) {
    UNREFERENCED_PARAMETER(hPrevInstance);
    UNREFERENCED_PARAMETER(lpCmdLine);

    Random::Init(std::random_device{}());
	
    core::raw_tex = (uint8_t*)malloc(core::raw_tex_count * core::raw_tex_size_x * core::raw_tex_size_y * sizeof(uint8_t));
    for (uint8_t tex = 0; tex < core::raw_tex_count; ++tex) {
		UINT IDB_tex = 1001 + tex;

        HBITMAP hBmp = (HBITMAP)LoadImageW(
            hInstance,
            MAKEINTRESOURCEW(IDB_tex),
            IMAGE_BITMAP,
            0, 0,
            LR_CREATEDIBSECTION
		); if (!hBmp) {
            MessageBoxW(NULL, L"Failed to load bitmap", L"Error", MB_OK);
            continue;
        }

		BITMAP bmp;
		GetObjectW(hBmp, sizeof(BITMAP), &bmp);

        const size_t tex_size = (size_t)core::raw_tex_size_y * core::raw_tex_size_x;
        uint8_t* dest = core::raw_tex + tex * tex_size;
		uint32_t* src = (uint32_t*)bmp.bmBits;

        concurrency::parallel_for(uint32_t(0), (uint32_t)core::raw_tex_size_y, [&](uint32_t dest_y) {
            uint32_t src_y = core::raw_tex_size_y - 1 - dest_y;
            uint32_t* src_row = src + src_y * core::raw_tex_size_x;
            uint8_t* dest_row = dest + dest_y * core::raw_tex_size_x;

            for (uint32_t x = 0; x < core::raw_tex_size_x; ++x) {
                dest_row[x] = (uint8_t)((src_row[x] >> 16) & 0xFF);
            }
        });

        DeleteObject(hBmp);
    }

    core::currentBlock = new Block();
    core::nextBlock = new Block();

	auto rec = core::loadRecord();
	if (rec) {
		core::record = rec.value();
	}
    else {
        MessageBoxA(NULL, (std::string("Failed to load record: ") + rec.error()).c_str(), "Error", MB_OK | MB_ICONERROR);
    }

    LoadStringW(hInstance, IDS_APP_TITLE, szTitle, MAX_LOADSTRING);
    LoadStringW(hInstance, IDS_APP_CLASS, szWindowClass, MAX_LOADSTRING);

    DialogBoxW(nullptr, MAKEINTRESOURCE(IDD_CONTROLS), nullptr, ControlsDlgProc);

    MyRegisterClass(hInstance);

    if (!InitInstance(hInstance, nCmdShow)) {
        return FALSE;
    }

    MSG msg;
    while (GetMessage(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    if (core::score > core::record) {
        auto res = core::saveRecord(core::score);
        if (!res) {
            MessageBoxA(NULL, (std::string("Failed to save record: ") + res.error()).c_str(), "Error", MB_OK | MB_ICONERROR);
        }
    }

    delete(core::raw_tex);

    return (int)msg.wParam;
}

ATOM MyRegisterClass(HINSTANCE hInstance) {
    WNDCLASSEXW wcex;
    ZeroMemory(&wcex, sizeof(wcex));

    wcex.cbSize = sizeof(WNDCLASSEXW);
    wcex.style = CS_HREDRAW | CS_VREDRAW;
    wcex.lpfnWndProc = WndProc;
    wcex.cbClsExtra = 0;
    wcex.cbWndExtra = 0;
    wcex.hInstance = hInstance;
    wcex.hIcon = LoadIcon(hInstance, MAKEINTRESOURCE(IDI_LOGO));
    wcex.hCursor = LoadCursor(NULL, IDC_ARROW);
    wcex.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wcex.lpszClassName = szWindowClass;

    return RegisterClassExW(&wcex);
}

BOOL InitInstance(HINSTANCE hInstance, int nCmdShow) {
    hInst = hInstance;

    DWORD dwStyle = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
    hMainWnd = CreateWindowW(
        szWindowClass, szTitle,
        dwStyle,
        CW_USEDEFAULT, CW_USEDEFAULT,
        WINDOW_WIDTH, WINDOW_HEIGHT,
        NULL, NULL, hInstance, NULL
    );

    if (!hMainWnd) {
        return FALSE;
    }

    ShowWindow(hMainWnd, nCmdShow);
    UpdateWindow(hMainWnd); 

    return TRUE;
}

LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam) {
    switch (message) {
    case WM_TIMER: {
        switch (wParam) {
        case IDT_WINDOW_TIMER: {
            const HDC hdc = GetDC(hWnd);

            SelectObject(hdc, hLogo1Font);
            DrawTextW(hdc, L"Cpp-Tetris", -1, (RECT*)&LOGO1_RECT, DT_LEFT | DT_TOP | DT_SINGLELINE);
            SelectObject(hdc, hLogo2Font);
            DrawTextW(hdc, L"by Vladysla", -1, (RECT*)&LOGO2_RECT, DT_LEFT | DT_TOP | DT_SINGLELINE);

			SelectObject(hdc, hScoreFont);
            std::wstring scoreText = isPaused ? L"PAUSED     " : (L"Score: " + std::to_wstring(core::score) + L"    ");
			DrawTextW(hdc, scoreText.c_str(), -1, (RECT*)&SCORE_RECT, DT_LEFT | DT_TOP | DT_SINGLELINE);
            std::wstring recordText = L"Record: " + std::to_wstring(core::record);
            DrawTextW(hdc, recordText.c_str(), -1, (RECT*)&SCORE_RECORD_RECT, DT_LEFT | DT_TOP | DT_SINGLELINE);
            std::wstring levelText = L"Level: " + std::to_wstring(core::level);
            DrawTextW(hdc, levelText.c_str(), -1, (RECT*)&LEVEL_RECT, DT_LEFT | DT_TOP | DT_SINGLELINE);
            std::wstring lineText = L"Lines: " + std::to_wstring(core::linesClearedTotal);
            DrawTextW(hdc, lineText.c_str(), -1, (RECT*)&LINES_RECT, DT_LEFT | DT_TOP | DT_SINGLELINE);

            memset(pixelsGame, 0, GAME_WIDTH * GAME_HEIGHT * sizeof(uint32_t));

            for (auto block : core::blocksMap) {
				drawBlock(*block);
            }

            drawBlock(*core::currentBlock);

            StretchDIBits(hdc,
                40, 40, 480, 960,
                0, 0, GAME_WIDTH, GAME_HEIGHT,
                pixelsGame, &bmiGame, DIB_RGB_COLORS, SRCCOPY
            );

            ReleaseDC(hWnd, hdc);
            break;
        }
        case IDT_GAME_TIMER:
            if (!core::currentBlock->down()) lockBlock();

            break;
        }
        break;
    }
    case WM_DESTROY: {
		DeleteObject(hScoreFont);

        DeleteObject(hBitmapGame);
        DeleteObject(hBitmapPrewiew);

        KillTimer(hWnd, IDT_WINDOW_TIMER);
        KillTimer(hWnd, IDT_GAME_TIMER);

        PostQuitMessage(0);
        break;
    }
    case WM_CREATE: {
        CreateWindowW(
            L"STATIC", NULL,
            WS_CHILD | WS_VISIBLE | SS_BLACKFRAME,
            20, 20, 520, 1000,
            hWnd, reinterpret_cast<HMENU>(IDP_DECO_GAME_FRAME),
            ((LPCREATESTRUCT)lParam)->hInstance,
            NULL
        );

        CreateWindowW(
            L"STATIC", NULL,
            WS_CHILD | WS_VISIBLE | SS_BLACKFRAME,
            560, 160, 365, 200,
            hWnd, reinterpret_cast<HMENU>(IDP_DECO_SCORE_FRAME),
            ((LPCREATESTRUCT)lParam)->hInstance,
            NULL
        );

        CreateWindowW(
            L"STATIC", NULL,
            WS_CHILD | WS_VISIBLE | SS_BLACKFRAME,
            560, 380, 365, 200,
            hWnd, reinterpret_cast<HMENU>(IDP_DECO_LEVEL_FRAME),
            ((LPCREATESTRUCT)lParam)->hInstance,
            NULL
        );

        CreateWindowW(
            L"STATIC", NULL,
            WS_CHILD | WS_VISIBLE | SS_BLACKFRAME,
            560, 600, 365, 420,
            hWnd, reinterpret_cast<HMENU>(IDP_DECO_PREWIEW_FRAME),
            ((LPCREATESTRUCT)lParam)->hInstance,
            NULL
        );

        ZeroMemory(&bmiGame, sizeof(bmiGame));
        bmiGame.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        bmiGame.bmiHeader.biWidth = GAME_WIDTH;
        bmiGame.bmiHeader.biHeight = -(int)GAME_HEIGHT;
        bmiGame.bmiHeader.biPlanes = 1;
        bmiGame.bmiHeader.biBitCount = 32;
        bmiGame.bmiHeader.biCompression = BI_RGB;

        hBitmapGame = CreateDIBSection(NULL, &bmiGame, DIB_RGB_COLORS, (void**)&pixelsGame, NULL, 0);

        ZeroMemory(&bmiPrewiew, sizeof(bmiPrewiew));
        bmiPrewiew.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        bmiPrewiew.bmiHeader.biWidth = PREWIEW_WIDTH;
        bmiPrewiew.bmiHeader.biHeight = -(int)PREWIEW_HEIGHT;
        bmiPrewiew.bmiHeader.biPlanes = 1;
        bmiPrewiew.bmiHeader.biBitCount = 32;
        bmiPrewiew.bmiHeader.biCompression = BI_RGB;

        hBitmapPrewiew = CreateDIBSection(NULL, &bmiPrewiew, DIB_RGB_COLORS, (void**)&pixelsPrewiew, NULL, 0);

        Font* f = allFonts;
        for (; f->hFont; ++f) {
            *(f->hFont) = CreateFontW(
                f->size, 0, 0, 0,
                FW_BOLD,
                FALSE, FALSE, FALSE,
                ANSI_CHARSET,
                OUT_DEFAULT_PRECIS,
                CLIP_DEFAULT_PRECIS,
                DEFAULT_QUALITY,
                DEFAULT_PITCH | FF_SWISS,
                L"MS Sans Serif"
            );
        }

        SetTimer(hWnd, IDT_GAME_TIMER, core::currentSpeed, NULL);
        SetTimer(hWnd, IDT_WINDOW_TIMER, 17, NULL);

        PostMessage(hWnd, WM_UPDATE_PREWIEW, 0, 0); 
        break;
    }
    case WM_KEYDOWN:
        if (isGameOver) {
			isGameOver = false;

            SetTimer(hWnd, IDT_GAME_TIMER, core::currentSpeed, NULL);
            SetTimer(hWnd, IDT_WINDOW_TIMER, 17, NULL);

            std::memset(pixelsGame, 0, GAME_WIDTH * GAME_HEIGHT * sizeof(uint32_t));

			core::resetGame();

            delete core::currentBlock;
            delete core::nextBlock;
            core::currentBlock = new Block();
            core::nextBlock = new Block();

            PostMessage(hWnd, WM_UPDATE_PREWIEW, 0, 0);

			break;
        }

        switch (wParam) {
        case VK_LEFT:
        case 'A':
            core::currentBlock->left();
            break;
        case VK_RIGHT: 
        case 'D':
            core::currentBlock->right();
            break;
        case VK_DOWN:
        case 'S':
            if (!core::currentBlock->down()) lockBlock();
            break;
        case VK_UP:
        case 'W':
            core::currentBlock->rotate();
            break;
        case VK_ESCAPE:
			PostQuitMessage(0);
            break;
        case 'P':
            isPaused = !isPaused;
            if (isPaused) {
                KillTimer(hWnd, IDT_GAME_TIMER);
            } else {
                SetTimer(hWnd, IDT_GAME_TIMER, core::currentSpeed, NULL);
            }
			break;
        case VK_SPACE: {
                const HDC hdc = GetDC(hWnd);
                eraseBlock(*core::currentBlock);

                while (core::currentBlock->down()) {
                    drawBlock(*core::currentBlock);

                    StretchDIBits(hdc,
                        40, 40, 480, 960,
                        0, 0, GAME_WIDTH, GAME_HEIGHT,
                        pixelsGame, &bmiGame, DIB_RGB_COLORS, SRCCOPY
                    );

			    	Sleep(3);
			    	eraseBlock(*core::currentBlock);
                }

                ReleaseDC(hWnd, hdc);
			    lockBlock();
                break;
            }
        }
        break;
    case WM_UPDATE_TIMER:
        SetTimer(hWnd, IDT_GAME_TIMER, core::currentSpeed, NULL); 
		break;
    case WM_UPDATE_PREWIEW: {
        const HDC hdc = GetDC(hWnd);
        
        SelectObject(hdc, hScoreFont);
        DrawTextW(hdc, L"Next:", -1, (RECT*)&NEXT_RECT, DT_LEFT | DT_TOP | DT_SINGLELINE);

        drawPrewiew(*core::nextBlock);
        StretchDIBits(hdc,
            580, 675, 325, 325,
            0, 0, PREWIEW_WIDTH, PREWIEW_HEIGHT,
            pixelsPrewiew, &bmiPrewiew, DIB_RGB_COLORS, SRCCOPY
        );

        ReleaseDC(hWnd, hdc);
        break;
    }
    case WM_GAME_OVER: {
        if (core::score > core::record) {
            core::record = core::score;

            auto res = core::saveRecord(core::score);
            if (!res) {
                MessageBoxA(hWnd, (std::string("Failed to save record: ") + res.error()).c_str(), "Error", MB_OK | MB_ICONERROR);
            }
        }

		isGameOver = true;
        const HDC hdc = GetDC(hWnd);
        SelectObject(hdc, hGameOverFont);
        DrawTextW(hdc, L"GAME OVER", -1, (RECT*)&GAME_OVER_RECT, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        ReleaseDC(hWnd, hdc);

        KillTimer(hWnd, IDT_GAME_TIMER);
        KillTimer(hWnd, IDT_WINDOW_TIMER);

        break;
    }
    default:
        return DefWindowProc(hWnd, message, wParam, lParam);
    }

    return 0;
}

INT_PTR CALLBACK ControlsDlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_INITDIALOG: {
        HICON hIcon = (HICON)LoadImage(GetModuleHandle(nullptr), MAKEINTRESOURCE(IDI_LOGO),
        IMAGE_ICON, 32, 32, LR_DEFAULTCOLOR);
        SendMessage(hDlg, WM_SETICON, ICON_SMALL, (LPARAM)hIcon);
        SendMessage(hDlg, WM_SETICON, ICON_BIG, (LPARAM)hIcon);
        return TRUE;
    }
    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case IDOK:
            EndDialog(hDlg, 0);
            return TRUE;
        }
        break;

    case WM_CLOSE:
        EndDialog(hDlg, 0);
        return TRUE;
    }

    return FALSE;
}