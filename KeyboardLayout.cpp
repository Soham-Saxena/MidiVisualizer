#include "KeyboardLayout.hpp"

#include <stdexcept>

float KeyboardLayout::keyboardTop(const Rect& area) const{
    float height = area.getHeight();

    return area.top + height * (1 - this->whiteKeyRatio_);
}

Rect KeyboardLayout::keyRect(unsigned midiKey, const Rect& area) const{
    if (!contains(midiKey))
        throw std::out_of_range("Provided key is outside the range of the keyboard layout.");

    Rect rect{};
    
    const bool whiteKey = this->isWhiteKey(midiKey);
    if (whiteKey){
        int keys       = this->whiteKeyCount(midiKey);
        rect.bottom    = area.bottom;
        rect.top       = keyboardTop(area);
        float keyWidth = (area.getWidth() / this->whiteKeyCount());
        rect.left      = area.left + keys * keyWidth;
        rect.right     = area.left + (keys + 1) * keyWidth;
    }
    else{
        int wKey = midiKey - 1;
        float wKeyWidth = (area.getWidth() / this->whiteKeyCount());
        float prevWkeyLoc = (this->whiteKeyCount(wKey) + 1) * wKeyWidth;
        float keyWidth = wKeyWidth * this->blackKeyRatio_.second;

        rect.top    = keyboardTop(area);
        rect.bottom = rect.top + (area.bottom - rect.top) * this->blackKeyRatio_.first;
        rect.left   = area.left + prevWkeyLoc - keyWidth/2;
        rect.right  = area.left + prevWkeyLoc + keyWidth/2;
    }
    
    return rect;
}

Rect KeyboardLayout::areaAboveKeyboard(const Rect& area) const{
    Rect areaAboveKeys{};
    areaAboveKeys.top = area.top;
    areaAboveKeys.left = area.left;
    areaAboveKeys.right = area.right;
    areaAboveKeys.bottom = keyboardTop(area);

    return areaAboveKeys;
}