#include <iostream>
#include <windows.h>
#include <chrono>

#include "TypingInput.hpp"
#include "MidiInput.hpp"
#include "Clock.hpp"
#include "NoteHistory.hpp"
#include "Renderer.hpp"
#include "Widgets/PianoRollWidget.hpp"


enum class Mode{
    Typing,
    MIDIDevice
};
const Mode mode = Mode::Typing;

struct AppData{
    Renderer renderer;
    MidiInput mInput;
    TypingInput tInput;
    NoteHistory noteHistory;
    PianoRollWidget pWidget1;
    PianoRollWidget pWidget2;
    const Clock::duration bufferTime = std::chrono::milliseconds(500);

    bool minimized = false;
};
namespace{
    void updateNoteLifetime(AppData& data){
        data.noteHistory.setNoteLifetime(
            data.pWidget1.visibleDuration() + data.bufferTime
        );
        data.noteHistory.setNoteLifetime(
            data.pWidget2.visibleDuration() + data.bufferTime
        );
    }

    bool pollMessage(MidiMessage& msg, AppData& data){
        if (mode == Mode::MIDIDevice){
            return data.mInput.poll(msg);
        }
        else if (mode == Mode::Typing){
            return data.tInput.poll(msg);
        }
        else return false;
    }

    AppData* lookUpData(HWND window){
        return reinterpret_cast<AppData*>(GetWindowLongPtrW(window, GWLP_USERDATA));
    }
}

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
        if (auto* data = lookUpData(window)){
            if (wParam != SIZE_MINIMIZED){
                data->renderer.resize(LOWORD(lParam), HIWORD(lParam));
                Rect area = data->renderer.area();
                data->pWidget1.updateArea(area);
                data->pWidget2.updateArea(area);
                updateNoteLifetime(*data);
            }
        
            data->minimized = (wParam == SIZE_MINIMIZED);
        }

        return 0;
    }
    if (message == WM_KEYDOWN && mode == Mode::Typing){
        if (auto* data = lookUpData(window)){
            bool wasAlreadyDown = (lParam & (1 << 30)) != 0;
            if (wParam == VK_LEFT){
                if (!wasAlreadyDown) data->tInput.offsetDown();
            }
            else if (wParam == VK_RIGHT){
                if (!wasAlreadyDown) data->tInput.offsetUp();
            }
            else if (wParam == VK_UP){
                if (!wasAlreadyDown) data->tInput.octaveUp();
            }
            else if (wParam == VK_DOWN){
                if (!wasAlreadyDown) data->tInput.octaveDown();
            }
            else
                data->tInput.keyDown(static_cast<char>(wParam), Clock::now());
        }

        return 0;
    }
    if (message == WM_KEYUP && mode == Mode::Typing){
        if (auto* data = lookUpData(window)) 
            data->tInput.keyUp(static_cast<char>(wParam), Clock::now());

        return 0;
    }
    if (message == WM_KILLFOCUS && mode == Mode::Typing){
        if (auto* data = lookUpData(window)) 
            data->tInput.releaseAll(Clock::now());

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

int main(){
    AppData data{};
    data.pWidget1.setPlacement({
        .bottom = Length{.fraction = 0.5},
    });
    data.pWidget2.setPlacement({
        .top = Length{.fraction = 0.5}
    });

    if (mode == Mode::MIDIDevice)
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
    Rect area = data.renderer.area();
    data.pWidget1.updateArea(area);
    data.pWidget2.updateArea(area);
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
        while(pollMessage(event, data)){
            if (!event.isNoteOff() && !event.isNoteOn())
                continue;    
            data.noteHistory.update(event);
        }
        Clock::time_point now = Clock::now();
        data.noteHistory.prune(now);

        if (!data.minimized){
            data.renderer.beginFrame();
            data.renderer.clearRenderArea();
            WidgetContext context = {
                .history = data.noteHistory,
                .now = now,
                .renderer = data.renderer
            };
            data.pWidget1.render(context);
            data.pWidget2.render(context);
            
            HRESULT result = data.renderer.endFrame();
            if (FAILED(result)){
                data.mInput.stop();
                std::cerr << "Failed to draw a frame.\n";

                return 1;
            }
        }
        else MsgWaitForMultipleObjects(0, nullptr, FALSE, 100, QS_ALLINPUT);
    }

    if (mode == Mode::MIDIDevice){
    data.mInput.stop();
        if (data.mInput.callbackError()) {
            std::cerr << "Error while receiving MIDI messages.\n";
            return 1;
        }
    }

    return static_cast<int>(message.wParam);
}