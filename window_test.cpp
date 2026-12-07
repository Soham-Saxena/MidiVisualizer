#define UNICODE
#define _UNICODE   
#include <windows.h>
#include <iostream>
#include "Renderer.hpp"


LRESULT CALLBACK windowProc(
    HWND window, UINT message, WPARAM wParam, LPARAM lParam
){
    if (message == WM_PAINT){
        PAINTSTRUCT paint{};
        BeginPaint(window, &paint);

        auto* renderer = reinterpret_cast<Renderer*>(
            GetWindowLongPtrW(window, GWLP_USERDATA)
        );

        HRESULT result = renderer ? renderer->draw() : E_FAIL;

        EndPaint(window, &paint);

        if(FAILED(result)){
            DestroyWindow(window);
            return 1;
        }
        return 0;
    }
    if (message == WM_SIZE){
        auto* renderer = reinterpret_cast<Renderer*>(
            GetWindowLongPtrW(window, GWLP_USERDATA)
        );

        if (renderer && wParam != SIZE_MINIMIZED){
            renderer->resize(LOWORD(lParam), HIWORD(lParam));
            InvalidateRect(window, nullptr, FALSE);
        }
        return 0;
    }
    if (message == WM_DESTROY){
        PostQuitMessage(0);
        return 0;
    }

    return DefWindowProcW(window, message, wParam, lParam);
}

int main(){
    Renderer renderer;

    HINSTANCE instance = GetModuleHandleW(nullptr);
    const wchar_t className[] = L"MidiWindow";

    WNDCLASSW windowClass{};
    windowClass.lpfnWndProc = windowProc;
    windowClass.hInstance = instance;
    windowClass.lpszClassName = className;
    windowClass.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    windowClass.hbrBackground = GetSysColorBrush(COLOR_WINDOW);

    if (!RegisterClassW(&windowClass)){
        std::cerr << "Failed to register window class.\n";
        return 1;
    }    
    HWND window = CreateWindowExW(
        0,
        className,
        L"MIDI Visualizer",
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT,
        800, 400,
        nullptr, nullptr,
        instance,
        nullptr
    );
    if (!window){
        std::cerr << "Failed to create window handle.\n";
        return 1;
    }
    if (!renderer.initialize(window)){
        std::cerr << "Could not initialize Renderer.\n";
        DestroyWindow(window);
        return 1;
    }
    SetWindowLongPtrW(
        window,
        GWLP_USERDATA,
        reinterpret_cast<LONG_PTR>(&renderer)
    );
    
    ShowWindow(window, SW_SHOW);

    MSG message{};
    int result;

    while ((result = GetMessageW(&message, nullptr, 0, 0)) > 0){
        TranslateMessage(&message);
        DispatchMessageW(&message);
    }

    return result == -1 ? 1 : static_cast<int>(message.wParam);
}