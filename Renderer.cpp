#include "Renderer.hpp"

#include <iostream>
#include <chrono>
#include <algorithm>
#include <string_view>
#include <string>

#include "Rect.hpp"


using Microsoft::WRL::ComPtr;

namespace{
    //Conversion functions
    Rect toRect(D2D1_SIZE_F d_size){
        return Rect(0, d_size.height, 0, d_size.width);
    }

    D2D1_RECT_F toD2D1Rect(Rect rect){
        return D2D1::RectF(rect.left, rect.top, rect.right, rect.bottom);
    }
    D2D1_ROUNDED_RECT toD2D1RoundedRect(Rect rect, float radius){
        radius = std::min({radius, rect.getWidth()/2, rect.getHeight()/2});
        return D2D1::RoundedRect(toD2D1Rect(rect), radius, radius);
    }

    std::string_view toString(Renderer::Brushes brush){
        switch(brush){
            case Renderer::Brushes::Background: return "Background";
            case Renderer::Brushes::BlackBar: return "Black Bar";
            case Renderer::Brushes::Border: return "Border";
            case Renderer::Brushes::PressFill: return "Pressed Key";
            case Renderer::Brushes::WhiteBar: return "White Bar";
            case Renderer::Brushes::WhiteFill: return "White Fill";
            case Renderer::Brushes::Count: break;
        }
        return "Unknown";
    }
}

Clock::duration Renderer::visibleDuration() const{
    return std::chrono::duration_cast<Clock::duration>(std::chrono::duration<float>(
        keyboardLayout_.areaAboveKeyboard(toRect(target_->GetSize())).getHeight() / pixelsPerSecond_ 
    ));
}

ComPtr<ID2D1SolidColorBrush>& Renderer::brush(Renderer::Brushes b){
    return brushes_.at(static_cast<size_t>(b));
}

D2D1::ColorF Renderer::color(Renderer::Brushes b) const{
    return colors_.at(static_cast<size_t>(b));
}


bool Renderer::initialize(HWND window){
    HRESULT result = D2D1CreateFactory(
        D2D1_FACTORY_TYPE_SINGLE_THREADED,
        factory_.GetAddressOf()
    );
    if (FAILED(result)){
        std::cerr << "Failed to create D2D1 factory.\n";
        return false;
    }

    RECT area{};
    if (!GetClientRect(window, &area)){
        std::cerr << "Failed to get client rectangle.\n";
        return false;
    }

    D2D1_SIZE_U size = D2D1::SizeU(
        area.right - area.left,
        area.bottom - area.top
    );

    result = factory_->CreateHwndRenderTarget(
        D2D1::RenderTargetProperties(),
        D2D1::HwndRenderTargetProperties(window, size),
        target_.GetAddressOf()
    );
    if (FAILED(result)){
        std::cerr << "Failed to create render target.";
        return false;
    }

    result = DWriteCreateFactory(
        DWRITE_FACTORY_TYPE_SHARED,
        __uuidof(IDWriteFactory),
        reinterpret_cast<IUnknown**>(textFactory_.GetAddressOf())
    );
    if (FAILED(result)){
        std::cerr << "Failed to create text factory.";
        return false;
    }

    result = textFactory_->CreateTextFormat(
        L"Segoe UI", nullptr,
        DWRITE_FONT_WEIGHT_NORMAL, DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL,
        textSize_, L"en-us", 
        textFormat_.GetAddressOf()
    );
    if (FAILED(result)){
        std::cerr << "Failed to create text format.";
        return false;
    }
    textFormat_->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
    textFormat_->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_FAR);
    textFormat_->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP);

    bool success = true;
    for (size_t i = 0; i < static_cast<size_t>(Brushes::Count); ++i){
        auto brush = static_cast<Brushes>(i);
        success = createBrush(brush);
        if (!success) return false;
    }
    return success;
}


void Renderer::resize(UINT width, UINT height){
    if (target_ && width > 0 && height > 0){
        target_ -> Resize(D2D1::SizeU(width, height));
    }
}

HRESULT Renderer::draw(unsigned channel){
    NoteHistory temp{};
    return this->draw(temp, Clock::now(), channel);
}

HRESULT Renderer::draw(const NoteHistory& history, Clock::time_point now, unsigned channel){
    target_->BeginDraw();
    target_->Clear(color(Brushes::Background));

    D2D1_SIZE_F size = target_->GetSize();

    const Rect r_size = toRect(size);

    auto drawKey = [&](unsigned midiKey){
        Rect rect = keyboardLayout_.keyRect(midiKey, r_size);
        const bool pressed = history.isHeld(channel, midiKey);
        const bool isWhite = keyboardLayout_.isWhiteKey(midiKey);
        Brushes pickedBrush;
        if (pressed) pickedBrush = Brushes::PressFill;
        else if (!isWhite) pickedBrush = Brushes::Border;
        else pickedBrush = Brushes::WhiteFill;

        fillRect(
            rect,
            pickedBrush
        );

        if(pressed || isWhite)
            drawRect(
                rect,
                Brushes::Border,
                strokeWidth_
            );
        
        if (KeyboardLayout::isC(midiKey)){
            std::string s = noteName(midiKey);
            Rect textBb = rect;
            textBb.bottom -= (textBb.bottom - textBb.top) * textBottomRatio_;

            drawText(
                s,
                textBb,
                Brushes::Border
            );
        }
    };
    Rect drawArea = keyboardLayout_.areaAboveKeyboard(r_size);
    auto drawBar = [&](const Note& note){
        Rect noteBar = keyboardLayout_.keyRect(note.key, r_size);

        const bool isWhite = keyboardLayout_.isWhiteKey(note.key);
        float radius = std::min({
            (isWhite) ? whiteRoundedRadius_ : blackRoundedRadius_,
            noteBar.getWidth()/2
        });
        auto getY = [&](Clock::time_point t){
            return (drawArea.bottom - std::chrono::duration<float>(now - t).count() * pixelsPerSecond_);
        };
        if (note.endTime) //no longer pressed
            noteBar.bottom = getY(note.endTime.value());
        else //pressed
            noteBar.bottom = getY(now) + radius;
        noteBar.top = getY(note.startTime);

        radius = std::min({
            radius,
            noteBar.getHeight()/2
        });

        if (isWhite)
            fillRoundedRect(
                noteBar, 
                radius,
                Brushes::WhiteBar
            );
        else{
            drawRoundedRect(
                noteBar, 
                radius,
                Brushes::Background,
                gapWidth_ * 2
            );
            fillRoundedRect(
                noteBar, 
                radius,
                Brushes::BlackBar
            );
        }
    };
    auto isDrawable = [&](const Note& note){
        return (
            (note.channel == channel) &&
            keyboardLayout_.contains(note.key)
        );
    };

    for(const auto& note : history.notes())
        if (isDrawable(note) && this->keyboardLayout_.isWhiteKey(note.key))
            drawBar(note);
    for(const auto& note : history.notes())
        if (isDrawable(note) && !this->keyboardLayout_.isWhiteKey(note.key))
            drawBar(note);

    const unsigned first = this->keyboardLayout_.getFirstNote();
    const unsigned last = this->keyboardLayout_.lastMidiNote();
    for(unsigned i = first; i <= last; i++){
        if (this->keyboardLayout_.isWhiteKey(i))
            drawKey(i);
    }
    for(unsigned i = first; i <= last; i++){
        if (!this->keyboardLayout_.isWhiteKey(i))
            drawKey(i);
    }

    return target_->EndDraw();
}

bool Renderer::createBrush(Renderer::Brushes b){
    HRESULT result = target_->CreateSolidColorBrush(
        color(b),
        brush(b).GetAddressOf()
    );
    if (FAILED(result))
        std::cerr << "Failed to create " << toString(b) << " brush.\n";
    return SUCCEEDED(result);
}

void Renderer::fillRect(const Rect &rect, Brushes b){
    target_->FillRectangle(
        toD2D1Rect(rect),
        brush(b).Get()
    );
}

void Renderer::drawRect(const Rect &rect, Brushes b, float strokeWidth){
    target_->DrawRectangle(
        toD2D1Rect(rect),
        brush(b).Get(),
        strokeWidth
    );
}

void Renderer::fillRoundedRect(const Rect &rect, const float radius, Brushes b){
    target_->FillRoundedRectangle(
        toD2D1RoundedRect(rect, radius),
        brush(b).Get()
    );
}

void Renderer::drawRoundedRect(const Rect &rect, const float radius, Brushes b, float strokeWidth){
    target_->DrawRoundedRectangle(
        toD2D1RoundedRect(rect, radius),
        brush(b).Get(),
        strokeWidth
    );
}

void Renderer::drawText(const std::string& text, const Rect &textBb, Brushes b){
    std::wstring wide(text.begin(), text.end());

    target_->DrawTextW(
        wide.c_str(), static_cast<UINT32>(wide.size()),
        textFormat_.Get(),
        toD2D1Rect(textBb),
        brush(b).Get()
    );
}
