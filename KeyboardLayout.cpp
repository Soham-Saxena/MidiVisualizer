#include <stdexcept>

#include "KeyboardLayout.hpp"

float KeyboardLayout::keyboardTop(const Rect& size) const{
    float height = size.getHeight();

    return size.top + height * (1 - this->whiteKeyRatio_);
}

Rect KeyboardLayout::keyRect(unsigned midiKey, const Rect& size) const{
    if (midiKey < this->firstMidiNote_)
        throw std::invalid_argument("Provided midi key cannot be lesser than first midi key of the layout");
    if (midiKey > this->lastMidiNote())
        throw std::invalid_argument("Provided midi key cannot be greater than the last midi key of the layout");
    
    Rect rect{};
    
    const bool whiteKey = this->isWhiteKey(midiKey);
    if (whiteKey){
        int keys       = this->whiteKeyCount(midiKey);
        rect.bottom    = size.bottom;
        rect.top       = keyboardTop(size);
        float keyWidth = (size.getWidth() / this->whiteKeyCount());
        rect.left      = keys * keyWidth;
        rect.right     = (keys + 1) * keyWidth;
    }
    else{
        int wKey = midiKey - 1;
        float wKeyWidth = (size.getWidth() / this->whiteKeyCount());
        float prevWkeyLoc = (this->whiteKeyCount(wKey) + 1) * wKeyWidth;
        float keyWidth = wKeyWidth * this->blackKeyRatio_.second;

        rect.top    = keyboardTop(size);
        rect.bottom = rect.top + (size.bottom - rect.top) * this->blackKeyRatio_.first;
        rect.left   = prevWkeyLoc - keyWidth/2;
        rect.right  = prevWkeyLoc + keyWidth/2;
    }
    
    return rect;
}

Rect KeyboardLayout::areaAboveKeyboard(const Rect& size) const{
    Rect areaAboveKeys{};
    areaAboveKeys.top = size.top;
    areaAboveKeys.left = size.left;
    areaAboveKeys.right = size.right;
    areaAboveKeys.bottom = keyboardTop(size);

    return areaAboveKeys;
}