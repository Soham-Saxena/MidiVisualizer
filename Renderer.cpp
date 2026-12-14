#include <iostream>
#include "Renderer.hpp"

namespace{
    //Conversion functions
    // Rect toRect(D2D1_RECT_F d_rect){
    //     return Rect(d_rect.top, d_rect.bottom, d_rect.left, d_rect.right);
    // }
    Rect toRect(D2D1_SIZE_F d_size){
        return Rect(0, d_size.height, 0, d_size.width);
    }

    D2D1_RECT_F toD2D1Rect(Rect rect){
        return D2D1::RectF(rect.left, rect.top, rect.right, rect.bottom);
    }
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
        D2D1::ColorF(D2D1::ColorF::Black),
        &brush_
    );

    return SUCCEEDED(result);
}


void Renderer::resize(UINT width, UINT height){
    if (target_ && width > 0 && height > 0){
        target_ -> Resize(D2D1::SizeU(width, height));
    }
}

HRESULT Renderer::draw(int channel){
    KeyboardState temp{};
    return this->draw(temp, channel);
}

HRESULT Renderer::draw(const KeyboardState& state, int channel){
    target_->BeginDraw();
    target_->Clear(D2D1::ColorF(D2D1::ColorF::White));

    D2D1_SIZE_F size = target_->GetSize();

    auto fillPressedKey = [this](const D2D1_RECT_F& rect){
        D2D1_COLOR_F color = brush_->GetColor();
            brush_->SetColor(D2D1::ColorF(D2D1::ColorF::BlueViolet));
            target_->FillRectangle(
                rect,
                brush_
            );
            brush_->SetColor(color);
            target_->DrawRectangle(
                rect,
                brush_,
                2.0f
            );
    };

    for(unsigned i = this->keyboardLayout_.getFirstNote(); i <= this->keyboardLayout_.lastMidiNote(); i++){
        if (this->keyboardLayout_.isWhiteKey(i)){
            D2D1_RECT_F rect = toD2D1Rect(this->keyboardLayout_.keyRect(i, toRect(size)));
            if (state.pressed.at(channel).at(i))
                fillPressedKey(rect);
            else
                target_->DrawRectangle(
                    rect,
                    brush_,
                    2.0f
                );
        }
    }
    for(unsigned i = this->keyboardLayout_.getFirstNote(); i <= this->keyboardLayout_.lastMidiNote(); i++){
        if (!this->keyboardLayout_.isWhiteKey(i)){
            D2D1_RECT_F rect = toD2D1Rect(this->keyboardLayout_.keyRect(i, toRect(size)));
            if (state.pressed.at(channel).at(i))
                fillPressedKey(rect);
            else
                target_->FillRectangle(
                    rect, 
                    brush_
                );
        }
    }

    return target_->EndDraw();
}


Renderer::~Renderer(){
    if (brush_)
        brush_->Release();
    if (target_)
        target_->Release();
    if (factory_)
        factory_->Release();
    
}

