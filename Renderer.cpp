#include <iostream>
#include "Renderer.hpp"
#include "Rect.hpp"
#include <chrono>
#include <algorithm>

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
    constexpr auto borderColor = D2D1::ColorF::Black;
}

Clock::duration Renderer::visibleDuration() const{
    return std::chrono::duration_cast<Clock::duration>(std::chrono::duration<float>(
        keyboardLayout_.areaAboveKeyboard(toRect(target_->GetSize())).getHeight() / pixelsPerSecond_ 
    ));
}

ID2D1SolidColorBrush*& Renderer::brush(Renderer::Brushes b){
    return brushes_.at(static_cast<size_t>(b));
}

bool Renderer::initialize(HWND window){
    HRESULT result = D2D1CreateFactory(
        D2D1_FACTORY_TYPE_SINGLE_THREADED,
        &factory_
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
        &target_
    );
    if (FAILED(result)){
        std::cerr << "Failed to create render target.";
        return false;
    }

    result = target_->CreateSolidColorBrush(
        D2D1::ColorF(borderColor),
        &(brush(Brushes::Border))
    );
    if (FAILED(result)){
        std::cerr << "Failed to create black brush.\n";
        return false;
    }

    result = target_->CreateSolidColorBrush(
        whiteColor_,
        &(brush(Brushes::WhiteFill))
    );
    if (FAILED(result)){
        std::cerr << "Failed to create white brush.\n";
        return false;
    }

    result = target_->CreateSolidColorBrush(
        pressedColor_,
        &(brush(Brushes::PressFill))
    );
    if (FAILED(result)){
        std::cerr << "Failed to create press fill brush.\n";
        return false;
    }

    result = target_->CreateSolidColorBrush(
        whiteBarColor_,
        &(brush(Brushes::WhiteBar))
    );
    if (FAILED(result)){
        std::cerr << "Failed to create white bar brush.\n";
        return false;
    }

    result = target_->CreateSolidColorBrush(
        blackBarColor_,
        &(brush(Brushes::BlackBar))
    );
    if (FAILED(result)){
        std::cerr << "Failed to create black bar brush.\n";
        return false;
    }

    result = target_->CreateSolidColorBrush(
        backgroundColor_,
        &(brush(Brushes::Background))
    );
    return SUCCEEDED(result);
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
    target_->Clear(backgroundColor_);

    D2D1_SIZE_F size = target_->GetSize();

    const Rect r_size = toRect(size);

    auto drawKey = [&](unsigned midiKey){
        D2D1_RECT_F rect = toD2D1Rect(keyboardLayout_.keyRect(midiKey, r_size));
        const bool pressed = history.isHeld(channel, midiKey);
        const bool isWhite = keyboardLayout_.isWhiteKey(midiKey);
        if (pressed)
            target_->FillRectangle(
                rect,
                brush(Brushes::PressFill)
            );
        else if (!isWhite)
            target_->FillRectangle(
                rect,
                brush(Brushes::Border)
            );
        else
            target_->FillRectangle(
                rect,
                brush(Brushes::WhiteFill)
            );

        if(pressed || isWhite)
            target_->DrawRectangle(
                rect,
                brush(Brushes::Border),
                strokeWidth_
            );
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
            target_->FillRoundedRectangle(
                toD2D1RoundedRect(noteBar, radius),
                brush(Brushes::WhiteBar)
            );
        else{
            target_->DrawRoundedRectangle(
                toD2D1RoundedRect(noteBar, radius),
                brush(Brushes::Background),
                gapWidth_ * 2
            );
            target_->FillRoundedRectangle(
                toD2D1RoundedRect(noteBar, radius),
                brush(Brushes::BlackBar)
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

Renderer::~Renderer(){
    for (auto brush : this->brushes_){
        if (brush)
            brush->Release();
    }
    if (target_)
        target_->Release();
    if (factory_)
        factory_->Release();
}

