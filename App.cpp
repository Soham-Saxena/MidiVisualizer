#include <iostream>
#include <windows.h>

#include "MidiInput.hpp"
#include "Renderer.hpp"
#include "KeyboardState.hpp"

struct AppData{
    Renderer renderer;
    MidiInput mInput;
    KeyboardState state;
    int channel = 0;
    bool minimized = false;
};

LRESULT CALLBACK windowProc(
    HWND window, UINT message, WPARAM wParam, LPARAM lParam
){
    if (message == WM_PAINT){
        PAINTSTRUCT paint{};
        BeginPaint(window, &paint);

        EndPaint(window, &paint);
        return 0;
    }
    if (message == WM_SIZE){
        auto* data = reinterpret_cast<AppData*>(
            GetWindowLongPtrW(window, GWLP_USERDATA)
        );

        if (data){
            if (wParam != SIZE_MINIMIZED)
                data->renderer.resize(LOWORD(lParam), HIWORD(lParam));
        
            data->minimized = (wParam == SIZE_MINIMIZED);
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
    MSG message{};
    bool running = true;

    while(running){
        while (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE)){
            if (message.message == WM_QUIT){
                running = false;
                break;
            }
            
            TranslateMessage(&message);
            DispatchMessageW(&message);
        }
        if(!running) break;

        MidiMessage event;
        while(data.mInput.poll(event)){
            if (!event.isNoteOff() && !event.isNoteOn())
                continue;    
            data.state.update(event);
        }

        if (!data.minimized){
            HRESULT result = data.renderer.draw(data.state, data.channel);
            if (FAILED(result)){
                data.mInput.stop();
                std::cerr << "Failed to draw a frame.\n";

                return 1;
            }
        }
        else MsgWaitForMultipleObjects(0, nullptr, FALSE, 100, QS_ALLINPUT);
    }

    data.mInput.stop();
    if (data.mInput.callbackError()) {
        std::cerr << "Error while receiving MIDI messages.\n";
        return 1;
    }
    return static_cast<int>(message.wParam);
}