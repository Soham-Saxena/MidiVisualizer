#include <stdexcept>

#include "KeyboardLayout.hpp"

D2D1_RECT_F KeyboardLayout::keyRect(unsigned midiKey, D2D1_SIZE_F size) const{
    if (midiKey < this->firstMidiNote_)
        throw std::invalid_argument("Provided midi key cannot be lesser than first midi key of the layout");
    if (midiKey > this->lastMidiNote())
        throw std::invalid_argument("Provided midi key cannot be greater than the last midi key of the layout");
    
    D2D1_RECT_F rect = D2D1::RectF();
    
    const bool whiteKey = this->isWhiteKey(midiKey);
    if (whiteKey){
        int keys       = this->whiteKeyCount(midiKey);
        rect.bottom    = size.height;
        rect.top       = rect.bottom - size.height * this->whiteKeyRatio_;
        float keyWidth = (size.width / this->whiteKeyCount());
        rect.left      = keys * keyWidth;
        rect.right     = (keys + 1) * keyWidth;
    }
    else{
        int wKey = midiKey - 1;
        float wKeyWidth = (size.width / this->whiteKeyCount());
        float prevWkeyLoc = (this->whiteKeyCount(wKey) + 1) * wKeyWidth;
        float keyWidth = wKeyWidth * this->blackKeyRatio_.second;

        rect.top    = size.height - size.height * this->whiteKeyRatio_;
        rect.bottom = rect.top + (size.height - rect.top) * this->blackKeyRatio_.first;
        rect.left   = prevWkeyLoc - keyWidth/2;
        rect.right  = prevWkeyLoc + keyWidth/2;
    }
    
    return rect;
}