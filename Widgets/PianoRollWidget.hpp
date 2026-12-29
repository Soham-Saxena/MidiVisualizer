#pragma once

#include <stdexcept>

#include "Widget.hpp"
#include "KeyboardLayout.hpp"

class PianoRollWidget : public Widget{
    public: 
        PianoRollWidget() = default;
        void draw(const WidgetContext& context) override;

        //Returns total duration of visibility of a note bar on the renderer.
        Clock::duration visibleDuration() const;
        void setChannel(unsigned channel){
            if (channel > 15){
                throw std::out_of_range("Provided channel is out of range (0 - 15).");
            }
            channel_ = channel;
        }
        unsigned getChannel() const{
            return channel_;
        }
    private:
        unsigned channel_ = 0;
        KeyboardLayout keyboardLayout_{}; 
        const float strokeWidth_ = 2.0f;
        float whiteRoundedRadius_ = 9.0f;
        float blackRoundedRadius_ = 5.0f;
        float gapWidth_ = 5.0f;
        float pixelsPerSecond_ = 200.0f;
        static constexpr float textBottomRatio_ = 0.05f;
};