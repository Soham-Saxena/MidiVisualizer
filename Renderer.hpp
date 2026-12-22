#pragma once

#include <d2d1.h>
#include <array>
#include <windows.h>
#include <wrl/client.h>

#include "KeyboardLayout.hpp"
#include "NoteHistory.hpp"

class Renderer{
    public:
        Renderer() = default;
        explicit Renderer(
            float strokeWidth,
            D2D1::ColorF pressedColor,
            float pixelsPerSecond
        ) : 
            pressedColor_(pressedColor),
            strokeWidth_(strokeWidth),
            pixelsPerSecond_(pixelsPerSecond)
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
        HRESULT draw(const NoteHistory& history, Clock::time_point now, unsigned channel = 0);
        //Returns total duration of visibility of a note bar on the renderer.
        Clock::duration visibleDuration() const;
    private:
        Microsoft::WRL::ComPtr<ID2D1Factory> factory_; 
        Microsoft::WRL::ComPtr<ID2D1HwndRenderTarget> target_;
        D2D1::ColorF pressedColor_{0x15867B};
        D2D1::ColorF whiteColor_{0xFFFFFF};
        D2D1::ColorF whiteBarColor_{0x199E91};
        D2D1::ColorF blackBarColor_{0x0A403A};
        D2D1::ColorF backgroundColor_ = D2D1::ColorF::Black;
        KeyboardLayout keyboardLayout_{}; 
        const float strokeWidth_ = 2.0f;
        float whiteRoundedRadius_ = 9.0f;
        float blackRoundedRadius_ = 5.0f;
        float gapWidth_ = 5.0f;

        enum class Brushes{
            Background,
            Border,
            PressFill,
            WhiteFill,
            WhiteBar,
            BlackBar,
            Count
        };
        std::array<
            Microsoft::WRL::ComPtr<ID2D1SolidColorBrush>, 
            static_cast<std::size_t>(Brushes::Count)
        > brushes_{};
        std::array<
            int,
            static_cast<std::size_t>(Brushes::Count)
        > colors_{};
        Microsoft::WRL::ComPtr<ID2D1SolidColorBrush>& brush(Renderer::Brushes b);
        float pixelsPerSecond_ = 200;
};