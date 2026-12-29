#include "PianoRollWidget.hpp"

#include <chrono>
#include <algorithm>
#include <string>

#include "Renderer.hpp"

void PianoRollWidget::draw(const WidgetContext & context)
{
    Rect size = getLocalArea();

    auto drawKey = [&](unsigned midiKey){
        Rect rect = keyboardLayout_.keyRect(midiKey, size);
        const bool pressed = context.history.isHeld(channel_, midiKey);
        const bool isWhite = keyboardLayout_.isWhiteKey(midiKey);
        Renderer::Brushes pickedBrush;
        if (pressed) pickedBrush = Renderer::Brushes::PressFill;
        else if (!isWhite) pickedBrush = Renderer::Brushes::Border;
        else pickedBrush = Renderer::Brushes::WhiteFill;

        context.renderer.fillRect(
            rect,
            pickedBrush
        );

        if(pressed || isWhite)
            context.renderer.drawRect(
                rect,
                Renderer::Brushes::Border,
                strokeWidth_
            );
        
        if (KeyboardLayout::isC(midiKey)){
            std::string s = noteName(midiKey);
            Rect textBb = rect;
            textBb.bottom -= (textBb.bottom - textBb.top) * textBottomRatio_;

            context.renderer.drawText(
                s,
                textBb,
                Renderer::Brushes::Border
            );
        }
    };
    Rect drawArea = keyboardLayout_.areaAboveKeyboard(size);
    auto drawBar = [&](const Note& note){
        Rect noteBar = keyboardLayout_.keyRect(note.key, size);

        const bool isWhite = keyboardLayout_.isWhiteKey(note.key);
        float radius = std::min({
            (isWhite) ? whiteRoundedRadius_ : blackRoundedRadius_,
            noteBar.getWidth()/2
        });
        auto getY = [&](Clock::time_point t){
            return (drawArea.bottom - std::chrono::duration<float>(context.now - t).count() * pixelsPerSecond_);
        };
        if (note.endTime) //no longer pressed
            noteBar.bottom = getY(note.endTime.value());
        else //pressed
            noteBar.bottom = getY(context.now) + radius;
        noteBar.top = getY(note.startTime);

        radius = std::min({
            radius,
            noteBar.getHeight()/2
        });

        if (isWhite)
            context.renderer.fillRoundedRect(
                noteBar, 
                radius,
                Renderer::Brushes::WhiteBar
            );
        else{
            context.renderer.drawRoundedRect(
                noteBar, 
                radius,
                Renderer::Brushes::Background,
                gapWidth_ * 2
            );
            context.renderer.fillRoundedRect(
                noteBar, 
                radius,
                Renderer::Brushes::BlackBar
            );
        }
    };
    auto isDrawable = [&](const Note& note){
        return (
            (note.channel == channel_) &&
            keyboardLayout_.contains(note.key)
        );
    };

    for(const auto& note : context.history.notes())
        if (isDrawable(note) && this->keyboardLayout_.isWhiteKey(note.key))
            drawBar(note);
    for(const auto& note : context.history.notes())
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
}

Clock::duration PianoRollWidget::visibleDuration() const{
    return std::chrono::duration_cast<Clock::duration>(std::chrono::duration<float>(
        keyboardLayout_.areaAboveKeyboard(getLocalArea()).getHeight() / pixelsPerSecond_ 
    ));
}