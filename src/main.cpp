#include "audio.hpp"
#include "game.hpp"
#include "renderer.hpp"

#include <windows.h>
#include <windowsx.h>
#include <objidl.h>
#include <gdiplus.h>
#include <mmsystem.h>

namespace {

struct AppContext {
    ink::AudioSystem audio;
    ink::Game game;
    ink::Renderer renderer;
    int width = 1280;
    int height = 720;
    bool running = true;
};

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    auto* app = reinterpret_cast<AppContext*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));

    switch (msg) {
    case WM_CREATE: {
        auto* cs = reinterpret_cast<CREATESTRUCTW*>(lParam);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(cs->lpCreateParams));
        return 0;
    }
    case WM_SIZE:
        if (app) {
            app->width = LOWORD(lParam);
            app->height = HIWORD(lParam);
        }
        return 0;
    case WM_ERASEBKGND:
        return 1;
    case WM_KEYDOWN:
        if (app && !(lParam & (1 << 30))) {
            app->game.onKeyDown(static_cast<uint32_t>(wParam));
        }
        return 0;
    case WM_KEYUP:
        if (app) {
            app->game.onKeyUp(static_cast<uint32_t>(wParam));
        }
        return 0;
    case WM_MOUSEMOVE:
        if (app) {
            app->game.onMouseMove(GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
        }
        return 0;
    case WM_LBUTTONDOWN:
        if (app) {
            SetCapture(hwnd);
            app->game.onMouseDown(0, GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam), app->width, app->height);
        }
        return 0;
    case WM_LBUTTONUP:
        if (app) {
            ReleaseCapture();
            app->game.onMouseUp(0);
        }
        return 0;
    case WM_RBUTTONDOWN:
        if (app) {
            app->game.onMouseDown(2, GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam), app->width, app->height);
        }
        return 0;
    case WM_RBUTTONUP:
        if (app) {
            app->game.onMouseUp(2);
        }
        return 0;
    case WM_DESTROY:
        if (app) app->running = false;
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

} // namespace

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE, PWSTR, int nCmdShow) {
    timeBeginPeriod(1);

    Gdiplus::GdiplusStartupInput gdiInput;
    ULONG_PTR gdiToken = 0;
    Gdiplus::GdiplusStartup(&gdiToken, &gdiInput, nullptr);

    AppContext app;
    app.audio.init();
    app.game.init(&app.audio);

    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.hCursor = LoadCursorW(nullptr, MAKEINTRESOURCEW(32515));
    wc.lpszClassName = L"InkbladeStickmanWindow";
    RegisterClassExW(&wc);

    RECT wr{0, 0, app.width, app.height};
    AdjustWindowRect(&wr, WS_OVERLAPPEDWINDOW, FALSE);

    HWND hwnd = CreateWindowExW(
        0,
        wc.lpszClassName,
        L"INKBLADE - Infinite Stickman Roguelike (C++20)",
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT,
        wr.right - wr.left, wr.bottom - wr.top,
        nullptr, nullptr, hInstance, &app
    );

    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);

    LARGE_INTEGER freq{}, prev{}, now{};
    QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&prev);

    HDC backDc = nullptr;
    HBITMAP backBmp = nullptr;
    int bufW = 0, bufH = 0;

    MSG msg{};
    while (app.running) {
        while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
            if (msg.message == WM_QUIT) {
                app.running = false;
                break;
            }
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
        if (!app.running) break;

        QueryPerformanceCounter(&now);
        float dt = static_cast<float>(now.QuadPart - prev.QuadPart) / static_cast<float>(freq.QuadPart);
        prev = now;
        if (dt > 0.05f) dt = 0.05f;
        if (dt < 0.0f) dt = 0.0f;

        if (app.width > 0 && app.height > 0) {
            app.game.update(dt, app.width, app.height);

            HDC hdc = GetDC(hwnd);
            if (!backDc || bufW != app.width || bufH != app.height) {
                if (backBmp) DeleteObject(backBmp);
                if (backDc) DeleteDC(backDc);
                backDc = CreateCompatibleDC(hdc);
                backBmp = CreateCompatibleBitmap(hdc, app.width, app.height);
                SelectObject(backDc, backBmp);
                bufW = app.width;
                bufH = app.height;
            }

            app.renderer.render(backDc, app.width, app.height, app.game);
            BitBlt(hdc, 0, 0, app.width, app.height, backDc, 0, 0, SRCCOPY);
            ReleaseDC(hwnd, hdc);
        }

        Sleep(4);
    }

    if (backBmp) DeleteObject(backBmp);
    if (backDc) DeleteDC(backDc);

    app.audio.shutdown();
    Gdiplus::GdiplusShutdown(gdiToken);
    timeEndPeriod(1);
    return 0;
}
