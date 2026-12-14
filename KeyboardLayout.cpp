#include <stdexcept>

#include "KeyboardLayout.hpp"

Rect KeyboardLayout::keyRect(unsigned midiKey, Rect size) const{
    if (midiKey < this->firstMidiNote_)
        throw std::invalid_argument("Provided midi key cannot be lesser than first midi key of the layout");
    if (midiKey > this->lastMidiNote())
        throw std::invalid_argument("Provided midi key cannot be greater than the last midi key of the layout");
    
    Rect rect{};
    
    const bool whiteKey = this->isWhiteKey(midiKey);
    if (whiteKey){
        int keys       = this->whiteKeyCount(midiKey);
        rect.bottom    = size.getHeight();
        rect.top       = rect.bottom - size.getHeight() * this->whiteKeyRatio_;
        float keyWidth = (size.getWidth() / this->whiteKeyCount());
        rect.left      = keys * keyWidth;
        rect.right     = (keys + 1) * keyWidth;
    }
    else{
        int wKey = midiKey - 1;
        float wKeyWidth = (size.getWidth() / this->whiteKeyCount());
        float prevWkeyLoc = (this->whiteKeyCount(wKey) + 1) * wKeyWidth;
        float keyWidth = wKeyWidth * this->blackKeyRatio_.second;

        rect.top    = size.getHeight() - size.getHeight() * this->whiteKeyRatio_;
        rect.bottom = rect.top + (size.getHeight() - rect.top) * this->blackKeyRatio_.first;
        rect.left   = prevWkeyLoc - keyWidth/2;
        rect.right  = prevWkeyLoc + keyWidth/2;
    }
    
    return rect;
}