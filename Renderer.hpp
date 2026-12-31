#pragma once

#include <d2d1.h>
#include <array>
#include <windows.h>
#include <wrl/client.h>
#include <dwrite.h>
#include <string>

#include "Rect.hpp"

struct ColorOptions{
    D2D1::ColorF pressedKeyColor = D2D1::ColorF(0x15867B);
    D2D1::ColorF whiteKeyColor = D2D1::ColorF(0xFFFFFF);
    D2D1::ColorF whiteBarColor = D2D1::ColorF(0x199E91);
    D2D1::ColorF blackBarColor = D2D1::ColorF(0x0A403A);
    D2D1::ColorF backgroundColor = D2D1::ColorF::Black;
    D2D1::ColorF borderColor = D2D1::ColorF::Black;
};

class Renderer{
    public:
        enum class Brushes{
            Background,
            Border,
            PressFill,
            WhiteFill,
            WhiteBar,
            BlackBar,
            Count
        };
        Renderer(
            ColorOptions cOptions = ColorOptions{}
        ) : 
            colors_{
                cOptions.backgroundColor,
                cOptions.borderColor,
                cOptions.pressedKeyColor,
                cOptions.whiteKeyColor,
                cOptions.whiteBarColor,
                cOptions.blackBarColor
            }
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

        Rect area() const;

        //Drawing functions
        void clearRenderArea(Brushes b = Brushes::Background) { 
            target_->Clear(colors_.at(static_cast<size_t>(b)));
        };
        void fillRect(const Rect& rect, Brushes b);
        void drawRect(const Rect& rect, Brushes b, float strokeWidth = 1.0f);
        void fillRoundedRect(const Rect& rect, const float radius, Brushes b);
        void drawRoundedRect(const Rect& rect, const float radius, Brushes b, float strokeWidth = 1.0f);
        void drawText(const std::string& text, const Rect& textBb, Brushes b);
        void addClip(Rect rect);
        void removeClip();
        void beginFrame() { target_->BeginDraw(); }
        HRESULT endFrame() { return target_->EndDraw(); }
    private:
        Microsoft::WRL::ComPtr<ID2D1Factory> factory_; 
        Microsoft::WRL::ComPtr<ID2D1HwndRenderTarget> target_;
        Microsoft::WRL::ComPtr<IDWriteFactory> textFactory_;
        Microsoft::WRL::ComPtr<IDWriteTextFormat> textFormat_;
        static constexpr float textSize_ = 14.0f;

        std::array<
            Microsoft::WRL::ComPtr<ID2D1SolidColorBrush>, 
            static_cast<std::size_t>(Brushes::Count)
        > brushes_{};
        std::array<
            D2D1::ColorF,
            static_cast<std::size_t>(Brushes::Count)
        > colors_;
        Microsoft::WRL::ComPtr<ID2D1SolidColorBrush>& brush(Renderer::Brushes b);
        D2D1::ColorF color(Renderer::Brushes b) const;
        bool createBrush(Renderer::Brushes brush);
};