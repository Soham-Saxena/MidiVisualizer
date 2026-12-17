#pragma once
#include <d2d1.h>
#include <windows.h>
#include "KeyboardLayout.hpp"
#include "NoteHistory.hpp"
#include <array>

class Renderer{
    public:
        Renderer() = default;
        explicit Renderer(
            float strokeWidth,
            D2D1::ColorF pressedColor
        ) : 
            pressedColor_(pressedColor),
            strokeWidth_(strokeWidth)
        {}

        Renderer(const Renderer&) = delete;
        Renderer& operator=(const Renderer&) = delete;

        /**
         * Initializes the renderer by attaching it to a window.
         * 
         * @param window The window to attach to.
         */
        bool initialize(HWND window);
        /**
         * Resizes the renderer to provided aspect ratio.
         * 
         * @param width The new width of the renderer.
         * @param height The new height of the renderer.
         */
        void resize(UINT width, UINT height);

        /**
         * Draws a default keyboard (no state checking).
         */
        HRESULT draw(unsigned channel = 0);
        /**
         * Draws the keyboard based on provided state and channel.
         * 
         * @param history The observed @ref NoteHistory to draw.
         * @param channel The `MIDI` channel to observe.
         */
        HRESULT draw(const NoteHistory& history, unsigned channel = 0);

        ~Renderer();
    private:
        ID2D1Factory* factory_ = nullptr; 
        ID2D1HwndRenderTarget* target_ = nullptr;
        D2D1::ColorF pressedColor_{0x15867b};
        KeyboardLayout keyboardLayout_{}; 
        const float strokeWidth_ = 2.0f;

        enum class Brushes{
            Border,
            PressFill,
            Count
        };
        std::array<ID2D1SolidColorBrush*, static_cast<std::size_t>(Brushes::Count)> brushes_{};
        ID2D1SolidColorBrush*& brush(Renderer::Brushes b);
};