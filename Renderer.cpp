#include <iostream>
#include "Renderer.hpp"
#include "Rect.hpp"

namespace{
    //Conversion functions
    Rect toRect(D2D1_SIZE_F d_size){
        return Rect(0, d_size.height, 0, d_size.width);
    }

    D2D1_RECT_F toD2D1Rect(Rect rect){
        return D2D1::RectF(rect.left, rect.top, rect.right, rect.bottom);
    }
    constexpr auto borderColor = D2D1::ColorF::Black;
    constexpr auto backgroundColor = D2D1::ColorF::White;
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
        std::cerr << "Failed to create black brush.";
        return false;
    }

    result = target_->CreateSolidColorBrush(
        pressedColor_,
        &(brush(Brushes::PressFill))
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
    return this->draw(temp, channel);
}

HRESULT Renderer::draw(const NoteHistory& history, unsigned channel){
    target_->BeginDraw();
    target_->Clear(D2D1::ColorF(backgroundColor));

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

        if(pressed || isWhite)
            target_->DrawRectangle(
                rect,
                brush(Brushes::Border),
                strokeWidth_
            );
    };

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

