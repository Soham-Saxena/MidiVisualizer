#define UNICODE
#define UNICODE_

#include <iostream>
#include <array>
#include <windows.h>

#include "MidiInput.hpp"
#include "Renderer.hpp"
#include "KeyboardState.hpp"

struct AppData{
    Renderer renderer;
    MidiInput mInput;
    KeyboardState state;
    int channel = 0;
};

LRESULT CALLBACK windowProc(
    HWND window, UINT message, WPARAM wParam, LPARAM lParam
){
    if (message == WM_PAINT){
        PAINTSTRUCT paint{};
        BeginPaint(window, &paint);

        auto* data = reinterpret_cast<AppData*>(
            GetWindowLongPtrW(window, GWLP_USERDATA)
        );

        HRESULT result = data ? data->renderer.draw(data->state, data->channel) : E_FAIL;

        EndPaint(window, &paint);

        if(FAILED(result)){
            DestroyWindow(window);
            return 1;
        }
        return 0;
    }
    if (message == WM_SIZE){
        auto* data = reinterpret_cast<AppData*>(
            GetWindowLongPtrW(window, GWLP_USERDATA)
        );

        if (data && wParam != SIZE_MINIMIZED){
            data->renderer.resize(LOWORD(lParam), HIWORD(lParam));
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

void printNoteEvent(const MidiMessage& event){
    if(event.isNoteOff()){//Note release
        std::cout << "Note Release Event."
                    << "\nNote Number: " << event.note
                    << "\n\n";
    }
    else if (event.isNoteOn()) {//Note press
        std::cout << "Note Press Event."
                    << "\nNote Number: "    << event.note
                    << "\nVelocity Value: " << event.velocity
                    << "\n\n";
    }
}

void printKeyboardState(const KeyboardState& state){
    for(int i = 0; i < 16; i++)
        for(int j = 0; j < 128; j++)
            if (state.pressed[i][j])
                std::cout << "Channel: " << i << " Key Pressed: "  << j << " | ";
    std::cout << "\n";
}

int main(){
    AppData data{};
    data.channel = 1;

    if(!data.mInput.start(0, true)) return 1;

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
    if (!data.renderer.initialize(window)){
        std::cerr << "Could not initialize Renderer.\n";
        DestroyWindow(window);
        return 1;
    }
    SetWindowLongPtrW(
        window,
        GWLP_USERDATA,
        reinterpret_cast<LONG_PTR>(&data)
    );
    
    ShowWindow(window, SW_SHOW);
    SetTimer(window, 1, 16, nullptr);

    MSG message{};
    int result;

    while ((result = GetMessageW(&message, nullptr, 0, 0)) > 0){
        MidiMessage event;

        while(data.mInput.poll(event)){
            if (!event.isNoteOff() && !event.isNoteOn())
                continue;
            data.state.update(event);
            InvalidateRect(window, nullptr, FALSE);
        }

        TranslateMessage(&message);
        DispatchMessageW(&message);
    }

    if (data.mInput.callbackError()) {
        std::cerr << "Error while receiving MIDI messages.\n";
        return 1;
    }
    data.mInput.stop();
        
    return result == -1 ? 1 : static_cast<int>(message.wParam);
}