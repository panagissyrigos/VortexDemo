#include "DxApp.h"

DxApp* gApp = nullptr;


LRESULT CALLBACK MainWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg)
    {
    case WM_SIZE:
        if (gApp)
        {
            UINT width = LOWORD(lParam);
            UINT height = HIWORD(lParam);
            gApp->OnResize(width, height);
        }
        return 0;

    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;

    case WM_KEYDOWN:
        if (wParam == VK_SPACE) {
            gApp->FlipMovement();
			return 0;
        }
        if (wParam == VK_ESCAPE)
        {
            DestroyWindow(hWnd);
            return 0;
        }
        break;
    }

    return DefWindowProc(hWnd, msg, wParam, lParam);
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int)
{
    DxApp app(hInstance);
    gApp = &app;

    if (!app.Initialize())
        return 0;

    return app.Run();
}
